#include "net.h"
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <Sgp4.h>
#include <Update.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <base64.h>
#include <esp_sntp.h>
#include <mbedtls/md.h>
#include <memory>
#include <time.h>
#include "config.h"
#include "feeds.h"
#include "figures.h"
#include "store.h"

extern const uint8_t certs_start[] asm("_binary_data_x509_crt_bundle_bin_start");

const Zone ZONES[] = {
  {"Europe/Stockholm", "CET-1CEST,M3.5.0,M10.5.0/3"}, {"Europe/Madrid", "CET-1CEST,M3.5.0,M10.5.0/3"},
  {"Europe/London", "GMT0BST,M3.5.0/1,M10.5.0"}, {"Europe/Helsinki", "EET-2EEST,M3.5.0/3,M10.5.0/4"},
  {"Atlantic/Canary", "WET0WEST,M3.5.0/1,M10.5.0"}, {"America/New_York", "EST5EDT,M3.2.0,M11.1.0"},
  {"America/Mexico_City", "CST6"}, {"America/Bogota", "<-05>5"}, {"America/Argentina/Buenos_Aires", "<-03>3"},
  {"UTC", "UTC0"},
};
const int ZONE_COUNT = sizeof ZONES / sizeof ZONES[0];

static const char *zoneRule(const std::string &name) {
  for (const Zone &z : ZONES) if (name == z.name) return z.rule;
  return ZONES[0].rule;
}

void useZone(const std::string &name) {
  setenv("TZ", zoneRule(name), 1);
  tzset();
}

bool savedWifi(String &ssid, String &password) {
  Preferences p;
  p.begin("wifi", false);
  ssid = p.getString("ssid", "");
  password = p.getString("pass", "");
  return ssid.length() > 0;
}

void saveWifi(const String &ssid, const String &password) {
  Preferences p;
  p.begin("wifi", false);
  p.putString("ssid", ssid);
  p.putString("pass", password);
}

void forgetWifi() {
  Preferences p;
  p.begin("wifi", false);
  p.clear();
}

String hotspotPassword() {
  Preferences p;
  p.begin("wifi", false);
  String code = p.getString("hotspot", "");
  if (code.isEmpty()) {
    const char *letters = "abcdefghjkmnpqrstuvwxyz23456789";
    for (int i = 0; i < 8; i++) code += letters[esp_random() % 31];
    p.putString("hotspot", code);
  }
  return code;
}

bool connectWifi() {
  String ssid, password;
  if (!savedWifi(ssid, password)) return false;
  if (WiFi.status() == WL_CONNECTED) return true;
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid.c_str(), password.c_str());
  for (int i = 0; i < 60 && WiFi.status() != WL_CONNECTED; i++) delay(250);
  return WiFi.status() == WL_CONNECTED;
}

void wifiOff() {
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
}

bool clockKnown() { return time(nullptr) > 1750000000; }

static void syncClock(const std::string &zone) {
  sntp_set_sync_status(SNTP_SYNC_STATUS_RESET);
  configTzTime(zoneRule(zone), "pool.ntp.org", "time.google.com");
  for (int i = 0; i < 40 && sntp_get_sync_status() != SNTP_SYNC_STATUS_COMPLETED; i++) delay(250);
  sntp_stop();
}

// One web request. Certificates are checked, so it needs a roughly right clock.
struct Request {
  WiFiClientSecure secure;
  WiFiClient plain;
  HTTPClient http;
  int code = -1;
  Request(String url, const String &auth = "") {
    if (url.startsWith("webcal://")) url = "https://" + url.substring(9);
    bool tls = url.startsWith("https://");
    if (!tls && !url.startsWith("http://")) return;
    secure.setCACertBundle(certs_start);
    bool ok = tls ? http.begin(secure, url) : http.begin(plain, url);
    if (!ok) return;
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
    http.setUserAgent("TVgotchi");
    http.setTimeout(10000);
    if (auth.length()) http.addHeader("Authorization", auth);
  }
  bool get() {
    code = http.GET();
    if (code != 200) Serial.printf("request failed: %d\n", code);
    return code == 200;
  }
  ~Request() { http.end(); }
};

