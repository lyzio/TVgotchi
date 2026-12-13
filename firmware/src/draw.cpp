#include <Arduino.h>
#include <SPI.h>
#include <GxEPD2_BW.h>
#include <U8g2_for_Adafruit_GFX.h>
#include <string>
#include <vector>
#include "config.h"
#include "draw.h"
#include "sprites_data.h"

#if SCREEN_V2
using Panel = GxEPD2_270_GDEY027T91;
#else
using Panel = GxEPD2_270;
#endif
static GxEPD2_BW<Panel, Panel::HEIGHT> epd(Panel(PIN_CS, PIN_DC, PIN_RST, PIN_BUSY));
static U8G2_FOR_ADAFRUIT_GFX font;
static String last;                     // what is on the screen now

void drawBegin() {
  pinMode(PIN_PWR, OUTPUT);
  digitalWrite(PIN_PWR, HIGH);
  SPI.begin(PIN_CLK, -1, PIN_DIN, PIN_CS);
  epd.init(115200);
  epd.setRotation(1);                   // 264 x 176
  font.begin(epd);
  font.setFontMode(1);
}

void drawForget() { last = ""; }

static void picture(const Image &image) {
  int x = 0;
  uint8_t row[33];
  int filled = 0, y = 0;
  auto put = [&](uint8_t b) {
    row[filled++] = b;
    if (filled == 33) { epd.drawBitmap(x, y++, row, 264, 1, GxEPD_BLACK); filled = 0; }
  };
  for (size_t i = 0; i < image.size;) {
    uint8_t n = pgm_read_byte(image.data + i++);
    if (n < 128) for (int k = 0; k <= n; k++) put(pgm_read_byte(image.data + i++));
    else { uint8_t b = pgm_read_byte(image.data + i++); for (int k = 0; k < 257 - n; k++) put(b); }
  }
}

static void use(int size, bool white = false) {
  const uint8_t *f = size >= 24 ? u8g2_font_helvB24_tf : size >= 18 ? u8g2_font_helvB18_tf
                   : size >= 14 ? u8g2_font_helvB14_tf : size >= 12 ? u8g2_font_helvB12_tf
                   : size >= 10 ? u8g2_font_helvB10_tf : u8g2_font_helvB08_tf;
  font.setFont(f);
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

// quick: partial update without blinking, for moving in the menu (V2 screens only).
template <typename F> static void show(const String &signature, F paint, bool menu = false) {
  if (signature == last) return;
  bool quick = SCREEN_V2 && menu && last.startsWith("menu");
  last = signature;
  if (quick) epd.setPartialWindow(0, 0, 264, 176);
  else epd.setFullWindow();
  epd.firstPage();
  do {
    epd.fillScreen(GxEPD_WHITE);
    paint();
  } while (epd.nextPage());
  if (menu) epd.powerOff();             // keeps the picture in memory for the next quick update
  else epd.hibernate();
}

static int characterNumber(const std::string &c) { return c == "astronaut" ? 1 : c == "planet" ? 2 : c == "dog" ? 3 : 0; }

void drawGame(const tv::Screen &v, const tv::State &s) {
  bool es = s.language == "es";
  int who = characterNumber(s.character);
  String sig = String(v.view == tv::V_MENU ? "menu" : "") + (int)v.view + "|" + who + (int)v.stage + (int)v.mood + "|" + v.say.c_str() + "|" +
               v.index + "|" + s.language.c_str() + "|" + s.name.c_str();
  for (const std::string &l : v.lines) sig += String("|") + l.c_str();
  show(sig, [&]() {
    if (v.view == tv::V_WELCOME) {
      picture(WELCOME[who * 2 + es]);
      block(14, 236, 60, 104, v.say, 24, true);
    } else if (v.view == tv::V_BIRTHDAY) {
      picture(BIRTHDAY[who]);
      std::string hi = es ? "¡Feliz cumpleaños" : "Happy birthday";
      if (s.name.empty()) centred(3, hi + "!", 18);
      else { centred(3, hi + ",", 18); centred(25, s.name + "!", 18); }
    } else if (v.view == tv::V_MENU) {
      centred(8, es ? "Menú" : "Menu", 18);
      for (size_t i = 0; i < v.lines.size(); i++) {
        int y = 36 + i * 29;
        bool chosen = (int)i == v.index;
        if (chosen) epd.fillRoundRect(20, y, 225, 25, 8, GxEPD_BLACK);
        else epd.drawRoundRect(20, y, 225, 25, 8, GxEPD_BLACK);
        use(12, chosen);
        text(34, y + 5, v.lines[i]);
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
      picture(PET[((who * 4 + v.stage) * 4 + v.mood) * 2 + talking]);
      if (talking) block(142, 104, 76, 108, v.say, 12, false);
    }
  }, v.view == tv::V_MENU);
}

void drawWifiSetup(const String &language, const String &password, const String &address) {
  bool es = language == "es";
  show("wifi" + language + password + address, [&]() {
    centred(8, es ? "Conéctate a mi red" : "Connect to my network", 18);
    centred(34, es ? "para cambiar mis ajustes" : "to edit my settings and", 12);
    centred(50, es ? "y conectarme al wifi" : "connect me to Wi-Fi", 12);
    epd.drawRoundRect(16, 70, 232, 80, 10, GxEPD_BLACK);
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
