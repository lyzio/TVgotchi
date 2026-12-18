// The settings page: the same look and words as on the first TVgotchi.
#include "web.h"
#include <Preferences.h>
#include <Update.h>
#include <WebServer.h>
#include <WiFi.h>
#include <mbedtls/md.h>
#include <sys/time.h>
#include "config.h"
#include "feeds.h"
#include "figures.h"
#include "net.h"
#include "sprites_data.h"

static WebServer server(80);
static tv::Game *game;
static void (*fetchNow)();
static bool changed = false, routed = false;
static WebRequest request = WEB_NOTHING;
static String found, foundUrl, foundSum, updateState;   // "", latest, available, offline or failed
static std::vector<FigureOffer> offers;                 // characters found on GitHub
static String figureState;                              // "", found, offline, installed, or what went wrong
static bool figureUpload = false;
static int failures = 0;
static unsigned long failedAt = 0;
static bool uploadAllowed = false;

static double now() { return clockKnown() ? (double)time(nullptr) : game->s.lastTick; }

static String esc(const std::string &v) {
  String out;
  for (char c : v) {
    if (c == '&') out += "&amp;";
    else if (c == '<') out += "&lt;";
    else if (c == '>') out += "&gt;";
    else if (c == '"') out += "&quot;";
    else if (c == '\'') out += "&#39;";
    else out += c;
  }
  return out;
}

static bool es() { return game->s.language == "es"; }
static String L(const char *en, const char *spanish) { return es() ? spanish : en; }

// ---- the code ----

static String hashCode(const String &code, const String &salt) {
  String text = salt + code;
  uint8_t sum[32];
  const mbedtls_md_info_t *md = mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
  mbedtls_md(md, (const uint8_t *)text.c_str(), text.length(), sum);
  for (int i = 0; i < 5000; i++) {                  // makes guessing slower
    uint8_t next[32];
    mbedtls_md(md, sum, 32, next);
    memcpy(sum, next, 32);
  }
  char hex[65];
  for (int i = 0; i < 32; i++) snprintf(hex + i * 2, 3, "%02x", sum[i]);
  return hex;
}

static String randomText() {
  char hex[33];
  for (int i = 0; i < 4; i++) snprintf(hex + i * 8, 9, "%08x", (unsigned)esp_random());
  return hex;
}

static String admin(const char *key) {
  Preferences p;
  p.begin("admin", false);
  return p.getString(key, "");
}

static void setCode(const String &code) {
  Preferences p;
  p.begin("admin", false);
  String salt = randomText();
  p.putString("salt", salt);
  p.putString("hash", hashCode(code, salt));
  p.putString("session", randomText());
}

void forgetAdmin() {
  Preferences p;
  p.begin("admin", false);
  p.clear();
}

static bool loggedIn() {
  String session = admin("session");
  return session.length() && server.header("Cookie").indexOf("session=" + session) >= 0;
}

// ---- the look ----