static bool getJson(const String &url, JsonDocument &doc, JsonDocument &filter, const String &auth = "") {
  std::unique_ptr<Request> r(new Request(url, auth));
  r->http.useHTTP10(true);                          // so the answer can be read as it arrives
  if (!r->get()) return false;
  return !deserializeJson(doc, r->http.getStream(), DeserializationOption::Filter(filter));
}

static String encode(const std::string &text) {
  String out;
  char hex[4];
  for (unsigned char c : text) {
    if (isalnum(c)) out += (char)c;
    else { snprintf(hex, sizeof hex, "%%%02X", c); out += hex; }
  }
  return out;
}

static void weather(Fetch &f, double now) {
  tv::Cache &c = f.c;
  if (c.lat == 0 && c.lon == 0) {
    JsonDocument doc, filter;
    for (const char *k : {"name", "admin1", "country", "latitude", "longitude"}) filter["results"][0][k] = true;
    if (!getJson("https://geocoding-api.open-meteo.com/v1/search?count=1&name=" + encode(f.s.place), doc, filter)) {
      c.weatherStatus = "failed";
      return;
    }
    JsonObject hit = doc["results"][0];
    if (hit.isNull()) { c.weatherStatus = "unknown"; return; }
    c.placeName = hit["name"] | "";
    for (const char *k : {"admin1", "country"})
      if (const char *v = hit[k]) c.placeName += std::string(", ") + v;
    c.lat = hit["latitude"];
    c.lon = hit["longitude"];
  }
  char url[200];
  snprintf(url, sizeof url, "https://opendata-download-metfcst.smhi.se/api/category/snow1g/version/1/"
           "geotype/point/lon/%.6f/lat/%.6f/data.json", c.lon, c.lat);
  JsonDocument doc, filter;
  filter["timeSeries"][0]["time"] = true;
  filter["timeSeries"][0]["data"]["air_temperature"] = true;
  filter["timeSeries"][0]["data"]["symbol_code"] = true;
  if (!getJson(url, doc, filter)) { c.weatherStatus = "failed"; return; }
  std::vector<tv::Sample> series;
  for (JsonObject e : doc["timeSeries"].as<JsonArray>()) {
    int y, mo, d, h, mi, s;
    if (sscanf(e["time"] | "", "%d-%d-%dT%d:%d:%d", &y, &mo, &d, &h, &mi, &s) != 6) continue;
    series.push_back({tv::utcTime(y, mo, d, h, mi, s), e["data"]["air_temperature"].as<float>(), (int)e["data"]["symbol_code"].as<float>()});
    if (series.size() == 48) break;
  }
  if (series.empty()) { c.weatherStatus = "failed"; return; }
  c.weather = series;
  c.weatherAt = now;
  c.weatherStatus = "ok";
}

static void spaceStation(Fetch &f, double now) {
  tv::Cache &c = f.c;
  std::unique_ptr<Request> r(new Request("https://celestrak.org/NORAD/elements/gp.php?CATNR=25544&FORMAT=TLE"));
  if (!r->get()) return;
  String body = r->http.getString();
  r.reset();
  char one[130] = "", two[130] = "";
  int from = 0;
  while (from < (int)body.length()) {
    int end = body.indexOf('\n', from);
    if (end < 0) end = body.length();
    String line = body.substring(from, end);
    line.trim();
    if (line.startsWith("1 ")) strlcpy(one, line.c_str(), sizeof one);
    if (line.startsWith("2 ")) strlcpy(two, line.c_str(), sizeof two);
    from = end + 1;
  }
  if (!one[0] || !two[0]) return;
  std::unique_ptr<Sgp4> sat(new Sgp4());
  sat->site(c.lat, c.lon, 0);
  sat->init("ISS", one, two);
  std::vector<tv::Pass> passes;
  double began = 0;
  for (int i = 0; i <= 24 * 180; i++) {             // every 20 seconds for a day
    double t = now + i * 20;
    sat->findsat((unsigned long)t);
    bool seen = tv::stationVisible(t, sat->satLat, sat->satLon, sat->satAlt, sat->satEl, c.lat, c.lon);
    if (seen && !began) began = t;
    else if (!seen && began) { passes.push_back({began, t}); began = 0; }
    if (i % 200 == 0) delay(1);
  }
  c.passes = passes;
  c.passesAt = now;
}

