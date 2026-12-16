// TVgotchi on an ESP32. It sleeps lightly between key presses; Wi-Fi is only on when needed.
#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>
#include <driver/gpio.h>
#include <driver/rtc_io.h>
#include <memory>
#include <esp_sleep.h>
#include <time.h>
#include "config.h"
#include "draw.h"
#include "figures.h"
#include "net.h"
#include "store.h"
#include "web.h"

SET_LOOP_TASK_STACK_SIZE(16 * 1024);          // secure connections need room

static tv::Game game;
static double guessFrom, lastRefresh = 0, lastSave = 0;

static const int PINS[4] = {PIN_FEED, PIN_CUDDLE, PIN_MENU, PIN_INFO};   // same order as tv::Key

static double now() {
  if (!clockKnown()) return guessFrom + millis() / 1000.0;   // carry on until the real time is known
  double t = (double)time(nullptr);
  if (game.s.timeGuessed) game.timeBecameKnown(t);
  return t;
}

static void save() {
  std::string text = tv::pack(game.s);
  Preferences p;
  p.begin("tvgotchi", false);
  p.putBytes("state", text.data(), text.size());
  lastSave = now();
}

static void load() {
  Preferences p;
  p.begin("tvgotchi", false);
  size_t size = p.getBytesLength("state");
  if (!size) return;
  std::string text(size, 0);
  p.getBytes("state", &text[0], size);
  tv::unpack(text, game.s);
}

// -1 when no key is down. Returns after the key is let go.
static int readKey() {
  for (int i = 0; i < 4; i++) {
    if (digitalRead(PINS[i]) != LOW) continue;
    delay(30);
    if (digitalRead(PINS[i]) != LOW) continue;
    for (int w = 0; w < 300 && digitalRead(PINS[i]) == LOW; w++) delay(10);
    return i;
  }
  return -1;
}

static Fetch *job = nullptr;          // a download in progress

static void prepare(Fetch &f) {
  f.s = game.s;
  f.c = game.c;
}

// Take over what was downloaded.
static void collect(Fetch &f) {
  useZone(game.s.timezone);
  if (!f.clock) return;
  double t = now();
  game.c = f.c;
  if (!f.training.empty() || f.c.trainingStatus == "ok") game.addTraining(f.training, t);
  lastRefresh = t;
  save();
  saveCache(game.c);
}

// Downloads in the background, so the keys keep working.
static void fetchTask(void *) {
  if (connectWifi()) fetchAll(*job, job->s.lastTick);
  wifiOff();
  job->done = true;
  vTaskDelete(nullptr);
}

static void startFetch() {
  lastRefresh = now();
  job = new Fetch();
  prepare(*job);
  if (xTaskCreatePinnedToCore(fetchTask, "fetch", 16384, nullptr, 1, nullptr, 0) != pdPASS) { delete job; job = nullptr; }
}

static void finishFetch() {
  if (!job || !job->done) return;
  collect(*job);
  delete job;
  job = nullptr;
}

// Used by the settings page, when something was saved while the home network is connected.
static void fetchNow() {
  if (WiFi.status() != WL_CONNECTED) return;
  std::unique_ptr<Fetch> f(new Fetch());
  prepare(*f);
  fetchAll(*f, now());
  collect(*f);
}

static bool anyKey() {
  for (int pin : PINS) if (digitalRead(pin) == LOW) return true;
  return false;
}

static void deepSleep() {
  while (digitalRead(PIN_MENU) == LOW) delay(10);
  digitalWrite(PIN_PWR, LOW);
  rtc_gpio_pullup_en((gpio_num_t)PIN_MENU);
  rtc_gpio_pulldown_dis((gpio_num_t)PIN_MENU);
  esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON);
  esp_sleep_enable_ext0_wakeup((gpio_num_t)PIN_MENU, 0);
  esp_deep_sleep_start();
}

static void turnOff() {
  save();
  drawForget();
  drawOff(game.s.language.c_str());
  deepSleep();
}

// Before it is sent to someone: forget us, show the start message, sleep until key 3.
static void parcel() {
  game.prepare(now());
  game.c = tv::Cache();
  forgetWifi();
  forgetAdmin();
  saveCache(game.c);
  save();
  drawForget();
  drawParcel(game.s);
  deepSleep();
}

