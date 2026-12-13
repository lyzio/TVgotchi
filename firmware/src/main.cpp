// TVgotchi on an ESP32. It sleeps lightly between key presses; Wi-Fi is only on when needed.
#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>
#include <driver/gpio.h>
#include <driver/rtc_io.h>
#include <esp_sleep.h>
#include <time.h>
#include "config.h"
#include "draw.h"
#include "net.h"
#include "store.h"
#include "web.h"

static tv::Game game;
static double guessFrom, lastRefresh = 0, lastSave = 0;

static const int PINS[4] = {PIN_FEED, PIN_CUDDLE, PIN_MENU, PIN_INFO};   // same order as tv::Key

static double now() {
  if (clockKnown()) return (double)time(nullptr);
  return guessFrom + millis() / 1000.0;          // carry on until the real time is known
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

static void refresh() {
  lastRefresh = now();
  if (!connectWifi()) { wifiOff(); return; }
  syncClock();
  useZone(game.s.timezone);                       // the time sync resets it
  if (clockKnown()) {
    game.timeBecameKnown(now());
    lastRefresh = now();
    refreshAll(game, now());
    save();
  }
  wifiOff();
}

// The settings page, on the home network or on its own hotspot, until closed or 10 minutes pass.
static void settings() {
  bool hotspot = !connectWifi();
  if (hotspot) {
    WiFi.disconnect(true);
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP("TVgotchi", hotspotPassword().c_str());
  }
  webStart(game);
  drawForget();
  if (hotspot) drawWifiSetup(game.s.language.c_str(), hotspotPassword(), WiFi.softAPIP().toString());
  else drawSettings(game.s.language.c_str(), WiFi.localIP().toString());
  unsigned long opened = millis();
  while (millis() - opened < SETTINGS_OPEN_S * 1000UL) {
    webHandle();
    int key = readKey();
    if (key == tv::MENU || key == tv::INFO) break;
    if (webChanged()) save();
    if (webWifiChanged()) {
      unsigned long until = millis() + 2000;      // let the reply reach the phone first
      while (millis() < until) webHandle();
      break;
    }
    delay(5);
  }
  webStop();
  WiFi.softAPdisconnect(true);
  wifiOff();
  drawForget();
  lastRefresh = 0;                                // fetch with the new settings
}

static void turnOff() {
  save();
  drawForget();
  drawOff(game.s.language.c_str());
  while (digitalRead(PIN_MENU) == LOW) delay(10);
  digitalWrite(PIN_PWR, LOW);
  rtc_gpio_pullup_en((gpio_num_t)PIN_MENU);
  rtc_gpio_pulldown_dis((gpio_num_t)PIN_MENU);
  esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON);
  esp_sleep_enable_ext0_wakeup((gpio_num_t)PIN_MENU, 0);
  esp_deep_sleep_start();
}

void setup() {
  Serial.begin(115200);
  rtc_gpio_deinit((gpio_num_t)PIN_MENU);
  for (int pin : PINS) pinMode(pin, INPUT_PULLUP);
  load();
  game.seed(esp_random());
  useZone(game.s.timezone);
  if (!game.s.lastTick) game.s.timeGuessed = true;
  guessFrom = game.s.lastTick ? game.s.lastTick : tv::FIRST_GUESS_TIME;
  if (game.s.armed) forgetWifi();                 // the new owner starts without our network
  game.start(now());
  drawBegin();
  save();
  String ssid, password;
  if (!savedWifi(ssid, password) && !game.s.welcome) settings();
}

void loop() {
  int key = readKey();
  if (key >= 0) {
    bool wasWelcome = game.s.welcome;
    tv::Action action = game.press((tv::Key)key, now());
    save();
    String ssid, password;
    if (action == tv::TURN_OFF) turnOff();
    if (action == tv::OPEN_SETTINGS || (wasWelcome && !savedWifi(ssid, password))) settings();
  }
  if (!game.s.welcome && (lastRefresh == 0 || now() - lastRefresh >= REFRESH_EVERY_S)) refresh();

  tv::Screen screen = game.screen(now());
  drawGame(screen, game.s);
  if (now() - lastSave >= 600) save();

  bool busy = screen.view == tv::V_MENU || screen.view == tv::V_INFO || screen.mood == tv::HAPPY;
  for (int pin : PINS) gpio_wakeup_enable((gpio_num_t)pin, GPIO_INTR_LOW_LEVEL);
  esp_sleep_enable_gpio_wakeup();
  esp_sleep_enable_timer_wakeup((busy ? 5 : WAKE_EVERY_S) * 1000000ULL);
  esp_light_sleep_start();
}