// Hands everything that is downloaded to the calendar reader.
class Sink : public Stream {
 public:
  tv::IcsReader &reader;
  size_t total = 0;
  explicit Sink(tv::IcsReader &r) : reader(r) {}
  size_t write(uint8_t b) override { return write(&b, 1); }
  size_t write(const uint8_t *data, size_t length) override {
    total += length;
    if (total > 3000000) return 0;                  // too large: stop
    reader.feed((const char *)data, length);
    return length;
  }
  int available() override { return 0; }
  int read() override { return -1; }
  int peek() override { return -1; }
  void flush() override {}
};

static void calendar(Fetch &f, double now) {
  std::unique_ptr<Request> r(new Request(f.s.icsUrl.c_str()));
  if (!r->get()) { f.c.calendarStatus = "failed"; return; }
  tv::IcsReader reader(now);
  Sink sink(reader);
  if (r->http.writeToStream(&sink) < 0) { f.c.calendarStatus = "failed"; return; }
  f.c.events = reader.finish();
  f.c.calendarStatus = "ok";
}

static void training(Fetch &f, double now) {
  String url = String("https://intervals.icu/api/v1/athlete/0/activities?oldest=") +
               tv::localFormat(now - 14 * tv::DAY_S, "%Y-%m-%d").c_str() + "&newest=" +
               tv::localFormat(now + tv::DAY_S, "%Y-%m-%d").c_str();
  String auth = "Basic " + base64::encode(String("API_KEY:") + f.s.intervalsKey.c_str());
  auth.replace("\n", "");
  JsonDocument doc, filter;
  for (const char *k : {"id", "start_date_local", "moving_time", "elapsed_time"}) filter[0][k] = true;
  if (!getJson(url, doc, filter, auth)) { f.c.trainingStatus = "failed"; return; }
  std::vector<tv::Activity> found;
  for (JsonObject a : doc.as<JsonArray>()) {
    String id = a["id"].as<String>();
    const char *start = a["start_date_local"] | "";
    double seconds = a["moving_time"] | 0.0;
    if (!seconds) seconds = a["elapsed_time"] | 0.0;
    if (id.length() && id != "null" && *start) found.push_back({id.c_str(), start, seconds});
  }
  f.training = found;
  f.c.trainingStatus = "ok";
}

// OpenStrength: needs the key to be in the mode "each", which gives every workout with its start time.
// status "mode" = the answer came, but in the mode "sum" (only minutes per day), so nothing can be counted.
static void workouts(Fetch &f, double now) {
  String auth = "Bearer " + String(f.s.openStrengthKey.c_str());
  auth.replace("\n", "");
  JsonDocument doc, filter;
  filter["mode"] = true;
  for (const char *k : {"startedAt", "totalMin"}) filter["workouts"][0][k] = true;
  if (!getJson(tv::minutesUrl(f.s.openStrengthUrl, now).c_str(), doc, filter, auth)) { f.c.trainingStatus = "failed"; return; }
  if (String(doc["mode"] | "") != "each") { f.c.trainingStatus = "mode"; return; }
  std::vector<tv::Activity> found;
  for (JsonObject w : doc["workouts"].as<JsonArray>()) {
    double started = w["startedAt"] | 0.0;
    int minutes = w["totalMin"] | 0;
    if (started > 0 && minutes > 0) found.push_back(tv::workoutActivity(started, minutes));
  }
  f.training = found;
  f.c.trainingStatus = "ok";
}

