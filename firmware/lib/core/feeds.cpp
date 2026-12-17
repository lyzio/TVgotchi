#include "feeds.h"
#include "text.h"
#include "events.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>

namespace tv {

static const double PI_ = 3.14159265358979323846, EARTH_KM = 6378.137;
static double rad(double d) { return d * PI_ / 180; }

std::string localFormat(double t, const char *format) {
  time_t x = (time_t)t;
  struct tm parts;
  localtime_r(&x, &parts);
  char buf[32];
  strftime(buf, sizeof buf, format, &parts);
  return buf;
}

Activity workoutActivity(double startedAt, int totalMinutes) {
  char id[32];
  snprintf(id, sizeof id, "%lld", (long long)startedAt);
  return {id, localFormat(startedAt, "%Y-%m-%dT%H:%M:%S"), totalMinutes * 60.0};
}

std::string minutesUrl(const std::string &address, double now) {
  std::string base = address;
  while (!base.empty() && base.back() == '/') base.pop_back();
  return base + "/api/v1/minutes?from=" + localFormat(now - 14 * DAY_S, "%Y-%m-%d") + "&to=" + localFormat(now + DAY_S, "%Y-%m-%d");
}

int daysFromCivil(int y, int m, int d) {
  y -= m <= 2;
  int era = (y >= 0 ? y : y - 399) / 400;
  unsigned yoe = y - era * 400;
  unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + (int)doe - 719468;
}

void civilFromDays(int z, int &y, int &m, int &d) {
  z += 719468;
  int era = (z >= 0 ? z : z - 146096) / 146097;
  unsigned doe = z - era * 146097;
  unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  unsigned mp = (5 * doy + 2) / 153;
  d = doy - (153 * mp + 2) / 5 + 1;
  m = mp < 10 ? mp + 3 : mp - 9;
  y = (int)yoe + era * 400 + (m <= 2);
}

std::string dayString(int days) {
  int y, m, d;
  civilFromDays(days, y, m, d);
  char buf[16];
  snprintf(buf, sizeof buf, "%04d-%02d-%02d", y, m, d);
  return buf;
}

bool parseDay(const std::string &text, int &days) {
  int y, m, d;
  if (text.size() != 10 || sscanf(text.c_str(), "%4d-%2d-%2d", &y, &m, &d) != 3) return false;
  days = daysFromCivil(y, m, d);
  return dayString(days) == text;              // rejects 30 February
}

double utcTime(int y, int mo, int d, int h, int mi, int s) {
  return daysFromCivil(y, mo, d) * 86400.0 + h * 3600 + mi * 60 + s;
}

double localTime(int y, int mo, int d, int h, int mi, int s) {
  struct tm p = {};
  p.tm_year = y - 1900; p.tm_mon = mo - 1; p.tm_mday = d; p.tm_hour = h; p.tm_min = mi; p.tm_sec = s;
  p.tm_isdst = -1;
  return (double)mktime(&p);
}

static double julian(double t) { return t / 86400 + 2440587.5; }

int moon(double t, int &lit) {
  double p = std::fmod((julian(t) - 2451550.1) / 29.530588853, 1.0);
  if (p < 0) p += 1;
  lit = (int)std::lround((1 - std::cos(2 * PI_ * p)) / 2 * 100);
  return lit < 3 ? 0 : lit > 97 ? 1 : p < .5 ? 2 : 3;
}

static double dot(const double *a, const double *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }

bool stationVisible(double t, double satLat, double satLon, double satAltKm, double elevation,
                    double lat, double lon) {
  double jd = julian(t), n = jd - 2451545.0;
  double g = rad(357.529 + 0.98560028 * n);
  double sl = rad(280.459 + 0.98564736 * n + 1.915 * std::sin(g) + 0.020 * std::sin(2 * g));
  double eps = rad(23.439);
  double sun[3] = {std::cos(sl), std::cos(eps) * std::sin(sl), std::sin(eps) * std::sin(sl)};
  double gmst = 280.46061837 + 360.98564736629 * n;
  double th = rad(std::fmod(gmst + lon, 360)), phi = rad(lat);
  double up[3] = {std::cos(phi) * std::cos(th), std::cos(phi) * std::sin(th), std::sin(phi)};
  double sth = rad(std::fmod(gmst + satLon, 360)), sphi = rad(satLat), r = EARTH_KM + satAltKm;
  double sat[3] = {r * std::cos(sphi) * std::cos(sth), r * std::cos(sphi) * std::sin(sth), r * std::sin(sphi)};
  bool darkHere = std::asin(dot(sun, up)) * 180 / PI_ < -6;
  double along = dot(sat, sun);
  bool shadow = along < 0 && std::sqrt(std::max(0.0, dot(sat, sat) - along * along)) < EARTH_KM;
  return elevation > 20 && darkHere && !shadow;
}

// ---- calendar files ----

IcsReader::IcsReader(double now) {
  parseDay(localFormat(now, "%Y-%m-%d"), first);
  last = first + 7;
}

void IcsReader::feed(const char *data, size_t length) {
  for (size_t i = 0; i < length; i++) {
    char ch = data[i];
    if (ch == '\n') { physical(raw); raw.clear(); }
    else if (ch != '\r' && raw.size() < 600) raw += ch;
  }
}

void IcsReader::physical(const std::string &text) {
  if (!text.empty() && (text[0] == ' ' || text[0] == '\t')) {       // continuation of the line before
    if (logical.size() < 600) logical += text.substr(1);
    return;
  }
  line(logical);
  logical = text;
}

static bool parseStamp(const std::string &v, int &day, int &hour, int &minute, bool &allDay) {
  int y, mo, d, h = 0, mi = 0, s = 0;
  if (sscanf(v.c_str(), "%4d%2d%2d", &y, &mo, &d) != 3) return false;
  allDay = v.size() < 15 || v[8] != 'T';
  if (!allDay) {
    sscanf(v.c_str() + 9, "%2d%2d%2d", &h, &mi, &s);
    if (v.back() == 'Z') {                                          // UTC: move to local time
      std::string x = localFormat(utcTime(y, mo, d, h, mi, s), "%Y%m%d%H%M");
      sscanf(x.c_str(), "%4d%2d%2d%2d%2d", &y, &mo, &d, &h, &mi);
    }
    // Times with another TZID are read as local time.
  }
  day = daysFromCivil(y, mo, d);
  hour = h;
  minute = mi;
  return true;
}

void IcsReader::line(const std::string &text) {
  if (text == "BEGIN:VEVENT") {
    inEvent = true; hasStart = cancelled = false; overrideDay = -1;
    uid.clear(); summary.clear(); rule.clear(); excluded.clear();
    return;
  }
  if (!inEvent) return;
  if (text == "END:VEVENT") { endEvent(); inEvent = false; return; }
  size_t colon = std::string::npos;
  bool quoted = false;
  for (size_t i = 0; i < text.size() && colon == std::string::npos; i++) {
    if (text[i] == '"') quoted = !quoted;
    else if (text[i] == ':' && !quoted) colon = i;
  }
  if (colon == std::string::npos) return;
  std::string key = text.substr(0, text.find_first_of(";:")), value = text.substr(colon + 1);
  int day, h, m;
  bool whole;
  if (key == "UID") uid = value;
  else if (key == "STATUS") cancelled = value == "CANCELLED";
  else if (key == "RRULE") rule = value;
  else if (key == "SUMMARY") {
    summary.clear();
    for (size_t i = 0; i < value.size(); i++) {
      if (value[i] == '\\' && i + 1 < value.size()) { i++; summary += (value[i] == 'n' || value[i] == 'N') ? ' ' : value[i]; }
      else summary += value[i];
    }
    if (summary.size() > 40) {                                      // do not cut a letter in half
      size_t cut = 40;
      while (cut && (summary[cut] & 0xC0) == 0x80) cut--;
      summary.resize(cut);
    }
  } else if (key == "DTSTART") {
    if (parseStamp(value, startDay, hour, minute, allDay)) hasStart = true;
  } else if (key == "RECURRENCE-ID") {
    if (parseStamp(value, day, h, m, whole)) overrideDay = day;
  } else if (key == "EXDATE") {
    size_t from = 0;
    while (from < value.size()) {
      size_t comma = value.find(',', from);
      if (comma == std::string::npos) comma = value.size();
      if (parseStamp(value.substr(from, comma - from), day, h, m, whole)) excluded.push_back(day);
      from = comma + 1;
    }
  }
}

void IcsReader::add(int day) {
  if (day < first || day > last || found.size() >= 80) return;
  if (std::find(excluded.begin(), excluded.end(), day) != excluded.end()) return;
  char clock[8] = "";
  if (!allDay) snprintf(clock, sizeof clock, "%02d:%02d", hour, minute);
  found.push_back({uid, {dayString(day), clock, summary}, day, overrideDay >= 0});
}

static std::string part(const std::string &rule, const std::string &name) {
  std::string all = ";" + rule + ";";
  size_t at = all.find(";" + name + "=");
  if (at == std::string::npos) return "";
  at += name.size() + 2;
  return all.substr(at, all.find(';', at) - at);
}

static int weekday(int days) { return ((days + 3) % 7 + 7) % 7; }   // 0 = Monday

void IcsReader::endEvent() {
  if (overrideDay >= 0) moved.push_back({uid, overrideDay});
  if (!hasStart || cancelled) return;
  if (rule.empty()) { add(startDay); return; }
  std::string freq = part(rule, "FREQ"), byday = part(rule, "BYDAY");
  int interval = std::max(1, atoi(part(rule, "INTERVAL").c_str()));
  int count = atoi(part(rule, "COUNT").c_str());
  int until = last, h, m;
  bool whole;
  std::string u = part(rule, "UNTIL");
  if (!u.empty()) { int day; if (parseStamp(u, day, h, m, whole)) until = std::min(until, day); }
  static const char *const NAMES[7] = {"MO", "TU", "WE", "TH", "FR", "SA", "SU"};
  int y0, m0, d0;
  civilFromDays(startDay, y0, m0, d0);
  int seen = 0;
  // Walk day by day from the first time. Old calendars are still only some thousand steps.
  for (int day = std::max(startDay, count ? startDay : first); day <= until; day++) {
    int y, mo, d;
    civilFromDays(day, y, mo, d);
    bool hit = false;
    if (freq == "DAILY") {
      hit = (day - startDay) % interval == 0 && (byday.empty() || byday.find(NAMES[weekday(day)]) != std::string::npos);
    } else if (freq == "WEEKLY") {
      int weeks = ((day - weekday(day)) - (startDay - weekday(startDay))) / 7;
      bool wanted = byday.empty() ? weekday(day) == weekday(startDay) : byday.find(NAMES[weekday(day)]) != std::string::npos;
      hit = weeks % interval == 0 && wanted;
    } else if (freq == "MONTHLY") {
      bool month = ((y - y0) * 12 + mo - m0) % interval == 0;
      if (byday.empty()) {
        hit = month && d == d0;
      } else {                                 // for example 2TU or -1FR
        int ny, nm, nd;
        civilFromDays(day + 7, ny, nm, nd);
        int nth = (d - 1) / 7 + 1;
        std::string want = std::to_string(nth) + NAMES[weekday(day)];
        std::string lastOne = std::string("-1") + NAMES[weekday(day)];
        hit = month && (("," + byday + ",").find("," + want + ",") != std::string::npos ||
                        (nm != mo && byday.find(lastOne) != std::string::npos));
      }
    } else if (freq == "YEARLY") {
      hit = (y - y0) % interval == 0 && mo == m0 && d == d0;
    } else {
      break;
    }
    if (!hit) continue;
    if (count && ++seen > count) break;
    add(day);
  }
}

std::vector<Event> IcsReader::finish() {
  if (!raw.empty()) { physical(raw); raw.clear(); }
  line(logical);
  logical.clear();
  std::vector<Event> out;
  for (const Found &f : found) {
    bool replaced = false;
    for (const auto &x : moved) replaced = replaced || (!f.isOverride && x.first == f.uid && x.second == f.day);
    if (!replaced) out.push_back(f.e);
  }
  std::sort(out.begin(), out.end(), [](const Event &a, const Event &b) {
    return a.day != b.day ? a.day < b.day : a.time < b.time;
  });
  if (out.size() > 30) out.resize(30);
  return out;
}

// ---- messages ----

std::string fill(const std::string &text, const std::string &name) {
  std::string out = text;
  if (name.empty()) {
    for (const char *gap : {", {name}", " {name}"}) {
      size_t at;
      while ((at = out.find(gap)) != std::string::npos) out.erase(at, std::string(gap).size());
    }
  } else {
    size_t at = out.find("{name}");
    if (at != std::string::npos) out.replace(at, 6, name);
  }
  return out;
}

std::vector<std::string> skyEvents(const State &s, const std::string &day, const std::string &clock) {
  std::vector<std::string> out;
  for (const SkyEvent &e : SKY_EVENTS) {
    if (day != e.day || (*e.time && clock > e.time)) continue;
    std::string m = SKY_EVENT_TEXT[e.kind][s.language == "es"];
    if (*e.time) m += std::string(" ") + e.time;
    out.push_back(m);
  }
  return out;
}

std::string farewellLine(const State &s) {
  bool es = s.language == "es";
  int days = std::max(1, (int)std::ceil(s.farewell / DAY_S));
  std::string egg = days == 1 ? (es ? "Mañana llega un huevo nuevo." : "A new egg comes tomorrow.")
                              : es ? "En " + std::to_string(days) + " días llega un huevo nuevo."
                                   : "A new egg comes in " + std::to_string(days) + " days.";
  return (es ? "Ya soy mayor... se acerca mi final. " : "I'm old now... my time is near. ") + egg;
}

std::vector<std::string> messages(const State &s, const Cache &c, double now) {
  int lang = s.language == "es" ? 1 : 0;
  const Text &t = TEXTS[lang];
  std::string today = localFormat(now, "%Y-%m-%d"), clock = localFormat(now, "%H:%M");
  int day0 = 0;
  parseDay(today, day0);
  std::string tomorrow = dayString(day0 + 1);
  std::vector<std::string> out;
  if (s.farewell > 0 && stageOf(s.age) != EGG) out.push_back(farewellLine(s));
  for (const OwnDate &d : s.dates) {
    if (d.day.size() != 10) continue;
    bool isToday = d.yearly ? d.day.substr(5) == today.substr(5) : d.day == today;
    bool isNext = d.yearly ? d.day.substr(5) == tomorrow.substr(5) : d.day == tomorrow;
    if (isToday || isNext) out.push_back(std::string(isToday ? t.today : t.tomorrow) + ": " + d.text);
  }
  for (const std::string &e : skyEvents(s, today, clock)) out.push_back(std::string(t.today) + ": " + e);
  for (const std::string &e : skyEvents(s, tomorrow, "")) out.push_back(std::string(t.tomorrow) + ": " + e);
  for (const Event &e : c.events) {
    if (e.day != today && e.day != tomorrow) continue;
    if (e.day == today && !e.time.empty() && e.time < clock) continue;
    std::string m = std::string(e.day == today ? t.today : t.tomorrow) + ":";
    if (!e.time.empty()) m += " " + e.time;
    if (!e.title.empty()) m += " " + e.title;
    out.push_back(m);
  }
  if (s.trained == today) out.push_back(t.good);
  for (const Pass &p : c.passes) {
    if (p.start > now && localFormat(p.start, "%Y-%m-%d") == today) {
      out.push_back(t.issAt + localFormat(p.start, "%H:%M") + "!");
      break;
    }
  }
  int lit, phase = moon(now, lit);
  const char *phases[4] = {t.moonNew, t.moonFull, t.moonWaxing, t.moonWaning};
  out.push_back(lang ? std::string("Luna ") + phases[phase] + ", " + std::to_string(lit) + "% iluminada."
                     : std::string("Moon: ") + phases[phase] + ", " + std::to_string(lit) + "% lit.");
  if (!c.weather.empty() && now - c.weatherAt < WEATHER_MAX_AGE) {
    const Sample *current = &c.weather[0];
    double high = -1000;
    for (const Sample &w : c.weather) {
      if (std::fabs(w.at - now) < std::fabs(current->at - now)) current = &w;
      if (localFormat(w.at, "%Y-%m-%d") == today) high = std::max(high, (double)w.temp);
    }
    if (high < -999) high = current->temp;
    int code = std::max(1, std::min(27, current->code));
    std::string place = c.placeName.substr(0, c.placeName.find(','));
    out.push_back(place + ": " + std::to_string(std::lround(current->temp)) + "°, " + SKY[lang][code - 1] +
                  (lang ? ". Máx. " + std::to_string(std::lround(high)) + "° hoy."
                        : ". Max " + std::to_string(std::lround(high)) + "° today."));
  }
  return out;
}

}  // namespace tv
