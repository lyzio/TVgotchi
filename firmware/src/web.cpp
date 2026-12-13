#include "web.h"
#include <WebServer.h>
#include <WiFi.h>
#include <sys/time.h>
#include "feeds.h"
#include "net.h"

static WebServer server(80);
static tv::Game *game;
static bool changed = false, wifiChanged = false, routed = false;

static double now() { return clockKnown() ? (double)time(nullptr) : game->s.lastTick; }

static String esc(const std::string &v) {
  String out;
  for (char c : v) {
    if (c == '&') out += "&amp;";
    else if (c == '<') out += "&lt;";
    else if (c == '>') out += "&gt;";
    else if (c == '"') out += "&quot;";
    else out += c;
  }
  return out;
}

static bool es() { return game->s.language == "es"; }
static String L(const char *en, const char *spanish) { return es() ? spanish : en; }

static String card(const String &inside) { return "<div class=c>" + inside + "</div>"; }
static String field(const String &label, const char *type, const char *name, const std::string &value, const char *extra = "") {
  return card("<label>" + label + "<input type=" + type + " name=" + name + " value=\"" + esc(value) + "\" " + extra + "></label>");
}
static String option(const char *value, const String &label, bool chosen) {
  return String("<option value=\"") + value + "\"" + (chosen ? " selected" : "") + ">" + label + "</option>";
}
static String status(const std::string &st, const String &good, const String &bad) {
  if (st.empty()) return "";
  return st == "ok" ? "<p>✓ " + good + "</p>" : "<p class=b>" + bad + "</p>";
}
static String form(const char *action, const String &inside, const String &button, const String &ask = "") {
  String confirm = ask.length() ? " onsubmit=\"return confirm('" + ask + "')\"" : "";
  return String("<form method=post action=") + action + confirm + ">" + inside + "<button>" + button + "</button></form>";
}

