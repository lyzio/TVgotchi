#include <Arduino.h>
#include <SPI.h>
#include <GxEPD2_BW.h>
#include <Preferences.h>
#include <U8g2_for_Adafruit_GFX.h>
#include <string>
#include <vector>
#include "config.h"
#include "draw.h"
#include "feeds.h"
#include "figures.h"
#include "sprites_data.h"

// Both versions of the Waveshare 2.7" screen are built in; which one is used is saved on the device.
using ScreenV1 = GxEPD2_BW<GxEPD2_270, GxEPD2_270::HEIGHT>;
using ScreenV2 = GxEPD2_BW<GxEPD2_270_GDEY027T91, GxEPD2_270_GDEY027T91::HEIGHT>;
static ScreenV1 epd1(GxEPD2_270(PIN_CS, PIN_DC, PIN_RST, PIN_BUSY));
static ScreenV2 epd2(GxEPD2_270_GDEY027T91(PIN_CS, PIN_DC, PIN_RST, PIN_BUSY));
static bool v2 = true;
static Adafruit_GFX *g = &epd2;                // the one in use
static U8G2_FOR_ADAFRUIT_GFX font;
static String last;                     // what is on the screen now

void drawBegin(bool switchVersion) {
  Preferences p;
  p.begin("screen", false);
  v2 = p.getBool("v2", true);
  if (switchVersion) { v2 = !v2; p.putBool("v2", v2); }
  pinMode(PIN_PWR, OUTPUT);
  digitalWrite(PIN_PWR, HIGH);
  SPI.begin(PIN_CLK, -1, PIN_DIN, PIN_CS);
  if (v2) { epd2.init(115200); epd2.setRotation(1); g = &epd2; }     // 264 x 176
  else { epd1.init(115200); epd1.setRotation(1); g = &epd1; }
  font.begin(*g);
  font.setFontMode(1);
}

void drawForget() { last = ""; }

// Unpacks a picture (PackBits) and draws it, row by row. byteAt gives the n:th byte of the packed picture.
template <typename F> static void unpackPicture(size_t size, F byteAt) {
  int x = 0;
  uint8_t row[33];
  int filled = 0, y = 0;
  auto put = [&](uint8_t b) {
    row[filled++] = b;
    if (filled == 33) { g->drawBitmap(x, y++, row, 264, 1, GxEPD_BLACK); filled = 0; }
  };
  for (size_t i = 0; i < size;) {
    uint8_t n = byteAt(i++);
    if (n < 128) for (int k = 0; k <= n; k++) put(byteAt(i++));
    else { uint8_t b = byteAt(i++); for (int k = 0; k < 257 - n; k++) put(b); }
  }
}

static uint8_t installedPicture[tv::PACKAGE_MAX_IMAGE];

// Picture number `index` (the order in package.h) of a character: from its package, or else the space dog's.
static void picture(const std::string &character, int index) {
  size_t size;
  if (character != "dog" && figureImage(character.c_str(), index, installedPicture, size))
    unpackPicture(size, [&](size_t i) { return installedPicture[i]; });
  else
    unpackPicture(DOG[index].size, [&](size_t i) { return pgm_read_byte(DOG[index].data + i); });
}

// The character that is shown: the chosen one if it is installed and undamaged, otherwise always the space dog.
static std::string shown(const tv::State &s) { return figureUsable(s.character) ? s.character : "dog"; }

static void use(int size, bool white = false) {
  const uint8_t *f = size >= 24 ? u8g2_font_helvB24_tf : size >= 18 ? u8g2_font_helvB18_tf
                   : size >= 14 ? u8g2_font_helvB14_tf : size >= 12 ? u8g2_font_helvB12_tf
                   : size >= 10 ? u8g2_font_helvB10_tf : u8g2_font_helvB08_tf;
  font.setFont(f);
  font.setFontMode(1);
  font.setForegroundColor(white ? GxEPD_WHITE : GxEPD_BLACK);
}

static void text(int x, int top, const std::string &s) {
  font.setCursor(x, top + font.getFontAscent());
  font.print(s.c_str());
}

static int width(const std::string &s) { return font.getUTF8Width(s.c_str()); }

static void centred(int top, const std::string &s, int size) {
  use(size);
  while (size > 8 && width(s) > 252) use(size -= 2);
  text((264 - width(s)) / 2, top, s);
}