// The settings page, on the home network or on its own hotspot, until closed or 10 minutes pass.
static void settings(bool ownNetwork = false) {
  while (job) { delay(100); finishFetch(); }
  for (;;) {
    bool hotspot = ownNetwork || !connectWifi();
    if (hotspot) {
      WiFi.disconnect(true);
      WiFi.mode(WIFI_AP_STA);
      WiFi.softAP("TVgotchi", hotspotPassword().c_str());
    }
    webStart(game, fetchNow);
    drawForget();
    if (hotspot) drawWifiSetup(game.s.language.c_str(), hotspotPassword(), WiFi.softAPIP().toString());
    else drawSettings(game.s.language.c_str(), WiFi.localIP().toString());
    unsigned long opened = millis(), closing = 0;
    WebRequest asked = WEB_NOTHING;
    while (millis() - opened < SETTINGS_OPEN_S * 1000UL) {
      webHandle();
      int key = readKey();
      if (key == tv::MENU || key == tv::INFO) break;
      if (webChanged()) save();
      WebRequest r = webRequest();
      if (r != WEB_NOTHING) { asked = r; closing = millis() + 2000; }   // let the reply reach the phone first
      if (closing && millis() > closing) break;
      delay(5);
    }
    webStop();
    WiFi.softAPdisconnect(true);
    if (asked == WEB_PARCEL) { wifiOff(); parcel(); }
    if (asked == WEB_RESET) {
      game.reset(now());
      forgetWifi();
      forgetAdmin();
      saveCache(game.c);
      save();
      ESP.restart();
    }
    if (asked == WEB_RESTART) { save(); ESP.restart(); }
    if (asked == WEB_INSTALL) {
      drawForget();
      drawUpdating(game.s.language.c_str());
      if (connectWifi() && webInstall()) { save(); ESP.restart(); }
      continue;                                    // show the page again, with what went wrong
    }
    if (asked == WEB_WIFI) {
      wifiOff();
      ownNetwork = false;
      if (!connectWifi()) continue;                // wrong password: our own network comes back
    }
    break;
  }
  wifiOff();
  drawForget();
  lastRefresh = 0;                                // fetch with the new settings
}

void setup() {
  Serial.begin(115200);
  rtc_gpio_deinit((gpio_num_t)PIN_MENU);
  for (int pin : PINS) pinMode(pin, INPUT_PULLUP);
  delay(20);
  bool switchScreen = digitalRead(PIN_FEED) == LOW;   // key 1 held at start: the other screen version
  figuresBegin();                                     // the installed character, if there is one
  voiceLookup = figureVoice;
  load();
  loadCache(game.c);
  game.seed(esp_random());
  useZone(game.s.timezone);
  if (!game.s.lastTick) game.s.timeGuessed = true;
  guessFrom = game.s.lastTick ? game.s.lastTick : tv::FIRST_GUESS_TIME;
  game.start(now());
  drawBegin(switchScreen);
  save();
  for (int i = 0; i < 500 && anyKey(); i++) delay(10);   // the key that woke it must not count twice
  String ssid, password;
  if (!savedWifi(ssid, password) && !game.s.welcome) settings();
}

void loop() {
  int key = readKey();
  bool moved = false;
  if (key >= 0) {
    bool wasWelcome = game.s.welcome;
    tv::Action action = game.press((tv::Key)key, now());
    save();
    moved = key == tv::FEED || key == tv::CUDDLE;
    String ssid, password;
    if (action == tv::TURN_OFF) turnOff();
    if (action == tv::OPEN_HOTSPOT) settings(true);
    else if (action == tv::OPEN_SETTINGS || (wasWelcome && !savedWifi(ssid, password))) settings();
  }
  finishFetch();
  String ssid, password;
  if (!job && !game.s.welcome && savedWifi(ssid, password) && (lastRefresh == 0 || now() - lastRefresh >= REFRESH_EVERY_S))
    startFetch();

  tv::Screen screen = game.screen(now());
  drawGame(screen, game.s);
  if (moved) drawMove(screen, game.s, anyKey);
  if (now() - lastSave >= 600) save();

  if (job) { delay(20); return; }                  // stay awake while downloading
  bool busy = screen.view == tv::V_MENU || screen.view == tv::V_INFO || screen.mood == tv::HAPPY;
  for (int pin : PINS) gpio_wakeup_enable((gpio_num_t)pin, GPIO_INTR_LOW_LEVEL);
  esp_sleep_enable_gpio_wakeup();
  esp_sleep_enable_timer_wakeup((busy ? 5 : WAKE_EVERY_S) * 1000000ULL);
  esp_light_sleep_start();
}