static void page() {
  tv::State &s = game->s;
  tv::Cache &c = game->c;
  String h = F("<!doctype html><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'>"
               "<title>TVgotchi</title><style>body{font:16px system-ui;background:#1a1240;color:#f4f1ff;margin:auto;"
               "max-width:520px;padding:16px}.c{background:#ffffff14;border-radius:14px;padding:14px;margin:12px 0}"
               "label{display:block;font-weight:600}input,select,textarea{box-sizing:border-box;width:100%;padding:10px;"
               "margin-top:6px;border-radius:10px;border:0;font-size:1rem}input[type=checkbox]{width:auto}"
               "button{width:100%;padding:12px;border:0;border-radius:12px;background:#ffd36e;font-weight:700;margin-top:8px}"
               ".b{color:#ffb4b4}a{color:#c9b8ff}</style><h1>✦ TVgotchi</h1>");
  String ssid, pass;
  savedWifi(ssid, pass);
  h += card("<label>Wi-Fi</label>" + form("/wifi",
       "<input name=ssid placeholder='" + L("Network name", "Nombre de la red") + "' value=\"" + esc(ssid.c_str()) + "\" required>"
       "<input type=password name=password placeholder='" + L("Password", "Clave") + "'>", L("Connect", "Conectar")));
  String m = field(L("Your name", "Tu nombre"), "text", "name", s.name, "maxlength=20");
  String who = "<label>" + L("Companion (a new one starts from the egg)", "Compañía (una nueva empieza en el huevo)") + "<select name=character>";
  who += option("star", L("Star", "Estrella"), s.character == "star") + option("astronaut", L("Astronaut", "Astronauta"), s.character == "astronaut") +
         option("planet", L("Planet", "Planeta"), s.character == "planet") + option("dog", L("Space dog", "Perro espacial"), s.character == "dog");
  m += card(who + "</select></label>");
  m += card("<label>" + L("Language", "Idioma") + "<select name=language>" + option("en", "English", !es()) +
            option("es", "Español", es()) + "</select></label>");
  String zones = "<label>" + L("Time zone", "Zona horaria") + "<select name=timezone>";
  for (int i = 0; i < ZONE_COUNT; i++) zones += option(ZONES[i].name, ZONES[i].name, s.timezone == ZONES[i].name);
  m += card(zones + "</select></label>");
  m += field(L("My birthday", "Mi cumpleaños"), "date", "birthday", s.birthday);
  m += card("<label>" + L("Start message", "Mensaje de inicio") + "<textarea name=startup_message maxlength=120>" +
            esc(s.startupMessage) + "</textarea></label>");
  m += card("<label><input type=checkbox name=vacation value=1" + String(s.vacation ? " checked" : "") + "> " +
            L("Vacation mode", "Modo vacaciones") + "</label><input type=number name=vacation_days min=1 max=365 placeholder='" +
            L("Days (empty: 28)", "Días (vacío: 28)") + "'>");
  m += field(L("Falls asleep", "Se duerme"), "time", "sleep_from", s.sleepFrom);
  m += field(L("Wakes up", "Se despierta"), "time", "sleep_to", s.sleepTo);
  String place = "<label>" + L("Town for the weather (Nordic area)", "Ciudad para el tiempo (zona nórdica)") +
                 "<input name=place maxlength=80 value=\"" + esc(s.place) + "\"></label>";
  place += status(c.weatherStatus, esc(c.placeName), L("No forecast", "Sin pronóstico"));
  m += card(place);
  m += card("<label>" + L("Calendar link (ICS)", "Enlace de calendario (ICS)") + "<input name=ics_url value=\"" + esc(s.icsUrl) +
            "\"></label>" + status(c.calendarStatus, String(c.events.size()) + L(" events this week", " eventos esta semana"),
                                   L("Could not read the calendar", "No se pudo leer el calendario")));
  String key = "<label>" + L("Intervals.icu API key (optional)", "Clave API de Intervals.icu (opcional)") +
               "<input type=password name=intervals_key autocomplete=off></label>";
  if (!s.intervalsKey.empty())
    key += "<p>" + L("A key is saved.", "Hay una clave guardada.") + "</p><label><input type=checkbox name=forget_key value=1> " +
           L("Remove the key", "Borrar la clave") + "</label>";
  m += card(key + status(c.trainingStatus, L("Connected", "Conectado"), L("Could not log in", "No se pudo acceder")));
  h += form("/save", m, L("Save", "Guardar"));

  String dates = "<label>" + L("Dates to remember", "Fechas para recordar") + "</label>";
  for (size_t i = 0; i < s.dates.size(); i++)
    dates += form("/date/del", "<p>" + esc(s.dates[i].day) + " " + esc(s.dates[i].text) + (s.dates[i].yearly ? " ↻" : "") +
                  "</p><input type=hidden name=id value=" + String(i) + ">", L("Remove", "Borrar"));
  dates += form("/date/add", "<input type=date name=day required><input name=text maxlength=60 required><label><input "
                "type=checkbox name=yearly value=1 checked> " + L("Every year", "Cada año") + "</label>", L("Add", "Añadir"));
  h += card(dates);
  h += card("<label>" + L("Before you give it away", "Antes de regalarlo") + "</label>" + (s.armed
       ? "<p>✓ " + L("Ready. Pull the power. The next start is a new egg.", "Listo. Desenchufa. El próximo arranque será un huevo.") + "</p>" +
         form("/arm", "", L("Cancel", "Cancelar"))
       : form("/arm", "<input type=hidden name=on value=1>", L("Make the next start the real one", "Que el próximo arranque sea el de verdad"))));
  h += card(form("/reset", "", L("Reset everything", "Borrar todo"), L("Erase everything?", "¿Borrar todo?")));
  h += F("<script>fetch('/clock',{method:'POST',body:new URLSearchParams({now:Math.floor(Date.now()/1000)})})</script>");
  server.sendHeader("Cache-Control", "no-store");
  server.sendHeader("X-Frame-Options", "DENY");
  server.send(200, "text/html; charset=utf-8", h);
}

// Only accept form posts that come from our own pages.
static bool ours() {
  String origin = server.header("Origin");
  if (origin.isEmpty() || origin == "http://" + server.hostHeader()) return true;
  server.send(403, "text/plain", "Forbidden");
  return false;
}

static void back() {
  server.sendHeader("Location", "/");
  server.send(303);
}

static std::string arg(const char *name, size_t longest) {
  String v = server.arg(name);
  v.trim();
  std::string out = v.c_str();
  if (out.size() > longest) {
    size_t cut = longest;
    while (cut && (out[cut] & 0xC0) == 0x80) cut--;
    out.resize(cut);
  }
  return out;
}