static std::vector<std::string> wrap(const std::string &s, int wide) {
  std::vector<std::string> lines(1);
  size_t from = 0;
  while (from < s.size()) {
    size_t space = s.find(' ', from);
    if (space == std::string::npos) space = s.size();
    std::string word = s.substr(from, space - from);
    from = space + 1;
    while (word.size() && width(word) > wide) {       // cut a very long word, whole letters only
      do word.pop_back(); while (word.size() && (word.back() & 0xC0) == 0x80);
      if (word.size() && (word.back() & 0xC0) == 0xC0) word.pop_back();
    }
    if (word.empty()) continue;
    std::string trial = lines.back().empty() ? word : lines.back() + " " + word;
    if (width(trial) <= wide) lines.back() = trial;
    else lines.push_back(word);
  }
  return lines;
}

// Wrapped text, as large as fits, centred on the line `middle`.
static void block(int left, int wide, int middle, int high, const std::string &s, int size, bool centre) {
  std::vector<std::string> lines;
  int step;
  for (;; size -= 2) {
    use(size);
    lines = wrap(s, wide);
    step = font.getFontAscent() - font.getFontDescent() + 2;
    if ((int)lines.size() * step <= high || size <= 8) break;
  }
  int y = middle - (int)lines.size() * step / 2;
  for (const std::string &line : lines) {
    text(centre ? left + (wide - width(line)) / 2 : left, y, line);
    y += step;
  }
}

// quick: partial update without blinking (V2 only). keep: stay powered, so the next quick update can follow.
template <typename D, typename F> static void render(D &epd, F paint, bool quick, bool keep) {
  if (quick) epd.setPartialWindow(0, 0, 264, 176);
  else epd.setFullWindow();
  epd.firstPage();
  do {
    epd.fillScreen(GxEPD_WHITE);
    paint();
  } while (epd.nextPage());
  if (keep) epd.powerOff();             // keeps the picture in memory
  else epd.hibernate();
}

template <typename F> static void show(const String &signature, F paint, bool menu = false, bool keep = false) {
  if (signature == last) return;
  bool quick = v2 && menu && last.startsWith("menu");
  last = signature;
  if (v2) render(epd2, paint, quick, menu || keep);
  else render(epd1, paint, false, false);
}

// A small note in the bottom right corner, on one or two lines so it does not cover the figure.
static void hint(const char *s, int top = 162) {
  use(10);
  g->fillRect(264 - width(s) - 8, top - 2, width(s) + 8, 16, GxEPD_WHITE);
  text(264 - width(s) - 4, top, s);
}

void drawGame(const tv::Screen &v, const tv::State &s) {
  bool es = s.language == "es";
  std::string who = shown(s);
  String sig = String(v.view == tv::V_MENU ? "menu" : "") + (int)v.view + "|" + who.c_str() + (int)v.stage + (int)v.mood + "|" + v.say.c_str() + "|" +
               v.index + "|" + s.language.c_str() + "|" + s.name.c_str();
  for (const std::string &l : v.lines) sig += String("|") + l.c_str();
  show(sig, [&]() {
    if (v.view == tv::V_WELCOME) {
      picture(who, tv::PI_WELCOME);
      block(14, 236, 60, 104, v.say, 24, true);
      hint(es ? "pulsa un botón" : "press a button");
    } else if (v.view == tv::V_BIRTHDAY) {
      picture(who, tv::PI_BIRTHDAY);
      std::string hi = es ? "¡Feliz cumpleaños" : "Happy birthday";
      if (s.name.empty()) centred(3, hi + "!", 18);
      else { centred(3, hi + ",", 18); centred(25, s.name + "!", 18); }
    } else if (v.view == tv::V_MENU) {
      centred(8, es ? "Menú" : "Menu", 18);
      for (size_t i = 0; i < v.lines.size(); i++) {
        int y = 33 + i * 25;
        bool chosen = (int)i == v.index;
        if (chosen) g->fillRoundRect(20, y, 225, 22, 7, GxEPD_BLACK);
        else g->drawRoundRect(20, y, 225, 22, 7, GxEPD_BLACK);
        use(12, chosen);
        text(34, y + 4, v.lines[i]);
      }
      centred(160, es ? "1 bajar  2 subir  3 elegir  4 salir" : "1 down  2 up  3 choose  4 close", 10);
    } else if (v.view == tv::V_INFO) {
      centred(6, "Info", 18);
      size_t first = v.index * 3;
      for (size_t i = first; i < v.lines.size() && i < first + 3; i++)
        block(12, 240, 55 + (i - first) * 42, 40, v.lines[i], 14, false);
      centred(160, std::to_string(v.index + 1) + "/" + std::to_string((v.lines.size() + 2) / 3), 10);
    } else {
      bool talking = !v.say.empty() && v.stage != tv::EGG;
      picture(who, tv::petImage(v.stage, v.mood, talking));
      if (talking) block(142, 104, 76, 108, v.say, 12, false);
    }
  }, v.view == tv::V_MENU, v.mood == tv::HAPPY);
}