void fetchAll(Fetch &f, double now) {
  syncClock(f.s.timezone);
  f.clock = clockKnown();
  if (!f.clock) return;
  now = (double)time(nullptr);
  if (!f.s.place.empty()) {
    weather(f, now);
    if ((f.c.lat || f.c.lon) && now - f.c.passesAt > 12 * tv::HOUR_S) spaceStation(f, now);
  }
  if (!f.s.icsUrl.empty()) calendar(f, now);
  if (f.s.trainSource == "openstrength") {
    if (!f.s.openStrengthUrl.empty() && !f.s.openStrengthKey.empty()) workouts(f, now);
  } else if (!f.s.intervalsKey.empty()) {
    training(f, now);
  }
}

void saveCache(const tv::Cache &c) {
  std::string text = tv::packCache(c);
  Preferences p;
  p.begin("cache", false);
  p.putBytes("data", text.data(), text.size());
}

void loadCache(tv::Cache &c) {
  Preferences p;
  p.begin("cache", false);
  size_t size = p.getBytesLength("data");
  if (!size) return;
  std::string text(size, 0);
  p.getBytes("data", &text[0], size);
  tv::unpackCache(text, c);
}

// "v1.2.3" -> a number that can be compared, or -1.
static long versionNumber(const char *v) {
  int a, b, c;
  if (*v == 'v') v++;
  if (sscanf(v, "%d.%d.%d", &a, &b, &c) != 3) return -1;
  return a * 1000000L + b * 1000L + c;
}

String newestVersion(String &url, String &sha256) {
  JsonDocument doc, filter;
  filter[0]["tag_name"] = true;
  filter[0]["draft"] = true;
  for (const char *k : {"name", "browser_download_url", "digest"}) filter[0]["assets"][0][k] = true;
  if (!getJson("https://api.github.com/repos/" REPO "/releases?per_page=10", doc, filter)) return "?";
  long top = versionNumber(TV_VERSION);
  String found;
  for (JsonObject release : doc.as<JsonArray>()) {
    const char *tag = release["tag_name"] | "";
    if (release["draft"] | false || versionNumber(tag) <= top) continue;
    for (JsonObject asset : release["assets"].as<JsonArray>()) {
      String link = asset["browser_download_url"] | "", digest = asset["digest"] | "";
      if (String(asset["name"] | "") != "tvgotchi-app.bin" || !link.startsWith("https://github.com/" REPO "/") ||
          !digest.startsWith("sha256:")) continue;
      top = versionNumber(tag);
      found = tag[0] == 'v' ? tag + 1 : tag;
      url = link;
      sha256 = digest.substring(7);
    }
  }
  return found;
}

// Written to the other half of the flash; only used if the whole file arrived unharmed.
bool installUpdate(const String &url, const String &sha256) {
  std::unique_ptr<Request> r(new Request(url));
  if (!r->get()) return false;
  int size = r->http.getSize();
  if (size <= 0 || !Update.begin(size)) return false;
  mbedtls_md_context_t md;
  mbedtls_md_init(&md);
  mbedtls_md_setup(&md, mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), 0);
  mbedtls_md_starts(&md);
  Stream &in = r->http.getStream();
  static uint8_t buf[1024];
  int left = size;
  unsigned long heard = millis();
  while (left > 0 && millis() - heard < 15000) {
    int n = in.available();
    if (!n) { delay(5); continue; }
    n = in.readBytes(buf, std::min({n, left, (int)sizeof buf}));
    if (n <= 0 || Update.write(buf, n) != (size_t)n) break;
    mbedtls_md_update(&md, buf, n);
    left -= n;
    heard = millis();
  }
  uint8_t sum[32];
  mbedtls_md_finish(&md, sum);
  mbedtls_md_free(&md);
  char hex[65];
  for (int i = 0; i < 32; i++) snprintf(hex + i * 2, 3, "%02x", sum[i]);
  if (left != 0 || !sha256.equalsIgnoreCase(hex)) { Update.abort(); return false; }
  return Update.end();
}