static const char CSS[] PROGMEM = R"(*{box-sizing:border-box}
body{margin:0;min-height:100vh;font:16px/1.5 system-ui,sans-serif;color:#f4f1ff;
 background:radial-gradient(1px 1px at 20% 30%,#fff,transparent),radial-gradient(1px 1px at 70% 15%,#fff,transparent),
 radial-gradient(1.5px 1.5px at 85% 60%,#fff,transparent),radial-gradient(1px 1px at 40% 80%,#fff,transparent),
 radial-gradient(1px 1px at 10% 70%,#fff,transparent),linear-gradient(170deg,#0d0b24,#241845 60%,#3b1d52)}
body:before{content:"";display:block;height:6px;background:linear-gradient(90deg,#e40303,#ff8c00,#ffed00,#008026,#2a5bff,#8b2bb0)}
main{max-width:600px;margin:auto;padding:20px 16px 48px}
h1{margin:0;font-size:1.5rem;letter-spacing:.04em}
a{color:#c9b8ff}
.card{margin-top:18px;padding:18px;border-radius:20px;background:#ffffff12;border:1px solid #ffffff22}
.row{display:flex;gap:12px;margin-top:14px}
button{width:100%;padding:14px;border:0;border-radius:14px;font:600 1rem system-ui;color:#170f30;
 background:linear-gradient(135deg,#ffd36e,#ff8fc7);cursor:pointer}
button.small{padding:8px;background:#ffffff1c;color:#f4f1ff}
label.title{display:block;font-weight:600;margin-bottom:8px}
input[type=text],input[type=url],input[type=date],input[type=time],input[type=password],input[type=number],input[type=file],select,textarea{width:100%;padding:12px;border-radius:12px;border:1px solid #ffffff33;background:#0d0b2499;color:#fff;font-size:1rem}
.hint{color:#bfb6dd;font-size:.85rem;margin:6px 0 0}
.grid{display:grid;grid-template-columns:1fr 1fr;gap:12px}
.pick input{position:absolute;opacity:0}
.pick span{display:block;padding:8px;border-radius:16px;border:2px solid #ffffff22;text-align:center;cursor:pointer}
.pick img{width:100%;image-rendering:pixelated;border-radius:8px;background:#fff}
.pick input:checked+span{border-color:#ffd36e;background:#ffd36e22}
.pick input:focus-visible+span{outline:2px solid #fff}
.toggle{display:flex;gap:12px;align-items:center;font-weight:600}
.toggle input{width:22px;height:22px;accent-color:#ff8fc7}
.danger{background:#ff7a7a}
textarea{font-family:inherit;resize:vertical}
.ok{color:#8ff0b0;font-weight:600}
.bad{color:#ffb4b4;font-size:.85rem}
.list{display:flex;gap:10px;align-items:center;justify-content:space-between;padding:8px 0;border-bottom:1px solid #ffffff22}
.list button{width:auto}
.stack{display:flex;flex-direction:column;gap:10px;margin-top:12px}
.cols>.card{break-inside:avoid}
@media(min-width:800px){
 main.wide{max-width:960px}
 .cols{columns:2;column-gap:18px}
 .cols>.card{display:inline-block;width:100%;vertical-align:top}
})";

static void sendPage(const String &body, bool wide, const String &head = "") {
  String h = "<!doctype html><html lang=" + L("en", "es") + "><meta charset=utf-8><meta name=viewport "
             "content='width=device-width,initial-scale=1'>" + head + "<title>TVgotchi</title><style>";
  h += FPSTR(CSS);
  h += String("</style><main") + (wide ? " class=wide" : "") + "><h1>✦ TVgotchi</h1>" + body + "</main></html>";
  server.sendHeader("Cache-Control", "no-store");
  server.sendHeader("X-Frame-Options", "DENY");
  server.send(200, "text/html; charset=utf-8", h);
}

static void codePage(const String &error = "") {
  bool choosing = admin("hash").isEmpty();
  String body = String("<form class='card stack' method=post action=") + (choosing ? "/code" : "/login") + ">"
    "<label class=title for=code>" + (choosing ? L("Choose a code", "Elige un código") : L("Enter your code", "Escribe tu código")) +
    "</label><input type=password id=code name=code minlength=4 maxlength=32 required autofocus>";
  if (choosing) body += "<p class=hint>" + L("At least 4 characters. You need it to open this page.",
                                             "Mínimo 4 caracteres. Lo necesitas para abrir esta página.") + "</p>";
  if (error.length()) body += "<p class=bad>" + error + "</p>";
  sendPage(body + "<button>" + L("Open", "Entrar") + "</button></form>", false);
}

static String hint(const String &text) { return "<p class=hint>" + text + "</p>"; }
static String title(const char *id, const String &text) { return String("<label class=title for=") + id + ">" + text + "</label>"; }
static String card(const String &inside) { return "<div class=card>" + inside + "</div>"; }
static String option(const char *value, const String &label, bool chosen) {
  return String("<option value=\"") + value + "\"" + (chosen ? " selected" : "") + ">" + label + "</option>";
}
static String status(const std::string &st, const String &good, const String &bad) {
  if (st.empty()) return "";
  return st == "ok" ? "<p class=ok>✓ " + good + "</p>" : "<p class=bad>" + bad + "</p>";
}
static String buttonForm(const char *action, const String &label, const String &ask = "", const char *cls = "", const String &fields = "") {
  String confirm = ask.length() ? " data-ask=\"" + ask + "\"" : "";
  return String("<form class=stack method=post action=") + action + confirm + ">" + fields + "<button class='" + cls + "'>" +
         label + "</button></form>";
}

static void page() {
  if (!loggedIn()) return codePage();
  tv::State &s = game->s;
  tv::Cache &c = game->c;
  game->tick(now());
  String b;
  b.reserve(16000);
  if (server.hasArg("saved")) b += "<p class=ok>✓ " + L("Saved", "Guardado") + "</p>";
  std::string shownNow = figureUsable(s.character) ? s.character : "dog";   // the space dog when the file is missing or damaged
  bool egg = tv::stageOf(s.age) == tv::EGG;
  b += "<form method=post action=/save id=f data-current=\"" + String(shownNow.c_str()) + "\"" + (egg ? " data-egg=1" : "") +
       " data-reborn=\"" + L("Your friend is gone at once and a new egg comes. Continue?",
                             "Tu compañía se va enseguida y llega un huevo nuevo. ¿Continuar?") + "\"><div class=cols>";
  b += card(title("name", L("Your name", "Tu nombre")) + "<input type=text id=name name=name maxlength=20 value=\"" + esc(s.name) + "\">" +
            hint(L("So your friend knows who you are", "Para que sepa quién eres")));
  b += card(title("birthday", "🎂 " + L("My birthday", "Mi cumpleaños")) + "<input type=date id=birthday name=birthday value=\"" +
            esc(s.birthday) + "\">" + hint(L("On that day there is a special birthday view", "Ese día hay una vista especial de cumpleaños")));
  b += card(title("startup_message", L("Start message", "Mensaje de inicio")) +
            "<textarea id=startup_message name=startup_message maxlength=120 rows=3>" + esc(s.startupMessage) + "</textarea>" +
            hint(L("Shown in the parcel and the first time. Empty: \"Hello [name]!\"",
                   "Se muestra en el paquete y la primera vez. Vacío: «¡Hola [nombre]!»")));
  String picks = String("<label class=pick><input type=radio name=character value=dog") + (shownNow == "dog" ? " checked" : "") +
                 "><span><img src='/preview?n=0' alt=''>" + L("Space dog", "Perro espacial") + "</span></label>";
  std::string installedId = figureId();
  if (!installedId.empty())
    picks += String("<label class=pick><input type=radio name=character value=") + installedId.c_str() +
             (shownNow == installedId ? " checked" : "") + "><span><img src='/preview?n=1' alt=''>" +
             esc(figureName(es() ? "es" : "en")) + "</span></label>";
  String who = "<label class=title>" + L("Choose your companion", "Elige tu compañía") + "</label><div class=grid>" + picks + "</div>";
  who += hint(L("When it has lived a year, it says goodbye for a week. Then a new egg comes. If you choose another companion, "
                "the old one is gone at once and a new egg comes.",
                "Cuando cumple un año, se despide durante una semana. Después llega un huevo nuevo. Si eliges otra compañía, "
                "la anterior se va enseguida y llega un huevo nuevo."));
  if (shownNow != s.character)
    who += "<p class=bad>" + L("The file of your companion is missing or damaged, so the space dog is shown. Install the companion again.",
                               "Falta el archivo de tu compañía o está dañado, así que se muestra el perro espacial. Instala la compañía de nuevo.") +
           (figureProblem().empty() ? String("") : String(" (") + figureProblem().c_str() + ")") + "</p>";
  if (s.farewell > 0) who += "<p class=ok>" + String(tv::farewellLine(s).c_str()) + "</p>";
  b += card(who);
  String more = "<label class=title>" + L("More companions", "Más compañías") + "</label>";
  if (figureState == "installed") more += "<p class=ok>✓ " + L("Installed. A new egg has come.", "Instalada. Ha llegado un huevo nuevo.") + "</p>";
  else if (figureState == "offline") more += "<p class=bad>" + L("Could not reach GitHub. Check the internet.", "No se pudo conectar con GitHub. Revisa internet.") + "</p>";
  else if (figureState == "none") more += "<p class=hint>" + L("No companions were found.", "No se encontró ninguna compañía.") + "</p>";
  else if (figureState.startsWith("failed:")) more += "<p class=bad>" + L("Could not install it", "No se pudo instalar") + ": " + esc(figureState.substring(7).c_str()) + "</p>";
  String ask = L("If this is another companion than yours, yours is gone at once and a new egg comes. Continue?",
                 "Si es otra compañía distinta de la tuya, la tuya se va enseguida y llega un huevo nuevo. ¿Continuar?");
  String askAttr = egg ? String("") : " data-ask=\"" + ask + "\"";      // no question while it is an egg
  for (const FigureOffer &o : offers) {
    String name = o.id;
    name.setCharAt(0, toupper(name[0]));
    more += "<form class=list method=post action=/figures/install" + askAttr + "><span>" + (o.previewUrl.length() ? "<img src=\"" + o.previewUrl + "\" alt='' width=64 style='vertical-align:middle;margin-right:8px;background:#fff;border-radius:6px'> " : String("")) +
            "<b>" + esc(name.c_str()) + "</b> " + String(o.size / 1024) + " kB</span><input type=hidden name=id value=\"" + o.id +
            "\"><button class=small>" + L("Install", "Instalar") + "</button></form>";
  }
  more += buttonForm("/figures/check", L("Look for companions on GitHub", "Buscar compañías en GitHub"));
  more += String("<form class=stack method=post action=/figures/upload enctype=multipart/form-data") + askAttr +
          "><input type=file name=file accept=.tvg required><button class=small>" +
          L("Install from a file", "Instalar desde un archivo") + "</button></form>" +
          hint(L("The file ends with .tvg. Only one companion besides the space dog is kept: a new one replaces the old.",
                 "El archivo termina en .tvg. Solo se guarda una compañía además del perro espacial: la nueva sustituye a la anterior."));
  b += card(more);
  static const char *const CODES[] = {"en", "es", "sv", "de", "fr", "it", "pt", "nl", "da", "no", "fi"};
  static const char *const LANGUAGE_NAMES[] = {"English", "Español", "Svenska", "Deutsch", "Français", "Italiano", "Português",
                                               "Nederlands", "Dansk", "Norsk", "Suomi"};
  auto offered = [&](int i) { return shownNow == "dog" ? i < 3 : figureHasLanguage(CODES[i]); };
  int selected = 0;                                  // the chosen language if the companion knows it, otherwise English
  for (int i = 0; i < 11; i++) if (offered(i) && s.figureLanguage == CODES[i]) selected = i;
  String figureLanguages;
  for (int i = 0; i < 11; i++) if (offered(i)) figureLanguages += option(CODES[i], LANGUAGE_NAMES[i], i == selected);
  b += card(title("language", L("Menu language", "Idioma de los menús")) + "<select id=language name=language>" +
            option("en", "English", !es()) + option("es", "Español", es()) + "</select>");
  b += card(title("figure_language", L("Language of your companion", "Idioma de tu compañía")) +
            "<select id=figure_language name=figure_language>" + figureLanguages + "</select>" +
            hint(L("Only languages your companion knows. The menus can be in another language.",
                   "Solo idiomas que tu compañía conoce. Los menús pueden estar en otro idioma.")));
  String zones;
  for (int i = 0; i < ZONE_COUNT; i++) zones += option(ZONES[i].name, ZONES[i].name, s.timezone == ZONES[i].name);
  b += card(title("timezone", "🕒 " + L("Time zone", "Zona horaria")) + "<select id=timezone name=timezone>" + zones + "</select>");
  String until;
  if (s.vacation && s.vacationUntil)
    until = "<p class=ok>✓ " + L("On until", "Activado hasta") + " " + tv::localFormat(s.vacationUntil, "%Y-%m-%d").c_str() + "</p>";
  b += card("<label class=toggle><input type=checkbox name=vacation value=1" + String(s.vacation ? " checked" : "") + ">🏖 " +
            L("Vacation mode", "Modo vacaciones") + "</label>" +
            hint(L("Nothing changes while you are away: no hunger, no longing, no growing",
                   "Nada cambia mientras no estás: ni hambre, ni ganas de mimos, ni crecer")) +
            "<input type=number name=vacation_days min=1 max=365 placeholder='" + L("Days (empty: 28)", "Días (vacío: 28)") + "'>" + until);
  b += card("<label class=title>🌙 " + L("Night sleep", "Sueño nocturno") + "</label><div class=row><label style=flex:1>" +
            L("Falls asleep", "Se duerme") + "<input type=time name=sleep_from value=\"" + esc(s.sleepFrom) +
            "\"></label><label style=flex:1>" + L("Wakes up", "Se despierta") + "<input type=time name=sleep_to value=\"" +
            esc(s.sleepTo) + "\"></label></div>");
  b += card(title("place", L("Town for the weather", "Ciudad para el tiempo")) +
            "<input type=text id=place name=place maxlength=80 value=\"" + esc(s.place) + "\">" +
            (c.weatherStatus == "unknown" ? "<p class=bad>" + L("Town not found", "Ciudad no encontrada") + "</p>"
             : status(c.weatherStatus, L("Forecast for", "Pronóstico para") + " " + esc(c.placeName),
                      L("No forecast. Check the internet, or the town is outside SMHI's area.",
                        "Sin pronóstico. Revisa internet, o la ciudad está fuera de la zona de SMHI."))) +
            hint(L("Forecast from SMHI, Nordic area only. Town lookup by Open-Meteo.",
                   "Pronóstico de SMHI, solo zona nórdica. Búsqueda de ciudad por Open-Meteo.")));
  b += card(title("ics_url", L("Calendar link (ICS)", "Enlace de calendario (ICS)")) +
            "<input type=url id=ics_url name=ics_url value=\"" + esc(s.icsUrl) + "\">" +
            status(c.calendarStatus, String(c.events.size()) + " " + L("events in the coming week", "eventos en la próxima semana"),
                   L("Could not read the calendar link", "No se pudo leer el calendario")) +
            hint(L("Paste the secret or public .ics address of your calendar", "Pega la dirección .ics de tu calendario")));
  bool fromOpenStrength = s.trainSource == "openstrength";
  b += card(title("train_source", "🏃 " + L("Training from", "Entrenamiento desde")) + "<select id=train_source name=train_source>" +
            option("intervals", "Intervals.icu", !fromOpenStrength) + option("openstrength", "OpenStrength", fromOpenStrength) + "</select>" +
            hint(L("Only one is used. 40 minutes of training = one meal.", "Solo se usa uno. 40 minutos de entreno = una comida.")));
  String key = title("intervals_key", "🏃 " + L("Training (Intervals.icu, optional)", "Entrenamiento (Intervals.icu, opcional)")) +
               "<input type=password id=intervals_key name=intervals_key autocomplete=off placeholder='" + L("API key", "Clave API") + "'>";
  if (!s.intervalsKey.empty())
    key += hint(L("A key is saved. Leave empty to keep it.", "Hay una clave guardada. Déjalo vacío para mantenerla.")) +
           "<label class=toggle><input type=checkbox name=forget_key value=1>" + L("Remove the key", "Borrar la clave") + "</label>";
  b += card(key + (fromOpenStrength ? String() : status(c.trainingStatus, L("Connected", "Conectado"), L("Could not log in", "No se pudo acceder"))) +
            hint(L("From Settings → Developer Settings on intervals.icu. 40 minutes of training = one meal.",
                   "En Settings → Developer Settings de intervals.icu. 40 minutos de entreno = una comida.")));
  String osKey = title("os_key", "🏃 OpenStrength") + "<label class=title for=os_url>" + L("Server address", "Dirección del servidor") +
                 "</label><input type=url id=os_url name=os_url maxlength=200 placeholder='https://' value=\"" + esc(s.openStrengthUrl) + "\">" +
                 "<input type=password id=os_key name=os_key autocomplete=off placeholder='" + L("API key", "Clave API") + "'>";
  if (!s.openStrengthKey.empty())
    osKey += hint(L("A key is saved. Leave empty to keep it.", "Hay una clave guardada. Déjalo vacío para mantenerla.")) +
             "<label class=toggle><input type=checkbox name=forget_os_key value=1>" + L("Remove the key", "Borrar la clave") + "</label>";
  String osBad = c.trainingStatus == "mode" ? L("The key must be in the mode \"each\" (profile page in OpenStrength)",
                                                 "La clave debe estar en el modo \"each\" (página de perfil en OpenStrength)")
                                             : L("Could not log in", "No se pudo acceder");
  b += card(osKey + (fromOpenStrength ? status(c.trainingStatus, L("Connected", "Conectado"), osBad) : String()));
  b += "</div><div class=row><button>" + L("Save", "Guardar") + "</button></div></form><div class=cols>";

  String dates = "<label class=title>" + L("Dates to remember", "Fechas para recordar") + "</label>";
  for (size_t i = 0; i < s.dates.size(); i++)
    dates += "<form class=list method=post action=/date/del><span><b>" + esc(s.dates[i].yearly ? s.dates[i].day.substr(5) : s.dates[i].day) +
             "</b> " + esc(s.dates[i].text) + (s.dates[i].yearly ? " ↻" : "") + "</span><input type=hidden name=id value=" +
             String(i) + "><button class=small>" + L("Remove", "Borrar") + "</button></form>";
  dates += "<form class=stack method=post action=/date/add><input type=date name=day required><input type=text name=text "
           "maxlength=60 placeholder='" + L("What is it?", "¿Qué es?") + "' required><label class=toggle><input type=checkbox "
           "name=yearly value=1 checked>" + L("Every year", "Cada año") + "</label><button>" + L("Add", "Añadir") + "</button></form>";
  b += card(dates);

  String ssid, pass;
  savedWifi(ssid, pass);
  b += card("<label class=title>📶 Wi-Fi</label><form class=stack method=post action=/wifi><input type=text name=ssid placeholder='" +
            L("Network name", "Nombre de la red") + "' value=\"" + esc(ssid.c_str()) + "\" required><input type=password name=password "
            "placeholder='" + L("Password", "Contraseña") + "'><button>" + L("Connect", "Conectar") + "</button></form>" +
            hint(L("The TVgotchi network disappears while it connects. If it fails, it comes back. You can also start it from the menu: My own Wi-Fi.",
                   "La red TVgotchi desaparece mientras se conecta. Si falla, vuelve. También puedes activarla desde el menú: Mi propia red wifi.")));

  String up = "<label class=title>" + L("Update", "Actualizar") + "</label>" + hint(L("Installed version", "Versión instalada") + ": " TV_VERSION);
  if (updateState == "latest") up += "<p class=ok>✓ " + L("You have the newest version.", "Ya tienes la última versión.") + "</p>";
  if (updateState == "offline") up += "<p class=bad>" + L("Could not reach GitHub. Check the internet.", "No se pudo conectar con GitHub. Revisa internet.") + "</p>";
  if (updateState == "failed") up += "<p class=bad>" + L("The update failed. Try again.", "La actualización ha fallado. Inténtalo de nuevo.") + "</p>";
  if (updateState == "available") {
    up += "<p class=ok>" + L("New version", "Versión nueva") + ": " + found + "</p>" +
          buttonForm("/update/install", L("Update now", "Actualizar ahora"), L("Update now?", "¿Actualizar ahora?"));
  } else {
    up += buttonForm("/update/check", L("Check for update", "Buscar actualización"));
  }
  up += "<form class=stack method=post action=/update/upload enctype=multipart/form-data><input type=file name=file accept=.bin required>"
        "<button class=small>" + L("Install from a file", "Instalar desde un archivo") + "</button></form>" +
        hint(L("The file is called tvgotchi-app.bin.", "El archivo se llama tvgotchi-app.bin."));
  b += card(up);

  b += card("<label class=title>" + L("Before you give it away", "Antes de regalarlo") + "</label>" +
            hint(L("Keeps your settings and dates. Erases the life, vacation mode, your code, the Wi-Fi and its password. "
                   "The screen then shows your start message until key 3 is pressed.",
                   "Guarda tus ajustes y fechas. Borra la vida, las vacaciones, tu código, el wifi y su clave. "
                   "La pantalla muestra tu mensaje de inicio hasta que se pulse el botón 3.")) +
            buttonForm("/parcel", "🎁 " + L("Prepare for a parcel", "Preparar para un paquete"), L("Prepare now? Save your settings first.",
                                                                                                "¿Preparar ahora? Guarda antes tus ajustes.")));
  b += card(buttonForm("/reset", L("Reset everything", "Borrar todo"),
                       L("Erase everything: companion, settings, dates, code and Wi-Fi?",
                         "¿Borrar todo: compañía, ajustes, fechas, código y wifi?"), "danger"));
  b += "</div>";
  b += F("<script>const f=document.getElementById('f');f.onsubmit=()=>f.elements.character.value===f.dataset.current"
         "||f.dataset.egg||confirm(f.dataset.reborn);document.querySelectorAll('[data-ask]').forEach(x=>x.onsubmit=()=>confirm(x.dataset.ask));"
         "fetch('/clock',{method:'POST',body:new URLSearchParams({now:Math.floor(Date.now()/1000)})})</script>");
  sendPage(b, true);
}

// ---- what the buttons on the page do ----

// Only accept form posts that come from our own pages.
static bool sameOrigin() {
  String origin = server.header("Origin");
  return origin.isEmpty() || origin == "http://" + server.hostHeader();
}

static bool allowed() {
  if (sameOrigin() && loggedIn()) return true;
  server.send(403, "text/plain", "Locked");
  return false;
}

static void back(const char *to = "/") {
  server.sendHeader("Location", to);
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
  if (!allowed()) return;
  tv::State &s = game->s;
  tv::Cache &c = game->c;
  double t = now();
  game->tick(t);                                     // settle time under the old settings
  std::string shownNow = figureUsable(s.character) ? s.character : "dog";   // a missing file shows the space dog but changes nothing
  std::string chosen = arg("character", 24);
  if (chosen != shownNow && (chosen == "dog" || figureUsable(chosen))) game->setCharacter(chosen, t);
  std::string figureLanguage = arg("figure_language", 3);
  bool known = figureUsable(s.character) ? figureHasLanguage(figureLanguage.c_str())
                                         : figureLanguage == "en" || figureLanguage == "es" || figureLanguage == "sv";
  if (known) s.figureLanguage = figureLanguage;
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
  std::string source = arg("train_source", 12) == "openstrength" ? "openstrength" : "intervals";
  std::string osUrl = arg("os_url", 200), osKey = arg("os_key", 100);
  bool newSource = source != s.trainSource;
  if (osUrl != s.openStrengthUrl) { s.openStrengthUrl = osUrl; newSource = true; }
  if (server.arg("forget_os_key") == "1") { s.openStrengthKey.clear(); newSource = true; }
  else if (!osKey.empty() && osKey != s.openStrengthKey) { s.openStrengthKey = osKey; newSource = true; }
  if (newSource) {                                   // only training after this counts, as with a new Intervals.icu key
    s.trainSource = source; s.trained.clear(); s.counted.clear(); s.trainSince = t; c.trainingStatus.clear();
  }
  changed = true;
  fetchNow();                                        // so the page can say at once if something is wrong
  back("/?saved=1");
}

static void preview() {
  server.sendHeader("Cache-Control", "max-age=300");
  static uint8_t file[tv::PACKAGE_MAX_PREVIEW];
  size_t size;
  if (server.arg("n").toInt() == 1 && figurePreview(file, size)) server.send_P(200, "image/bmp", (const char *)file, size);
  else server.send_P(200, "image/bmp", (const char *)DOG_PREVIEW, sizeof DOG_PREVIEW);
}

static void done(const String &text) {
  sendPage(card("<p class=ok>" + text + "</p>"), false);
}

static void uploading() {
  HTTPUpload &u = server.upload();
  if (u.status == UPLOAD_FILE_START) {
    uploadAllowed = sameOrigin() && loggedIn() && Update.begin(UPDATE_SIZE_UNKNOWN);
  } else if (u.status == UPLOAD_FILE_WRITE && uploadAllowed) {
    if (Update.write(u.buf, u.currentSize) != u.currentSize) { Update.abort(); uploadAllowed = false; }
  } else if (u.status == UPLOAD_FILE_ABORTED && uploadAllowed) {
    Update.abort();
    uploadAllowed = false;
  }
}

static void figureUploading() {
  HTTPUpload &u = server.upload();
  if (u.status == UPLOAD_FILE_START) {
    figureUpload = sameOrigin() && loggedIn() && figureInstallBegin(0);
  } else if (u.status == UPLOAD_FILE_WRITE && figureUpload) {
    if (!figureInstallWrite(u.buf, u.currentSize)) { figureInstallAbort(); figureUpload = false; }
  } else if (u.status == UPLOAD_FILE_ABORTED && figureUpload) {
    figureInstallAbort();
    figureUpload = false;
  }
}

// A new character: it replaces the old one, and a new egg of it comes (the same one again is only an update).
static void figureInstalled(const std::string &id) {
  game->installed(id, now());
  changed = true;
  figureState = "installed";
  offers.clear();
}

static void figureUploaded() {
  if (!allowed()) return;
  std::string id, why = "no file was received";
  if (figureUpload) why = figureInstallEnd(id);
  figureUpload = false;
  if (why.empty()) figureInstalled(id);
  else figureState = String("failed:") + why.c_str();
  back();
}

static void uploaded() {
  if (!allowed()) return;
  if (uploadAllowed && Update.end(true)) {
    done(L("Updated. It is starting again.", "Actualizado. Se está reiniciando."));
    request = WEB_RESTART;
  } else {
    updateState = "failed";
    back();
  }
  uploadAllowed = false;
}

static void routes() {
  server.on("/", HTTP_GET, page);
  server.on("/preview", HTTP_GET, preview);
  server.on("/save", HTTP_POST, save);
  server.on("/code", HTTP_POST, [] {
    String code = server.arg("code");
    if (!sameOrigin() || admin("hash").length() || code.length() < 4 || code.length() > 32) return back();
    setCode(code);
    server.sendHeader("Set-Cookie", "session=" + admin("session") + "; Path=/; HttpOnly; SameSite=Strict; Max-Age=31536000");
    back();
  });
  server.on("/login", HTTP_POST, [] {
    if (!sameOrigin()) return back();
    if (failures >= 5 && millis() - failedAt < 60000) return codePage(L("Too many tries. Wait a minute.", "Demasiados intentos. Espera un minuto."));
    if (failures >= 5) failures = 0;
    if (admin("hash").length() && hashCode(server.arg("code"), admin("salt")) == admin("hash")) {
      failures = 0;
      server.sendHeader("Set-Cookie", "session=" + admin("session") + "; Path=/; HttpOnly; SameSite=Strict; Max-Age=31536000");
      return back();
    }
    failures++;
    failedAt = millis();
    codePage(L("Wrong code", "Código incorrecto"));
  });
  server.on("/wifi", HTTP_POST, [] {
    if (!allowed()) return;
    std::string ssid = arg("ssid", 32);
    if (!ssid.empty()) { saveWifi(ssid.c_str(), server.arg("password")); request = WEB_WIFI; }
    back("/?saved=1");
  });
  server.on("/date/add", HTTP_POST, [] {
    if (!allowed()) return;
    int day;
    std::string date = arg("day", 10), text = arg("text", 60);
    if (tv::parseDay(date, day) && !text.empty() && game->s.dates.size() < 30) {
      game->s.dates.push_back({date, text, server.arg("yearly") == "1"});
      changed = true;
    }
    back("/?saved=1");
  });
  server.on("/date/del", HTTP_POST, [] {
    if (!allowed()) return;
    size_t i = server.arg("id").toInt();
    if (server.hasArg("id") && i < game->s.dates.size()) { game->s.dates.erase(game->s.dates.begin() + i); changed = true; }
    back("/?saved=1");
  });
  server.on("/parcel", HTTP_POST, [] {
    if (!allowed()) return;
    done(L("Ready. The screen shows your start message. You can close this page.",
           "Listo. La pantalla muestra tu mensaje de inicio. Puedes cerrar esta página."));
    request = WEB_PARCEL;
  });
  server.on("/reset", HTTP_POST, [] {
    if (!allowed()) return;
    done(L("Everything is erased. It is starting again.", "Todo borrado. Se está reiniciando."));
    request = WEB_RESET;
  });
  server.on("/update/check", HTTP_POST, [] {
    if (!allowed()) return;
    found = newestVersion(foundUrl, foundSum);
    updateState = found == "?" ? "offline" : found.isEmpty() ? "latest" : "available";
    back();
  });
  server.on("/update/install", HTTP_POST, [] {
    if (!allowed() || updateState != "available") return back();
    sendPage(card("<p class=ok>" + L("Updating. This takes a few minutes, do not unplug.",
                                     "Actualizando. Tarda unos minutos, no lo desenchufes.") + "</p>"), false,
             "<meta http-equiv=refresh content='90;url=/'>");
    request = WEB_INSTALL;
  });
  server.on("/update/upload", HTTP_POST, uploaded, uploading);
  server.on("/figures/upload", HTTP_POST, figureUploaded, figureUploading);
  server.on("/figures/check", HTTP_POST, [] {
    if (!allowed()) return;
    figureState = availableFigures(offers) ? (offers.empty() ? "none" : "found") : "offline";
    back();
  });
  server.on("/figures/install", HTTP_POST, [] {
    if (!allowed()) return;
    String id = server.arg("id");
    for (const FigureOffer &o : offers) {
      if (o.id != id) continue;
      std::string installed, why = installFigure(o.url, o.sha256, installed);
      if (why.empty()) figureInstalled(installed);
      else figureState = String("failed:") + why.c_str();
      break;
    }
    back();
  });
  server.on("/clock", HTTP_POST, [] {              // used when there is no internet time
    if (!allowed()) return;
    double phone = server.arg("now").toDouble();
    if (!clockKnown() && phone > 1750000000) {
      timeval tv_ = {(time_t)phone, 0};
      settimeofday(&tv_, nullptr);
      game->timeBecameKnown(phone);
      changed = true;
    }
    server.send(200);
  });
}

void webStart(tv::Game &g, void (*fetch)()) {
  game = &g;
  fetchNow = fetch;
  request = WEB_NOTHING;
  if (!routed) {
    routed = true;
    routes();
    static const char *wanted[] = {"Origin", "Cookie"};
    server.collectHeaders(wanted, 2);
  }
  server.begin();
}

void webHandle() { server.handleClient(); }
void webStop() { server.stop(); }
bool webChanged() { bool x = changed; changed = false; return x; }
WebRequest webRequest() { WebRequest x = request; request = WEB_NOTHING; return x; }
bool webInstall() {
  if (installUpdate(foundUrl, foundSum)) return true;
  updateState = "failed";
  return false;
}