// A short hop after food or a cuddle. Only V2 screens can do this without blinking.
void drawMove(const tv::Screen &v, const tv::State &s, bool (*interrupted)()) {
  if (!v2 || v.view != tv::V_PET || v.mood != tv::HAPPY || v.say.empty() || v.stage == tv::EGG) return;
  std::string who = shown(s);
  for (int i = 1; i <= 6 && !interrupted(); i++) {
    int step = i % 3;                   // 1, 2, 0 and once more
    int img = step ? tv::moveImage(v.stage, step) : tv::petImage(v.stage, v.mood, true);
    render(epd2, [&]() {
      picture(who, img);
      block(142, 104, 76, 108, v.say, 12, false);
    }, true, true);
  }
  epd2.hibernate();
}

void drawWifiSetup(const String &language, const String &password, const String &address) {
  bool es = language == "es";
  show("wifi" + language + password + address, [&]() {
    centred(8, es ? "Conéctate a mi red" : "Connect to my network", 18);
    centred(34, es ? "para cambiar mis ajustes" : "to edit my settings and", 12);
    centred(50, es ? "y conectarme al wifi" : "connect me to Wi-Fi", 12);
    g->drawRoundRect(16, 70, 232, 80, 10, GxEPD_BLACK);
    centred(78, std::string(es ? "Red" : "Network") + ": TVgotchi", 14);
    centred(101, std::string(es ? "Clave" : "Password") + ": " + password.c_str(), 14);
    centred(126, std::string("http://") + address.c_str(), 12);
    centred(158, es ? "Botón 3 o 4: saltar" : "Key 3 or 4: skip", 10);
  });
}

void drawSettings(const String &language, const String &address) {
  bool es = language == "es";
  show("set" + language + address, [&]() {
    centred(30, es ? "Página de ajustes" : "Settings page", 18);
    centred(70, es ? "En la misma red wifi, abre:" : "On the same Wi-Fi, open:", 12);
    centred(94, std::string("http://") + address.c_str(), 14);
    centred(140, es ? "Se cierra en 10 minutos" : "Closes after 10 minutes", 10);
    centred(158, es ? "Botón 3 o 4: cerrar" : "Key 3 or 4: close", 10);
  });
}

void drawOff(const String &language) {
  bool es = language == "es";
  show("off" + language, [&]() {
    centred(50, es ? "¡Buenas noches!" : "Good night!", 24);
    centred(100, es ? "Pulsa el botón 3" : "Press key 3", 14);
    centred(122, es ? "para despertarme." : "to wake me.", 14);
  });
}

// Shown in the parcel: the start message of your choice, until somebody presses key 3.
void drawParcel(const tv::State &s) {
  bool es = s.language == "es";
  std::string say = s.startupMessage.empty() ? tv::fill(es ? "¡Hola {name}!" : "Hello {name}!", s.name) : s.startupMessage;
  std::string who = shown(s);
  show("parcel", [&]() {
    picture(who, tv::PI_WELCOME);
    block(14, 236, 60, 104, say, 24, true);
    hint(es ? "Pulsa el botón 3" : "Press key 3", 147);
    hint(es ? "para despertarme" : "to wake me");
  });
}

void drawUpdating(const String &language) {
  bool es = language == "es";
  show("updating" + language, [&]() {
    centred(56, es ? "Actualizando..." : "Updating...", 24);
    centred(108, es ? "No me desenchufes." : "Do not unplug me.", 14);
  });
}