static bool isClock(const std::string &v) {
  int h, m;
  return v.size() == 5 && sscanf(v.c_str(), "%2d:%2d", &h, &m) == 2 && h < 24 && m < 60;
}

static void save() {
  if (!ours()) return;
  tv::State &s = game->s;
  tv::Cache &c = game->c;
  double t = now();
  game->tick(t);                                     // settle time under the old settings
  game->setCharacter(arg("character", 20), t);
  s.language = arg("language", 2) == "es" ? "es" : "en";
  s.name = arg("name", 20);
  s.startupMessage = arg("startup_message", 120);
  int day;
  std::string birthday = arg("birthday", 10);
  if (birthday.empty() || tv::parseDay(birthday, day)) s.birthday = birthday;
  s.timezone = arg("timezone", 40);
  useZone(s.timezone);
  int days = server.arg("vacation_days").toInt();
  if (days >= 0 && days <= 365) game->setVacation(server.arg("vacation") == "1", days, t);
  if (isClock(arg("sleep_from", 5))) s.sleepFrom = arg("sleep_from", 5);
  if (isClock(arg("sleep_to", 5))) s.sleepTo = arg("sleep_to", 5);
  std::string place = arg("place", 80), ics = arg("ics_url", 1000), key = arg("intervals_key", 100);
  if (place != s.place) {
    s.place = place;
    c.weather.clear(); c.passes.clear(); c.passesAt = 0; c.lat = c.lon = 0;
    c.placeName.clear(); c.weatherStatus.clear();
  }
  if (ics != s.icsUrl) { s.icsUrl = ics; c.events.clear(); c.calendarStatus.clear(); }
  if (server.arg("forget_key") == "1") {
    s.intervalsKey.clear(); s.trained.clear(); s.counted.clear(); c.trainingStatus.clear();
  } else if (!key.empty()) {
    s.intervalsKey = key; s.trained.clear(); s.counted.clear(); s.trainSince = t; c.trainingStatus.clear();
  }
  changed = true;
  back();
}

void webStart(tv::Game &g) {
  game = &g;
  if (!routed) {
    routed = true;
    server.on("/", HTTP_GET, page);
    server.on("/save", HTTP_POST, save);
    server.on("/wifi", HTTP_POST, [] {
      if (!ours()) return;
      std::string ssid = arg("ssid", 32);
      if (!ssid.empty()) { saveWifi(ssid.c_str(), server.arg("password")); wifiChanged = true; }
      back();
    });
    server.on("/date/add", HTTP_POST, [] {
      if (!ours()) return;
      int day;
      std::string date = arg("day", 10), text = arg("text", 60);
      if (tv::parseDay(date, day) && !text.empty() && game->s.dates.size() < 30) {
        game->s.dates.push_back({date, text, server.arg("yearly") == "1"});
        changed = true;
      }
      back();
    });
    server.on("/date/del", HTTP_POST, [] {
      if (!ours()) return;
      size_t i = server.arg("id").toInt();
      if (server.hasArg("id") && i < game->s.dates.size()) { game->s.dates.erase(game->s.dates.begin() + i); changed = true; }
      back();
    });
    server.on("/arm", HTTP_POST, [] {
      if (!ours()) return;
      game->s.armed = server.arg("on") == "1";
      changed = true;
      back();
    });
    server.on("/reset", HTTP_POST, [] {
      if (!ours()) return;
      game->reset(now());
      forgetWifi();
      useZone(game->s.timezone);
      changed = true;
      back();
    });
    server.on("/clock", HTTP_POST, [] {              // used when there is no internet time
      if (!ours()) return;
      double phone = server.arg("now").toDouble();
      if (!clockKnown() && phone > 1750000000) {
        timeval tv_ = {(time_t)phone, 0};
        settimeofday(&tv_, nullptr);
        game->timeBecameKnown(phone);
        changed = true;
      }
      server.send(200);
    });
    static const char *wanted[] = {"Origin"};
    server.collectHeaders(wanted, 1);
  }
  server.begin();
}

void webHandle() { server.handleClient(); }
void webStop() { server.stop(); }
bool webChanged() { bool x = changed; changed = false; return x; }
bool webWifiChanged() { bool x = wifiChanged; wifiChanged = false; return x; }