// The characters that belong to a release are files named <name>.tvg, each with a preview <name>.bmp. The newest
// release that has any is the one that is offered.
bool availableFigures(std::vector<FigureOffer> &out) {
  out.clear();
  JsonDocument doc, filter;
  filter[0]["draft"] = true;
  for (const char *k : {"name", "browser_download_url", "digest", "size"}) filter[0]["assets"][0][k] = true;
  if (!getJson("https://api.github.com/repos/" REPO "/releases?per_page=10", doc, filter)) return false;
  const String start = "https://github.com/" REPO "/";
  for (JsonObject release : doc.as<JsonArray>()) {
    if (release["draft"] | false) continue;
    for (JsonObject asset : release["assets"].as<JsonArray>()) {
      String name = asset["name"] | "", link = asset["browser_download_url"] | "", digest = asset["digest"] | "";
      if (!name.endsWith(".tvg") || !link.startsWith(start) || !digest.startsWith("sha256:") || out.size() >= 8) continue;
      String id = name.substring(0, name.length() - 4);
      bool plain = id.length() > 0 && id.length() <= 24 && id != "dog";
      for (size_t i = 0; i < id.length() && plain; i++) {
        char c = id[i];
        plain = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_';
      }
      if (!plain) continue;
      FigureOffer offer{id, link, digest.substring(7), "", (int)(asset["size"] | 0)};
      for (JsonObject other : release["assets"].as<JsonArray>()) {
        String otherLink = other["browser_download_url"] | "";
        if (String(other["name"] | "") == id + ".bmp" && otherLink.startsWith(start)) offer.previewUrl = otherLink;
      }
      out.push_back(offer);
    }
    if (!out.empty()) break;
  }
  return true;
}

// Written to a file first and checked in every way before it replaces the one that is installed.
std::string installFigure(const String &url, const String &sha256, std::string &id) {
  std::unique_ptr<Request> r(new Request(url));
  if (!r->get()) return "could not download the file";
  int size = r->http.getSize();
  if (size <= 0 || size > (int)tv::PACKAGE_MAX_FILE) return "the file has the wrong size";
  if (!figureInstallBegin(size)) return "there is not enough room";
  mbedtls_md_context_t md;
  mbedtls_md_init(&md);
  mbedtls_md_setup(&md, mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), 0);
  mbedtls_md_starts(&md);
  Stream &in = r->http.getStream();
  static uint8_t buf[1024];
  int left = size;
  unsigned long heard = millis();
  bool saved = true;
  while (left > 0 && millis() - heard < 15000) {
    int n = in.available();
    if (!n) { delay(5); continue; }
    n = in.readBytes(buf, std::min({n, left, (int)sizeof buf}));
    if (n <= 0) break;
    if (!figureInstallWrite(buf, n)) { saved = false; break; }
    mbedtls_md_update(&md, buf, n);
    left -= n;
    heard = millis();
  }
  uint8_t sum[32];
  mbedtls_md_finish(&md, sum);
  mbedtls_md_free(&md);
  char hex[65];
  for (int i = 0; i < 32; i++) snprintf(hex + i * 2, 3, "%02x", sum[i]);
  if (!saved) { figureInstallAbort(); return "the file could not be saved"; }
  if (left != 0) { figureInstallAbort(); return "the download was cut off"; }
  if (!sha256.equalsIgnoreCase(hex)) { figureInstallAbort(); return "the file did not arrive unharmed"; }
  return figureInstallEnd(id);
}
