// Run on a computer:  g++ -std=c++11 -Wall -Ilib/core lib/core/*.cpp test/test_core.cpp -o /tmp/t && /tmp/t
#include "feeds.h"
#include "store.h"
#include "phrases.h"
#include "events.h"
#include "package.h"
#include <vector>
#include "feeds.h"
#include <cstring>
#include <set>
#include <string>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
using namespace tv;

static int failed = 0, total = 0;
#define CHECK(x) do { total++; if (!(x)) { failed++; printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)

static double at(int d, int h = 12, int m = 0) { return localTime(2026, 12, d, h, m, 0); }

// ---- packages: built here in memory, the same way tools/make_figures.py does it ----
typedef std::vector<uint8_t> Bytes;
static void put32(Bytes &b, size_t at, uint32_t v) { for (int i = 0; i < 4; i++) b[at + i] = (v >> (8 * i)) & 255; }
static Bytes makePackage(const char *id, const std::vector<std::string> &codes, const std::string &badLine = "", bool noEnglish = false) {
  Bytes f(PACKAGE_HEADER, 0);
  memcpy(&f[0], "TVGP", 4); f[4] = 1; f[5] = (uint8_t)codes.size(); f[6] = 42;
  memcpy(&f[28], id, strlen(id));
  Bytes preview(100, 'P');
  put32(f, 12, (uint32_t)f.size()); put32(f, 16, (uint32_t)preview.size()); f.insert(f.end(), preview.begin(), preview.end());
  uint32_t imageTable = (uint32_t)f.size(); f.resize(f.size() + 42 * 8);
  for (int i = 0; i < 42; i++) { put32(f, imageTable + i * 8, (uint32_t)f.size()); put32(f, imageTable + i * 8 + 4, 20 + i);
    f.insert(f.end(), 20 + i, (uint8_t)(i + 1)); }
  put32(f, 20, imageTable);
  uint32_t langTable = (uint32_t)f.size(); f.resize(f.size() + codes.size() * 12);
  put32(f, 24, langTable);
  for (size_t l = 0; l < codes.size(); l++) {
    std::string words = "Name " + codes[l] + std::string(1, 0);
    for (int i = 0; i < 42; i++) words += (i == 7 && !badLine.empty() ? badLine : "Line " + std::to_string(i) + " " + codes[l]) + std::string(1, 0);
    memcpy(&f[langTable + l * 12], (noEnglish && codes[l] == "en" ? std::string("xx") : codes[l]).c_str(), 3);
    put32(f, langTable + l * 12 + 4, (uint32_t)f.size()); put32(f, langTable + l * 12 + 8, (uint32_t)words.size());
    f.insert(f.end(), words.begin(), words.end());
  }
  f.resize(f.size() + 4);
  put32(f, 8, (uint32_t)f.size());
  put32(f, f.size() - 4, crc32(0, f.data(), f.size() - 4));
  return f;
}
static bool readBytes(void *context, uint32_t offset, void *buffer, uint32_t size) {
  const Bytes &b = *(const Bytes *)context;
  if ((uint64_t)offset + size > b.size()) return false;
  memcpy(buffer, &b[offset], size);
  return true;
}
static std::string openIt(Bytes &b, bool sum = true) { PackageInfo i; return packageOpen(readBytes, &b, (uint32_t)b.size(), sum, i); }

static Game fresh(double now) { Game g; g.start(now); return g; }

static bool has(const std::string &text, const char *part) {      // without regard to capital letters
  std::string a = text, b = part;
  for (char &c : a) c = (char)tolower((unsigned char)c);
  for (char &c : b) c = (char)tolower((unsigned char)c);
  return a.find(b) != std::string::npos;
}

// A made-up installed character, to see that its words are used and that the dog takes over when they are missing.
static Voice FAKE_EN, FAKE_ES;
static const Voice *fakeLookup(const char *character, const char *language) {
  if (std::string(character) != "star") return nullptr;                 // only "star" is installed
  if (std::string(language) == "en") return &FAKE_EN;
  if (std::string(language) == "es") return &FAKE_ES;
  return nullptr;
}
static void fill(Voice &v, const char *line) { const char **p = (const char **)&v; for (int i = 0; i < VOICE_LINES; i++) p[i] = line; }

int main() {
  setenv("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1);
  tzset();

  double t0 = at(1);
  struct { double after; Stage stage; } ages[] = {{9 * MINUTE_S, EGG}, {10 * MINUTE_S, BABY}, {2 * WEEK_S - 1, BABY},
      {2 * WEEK_S, TEEN}, {6 * WEEK_S - 1, TEEN}, {6 * WEEK_S, ADULT}, {52 * WEEK_S, ADULT}};
  for (auto &a : ages) { Game g = fresh(t0); CHECK(g.screen(t0 + a.after).stage == a.stage); }

  { Game g = fresh(t0); double n = t0 + HOUR_S;              // one meal lasts 56 hours, no saving
    g.press(FEED, n); g.press(FEED, n); g.press(FEED, n);
    CHECK(!g.screen(n + 55 * HOUR_S).hungry); CHECK(g.screen(n + 57 * HOUR_S).hungry);
    g.press(FEED, n + 57 * HOUR_S); CHECK(!g.screen(n + 57 * HOUR_S).hungry); }

  { Game g = fresh(t0); double n = at(6, 12, 5);             // training is food, up to a week
    CHECK(g.screen(n).hungry);
    std::vector<Activity> two = {{"a", "2026-12-06T08:00:00", 1200}, {"b", "2026-12-06T08:00:00", 1200}};
    g.addTraining(two, n); CHECK(std::fabs(g.s.stock - MEAL) < 1);
    g.addTraining(two, n); CHECK(std::fabs(g.s.stock - MEAL) < 1);
    g.addTraining({{"c", "2026-12-06T09:00:00", 30000}}, n); CHECK(g.s.stock == WEEK_S); }

  { Game g = fresh(at(5)); g.addTraining({{"old", "2026-12-02T08:00:00", 9000}}, at(5));
    CHECK(g.s.stock == MEAL); }

  { Game g = fresh(t0); g.setVacation(true, 0, t0 + DAY_S);  // vacation freezes, ends after 4 weeks
    Screen a = g.screen(t0 + 28 * DAY_S);
    CHECK(g.s.vacation && !a.hungry && a.stage == BABY);
    g.screen(t0 + 30 * DAY_S);
    CHECK(!g.s.vacation); CHECK(std::fabs(g.s.age - 2 * DAY_S) < 1); }

  { Game g = fresh(t0); g.s.name = "Ana"; g.prepare(t0 + 100);
    Screen a = g.screen(t0 + 100); CHECK(a.view == V_WELCOME); CHECK(a.say == "Hello Ana!");
    g.press(FEED, t0 + 101); CHECK(g.screen(t0 + 101).view == V_PET); }

  { Game g = fresh(t0); g.press(MENU, t0); CHECK(g.screen(t0).view == V_MENU);
    g.press(FEED, t0); CHECK(g.screen(t0).index == 1);
    CHECK(g.press(MENU, t0) == OPEN_SETTINGS); CHECK(g.screen(t0).view == V_PET);
    g.press(MENU, t0); g.press(CUDDLE, t0); CHECK(g.press(MENU, t0) == TURN_OFF);
    g.press(MENU, t0); g.press(FEED, t0); g.press(FEED, t0); CHECK(g.press(MENU, t0) == OPEN_HOTSPOT);
    g.press(MENU, t0); g.press(MENU, t0); CHECK(g.s.vacation);
    g.press(MENU, t0); CHECK(g.screen(t0 + 61).view == V_PET); }

  { Game g = fresh(t0); g.press(INFO, t0); CHECK(g.screen(t0).view == V_INFO);
    g.press(INFO, t0); CHECK(g.screen(t0).view == V_PET); }  // one page of messages, then closed

  { State s; s.name = ""; CHECK(fill("Yum! Thank you, {name}!", "") == "Yum! Thank you!");
    CHECK(fill("Hello {name}!", "") == "Hello!"); }

  { Game g; g.s.timeGuessed = true; g.start(FIRST_GUESS_TIME); g.screen(FIRST_GUESS_TIME + 700);
    g.timeBecameKnown(at(1)); CHECK(g.screen(at(1)).stage == BABY); CHECK(g.s.age < 800); }

  CHECK(asleep(at(1, 23), "22:00", "08:00")); CHECK(!asleep(at(1, 12), "22:00", "08:00"));
  { Game g = fresh(t0); g.s.birthday = "2000-12-01"; CHECK(g.screen(at(1, 12, 20)).view == V_BIRTHDAY);
    g.press(FEED, at(1, 12, 20)); CHECK(g.screen(at(1, 12, 20)).view == V_PET); }

  { const char *ics =
      "BEGIN:VCALENDAR\r\n"
      "BEGIN:VEVENT\r\nUID:1\r\nDTSTART:20261202T090000Z\r\nSUMMARY:Dentist\\, teeth\r\nEND:VEVENT\r\n"
      "BEGIN:VEVENT\r\nUID:2\r\nDTSTART;TZID=Europe/Stockholm:20260105T180000\r\nRRULE:FREQ=WEEKLY;BYDAY=MO,WE\r\n"
      "EXDATE;TZID=Europe/Stockholm:20261207T180000\r\nSUMMARY:Cho\r\n ir\r\nEND:VEVENT\r\n"
      "BEGIN:VEVENT\r\nUID:2\r\nRECURRENCE-ID:20261202T180000\r\nDTSTART:20261203T170000\r\nSUMMARY:Moved\r\nEND:VEVENT\r\n"
      "BEGIN:VEVENT\r\nUID:3\r\nDTSTART;VALUE=DATE:20001204\r\nRRULE:FREQ=YEARLY\r\nSUMMARY:Party\r\nEND:VEVENT\r\n"
      "BEGIN:VEVENT\r\nUID:4\r\nDTSTART:20261201T080000\r\nRRULE:FREQ=DAILY;COUNT=2\r\nSUMMARY:Pill\r\nEND:VEVENT\r\n"
      "BEGIN:VEVENT\r\nUID:5\r\nDTSTART:20260101T100000\r\nRRULE:FREQ=MONTHLY;BYDAY=-1FR\r\nSUMMARY:Far\r\nEND:VEVENT\r\n"
      "END:VCALENDAR\r\n";
    IcsReader r(at(1));
    for (const char *p = ics; *p; p++) r.feed(p, 1);
    std::string got;
    for (const Event &e : r.finish()) got += e.day.substr(8) + " " + e.time + " " + e.title + "|";
    printf("calendar: %s\n", got.c_str());
    CHECK(got == "01 08:00 Pill|02 08:00 Pill|02 10:00 Dentist, teeth|03 17:00 Moved|04  Party|"); }

  { State s; Cache c; s.dates = {{"2000-12-02", "Mum", true}};
    c.weather = {{at(1), 3.4f, 5}}; c.weatherAt = at(1); c.placeName = "Lund, Skåne";
    auto m = messages(s, c, at(1));
    for (auto &x : m) printf("  %s\n", x.c_str());
    CHECK(m.size() == 3); CHECK(m[0] == "Tomorrow: Mum"); CHECK(m[2] == "Lund: 3°, cloudy. Max 3° today."); }

  { State a; a.name = "A\tb\\n"; a.figureLanguage = "sv"; a.startupMessage = "two\nlines"; a.stock = 123.5; a.vacation = true;
    a.counted = {"i1@2026-12-01"}; a.dates = {{"2026-12-24", "Jul\nafton", true}};
    State b; unpack(pack(a), b);
    CHECK(pack(a) == pack(b)); CHECK(b.name == a.name); CHECK(b.figureLanguage == "sv"); CHECK(b.dates[0].text == "Jul\nafton"); }

  // ---- training from OpenStrength ----
  { State a; a.trainSource = "openstrength"; a.openStrengthUrl = "https://os.example.se"; a.openStrengthKey = "os_abc";
    State b; unpack(pack(a), b);
    CHECK(b.trainSource == "openstrength"); CHECK(b.openStrengthUrl == a.openStrengthUrl); CHECK(b.openStrengthKey == "os_abc");
    State old; unpack("name\tOld save\n", old);                    // a save from before: still Intervals.icu, nothing else set
    CHECK(old.trainSource == "intervals"); CHECK(old.openStrengthUrl.empty()); CHECK(old.openStrengthKey.empty()); }

  { double started = at(6, 8, 0); Activity a = workoutActivity(started, 40);
    CHECK(a.start == "2026-12-06T08:00:00"); CHECK(a.seconds == 2400); CHECK(a.id == std::to_string((long long)started));
    CHECK(workoutActivity(started + 1, 40).id != a.id); }

  { const std::string want = "https://os.example.se/api/v1/minutes?from=2026-12-03&to=2026-12-18";   // 14 days back and tomorrow
    CHECK(minutesUrl("https://os.example.se", at(17)) == want); CHECK(minutesUrl("https://os.example.se/", at(17)) == want);
    CHECK(minutesUrl("https://os.example.se//", at(17)) == want);
    CHECK(minutesUrl("http://192.168.1.5:3000", at(17)) == "http://192.168.1.5:3000/api/v1/minutes?from=2026-12-03&to=2026-12-18"); }

  { Game g = fresh(t0); double n = at(6, 12, 5);                  // 40 minutes from OpenStrength = one meal, counted once
    CHECK(g.screen(n).hungry);
    std::vector<Activity> w = {workoutActivity(at(6, 8, 0), 40)};
    g.addTraining(w, n); CHECK(std::fabs(g.s.stock - MEAL) < 1);
    g.addTraining(w, n); CHECK(std::fabs(g.s.stock - MEAL) < 1);
    g.addTraining({workoutActivity(at(6, 9, 0), 20)}, n); CHECK(std::fabs(g.s.stock - 1.5 * MEAL) < 1); }

  { Game g = fresh(at(5)); g.addTraining({workoutActivity(at(2, 8, 0), 60)}, at(5));   // before it was switched on: not counted
    CHECK(g.s.stock == MEAL); }

  { Game g = fresh(t0); g.seed(12345); std::set<std::string> heard; std::string previous; bool repeated = false;
    for (int i = 0; i < 60; i++) { g.press(FEED, t0 + HOUR_S + i); repeated = repeated || g.s.say == previous;
      previous = g.s.say; heard.insert(previous); }
    CHECK(!repeated); CHECK(heard.size() >= 7); }

  { Game g = fresh(t0); std::set<std::string> heard;        // idle talk varies, but holds still within a minute
    for (int i = 0; i < 100; i++) { double n = at(2, 9, 0) + i * NEWS_EVERY; g.s.stock = MEAL; g.s.sincePet = 0;
      std::string a = g.screen(n + 5).say; CHECK(a == g.screen(n + 35).say); heard.insert(a); }
    CHECK(heard.size() >= 8); }

  { Game g = fresh(t0); g.s.character = "dog"; g.c.weather = {{t0 + HOUR_S, -5.0f, 26}}; g.c.weatherAt = t0 + HOUR_S;
    bool snow = false;
    for (int i = 0; i < 60; i++) { g.press(CUDDLE, t0 + HOUR_S + i); snow = snow || g.s.say.find("now") != std::string::npos
        || g.s.say.find("SNOW") != std::string::npos; }
    CHECK(snow); }

  { Game g = fresh(t0); double now = t0 + HOUR_S;
    g.c.passes.resize(1); g.c.passes[0].start = now + 600;
    bool station = false, moonSaid = false, raw = false;
    for (int i = 0; i < 100; i++) { g.press(FEED, now + i); station = station || has(g.s.say, "station at") || has(g.s.say, "flying house");
      moonSaid = moonSaid || has(g.s.say, "moon"); raw = raw || g.s.say.find("{time}") != std::string::npos; }
    CHECK(station); CHECK(moonSaid); CHECK(!raw); }

  { Game g = fresh(t0); bool station = false;                // no pass, nothing made up
    for (int i = 0; i < 100; i++) { g.press(FEED, t0 + HOUR_S + i); station = station || has(g.s.say, "station at") || has(g.s.say, "flying house"); }
    CHECK(!station); }

  { Game g = fresh(t0); double solstice = 1797850800; bool replied = false;   // 21 December 2026, noon in Sweden
    for (int i = 0; i < 40; i++) { g.press(FEED, solstice + i); replied = replied || g.s.say.find("solstice") != std::string::npos; }
    CHECK(replied);
    std::string all; for (const std::string &m : messages(g.s, g.c, solstice)) all += m + "|";
    CHECK(all.find("Today: Winter solstice") != std::string::npos);
    CHECK(all.find("Tomorrow: Ursid") != std::string::npos);
    CHECK(skyEvents(g.s, "2027-08-02", "08:00").size() == 1);    // the eclipse, before it happens
    CHECK(skyEvents(g.s, "2027-08-02", "14:00").empty()); }

  { for (const SkyEvent &e : SKY_EVENTS) for (int es = 0; es < 2; es++) {     // every event fits in the bubble
      size_t n = strlen(es ? "Ma\xc3\xb1""ana: " : "Tomorrow: ") + strlen(SKY_EVENT_TEXT[e.kind][es]) + (*e.time ? 6 : 0);
      for (const char *p = SKY_EVENT_TEXT[e.kind][es]; *p; p++) n -= (*p & 0xC0) == 0x80;
      CHECK(n <= 48); } }

  { size_t longest = 0;                                     // every line must fit in the speech bubble
    CHECK(sizeof(Voice) / sizeof(char *) == (size_t)VOICE_LINES);
    for (const Voice &v : DOG_VOICES) {
      const char *const *all = v.fed;
      for (int i = 0; i < VOICE_LINES; i++) {
        CHECK(all[i] && *all[i]);
        size_t n = 0; for (const char *p = all[i]; *p; p++) n += (*p & 0xC0) != 0x80;
        longest = n > longest ? n : longest; } }
    CHECK(longest <= 48); }

  { Game g = fresh(t0);                                     // a year old: a week of goodbye, then an egg
    Screen a = g.screen(t0 + OLD_AT + 1); CHECK(a.stage == ADULT); CHECK(g.s.farewell == FAREWELL);
    CHECK(farewellLine(g.s) == "I'm old now... my time is near. A new egg comes in 7 days.");
    CHECK(g.screen(t0 + OLD_AT + 6 * DAY_S).stage == ADULT);
    CHECK(g.screen(t0 + OLD_AT + 8 * DAY_S).stage == EGG); CHECK(g.s.farewell == 0); }

  { Game g = fresh(t0); CHECK(g.s.character == "dog"); CHECK(g.s.figureLanguage == "en"); }   // the space dog is the start

  { Game g = fresh(t0); g.setCharacter("star", t0 + 60); CHECK(g.s.character == "star"); CHECK(g.s.farewell == 0); }  // an egg: at once
  { Game g = fresh(t0); double n = t0 + DAY_S; g.press(FEED, n); CHECK(g.screen(n).stage != EGG);
    g.setCharacter("star", n);                                // not an egg: gone at once, a new egg comes
    CHECK(g.s.character == "star"); CHECK(g.screen(n).stage == EGG); CHECK(g.s.farewell == 0);
    g.setCharacter("dog", n + 5); CHECK(g.s.character == "dog"); CHECK(g.screen(n + 5).stage == EGG); }
  { Game g = fresh(t0); double n = t0 + DAY_S; g.setCharacter("dog", n);        // the same one again: nothing happens
    CHECK(g.screen(n).stage != EGG); CHECK(g.s.age > 0.9 * DAY_S); }
  { Game g = fresh(t0); g.setCharacter("", t0); g.setCharacter("../x", t0); g.setCharacter("Star", t0);
    g.setCharacter("abcdefghijklmnopqrstuvwxyz", t0); CHECK(g.s.character == "dog"); }       // only plain names

  { Game g = fresh(t0); g.s.figureLanguage = "sv"; g.setCharacter("star", t0 + 60); g.setCharacter("dog", t0 + 120);
    CHECK(g.s.figureLanguage == "sv"); }                      // the choice of language stays when switching
  { Game g = fresh(t0); g.s.figureLanguage = "es"; g.installed("star", t0 + 60);       // a new package: new egg, English again
    CHECK(g.s.character == "star"); CHECK(g.s.figureLanguage == "en");
    g.s.figureLanguage = "es"; double n = t0 + DAY_S; g.press(FEED, n); g.installed("star", n);   // the same one: only an update
    CHECK(g.s.figureLanguage == "es"); CHECK(g.screen(n).stage != EGG); }

  { fill(FAKE_EN, "Hi from the star"); fill(FAKE_ES, "Hola desde la estrella"); voiceLookup = fakeLookup;
    Game g = fresh(t0); g.s.character = "star"; g.s.figureLanguage = "es"; g.press(FEED, t0 + HOUR_S);
    CHECK(g.s.say == "Hola desde la estrella");                                 // its words, in its language
    g.s.figureLanguage = "sv"; g.press(FEED, t0 + HOUR_S + 100);
    CHECK(g.s.say == "Hi from the star");                                       // no Swedish: English of its own
    g.s.character = "planet"; g.press(FEED, t0 + HOUR_S + 200);
    CHECK(g.s.say != "Hi from the star" && g.s.say != "Hola desde la estrella"); // not installed: the dog says it
    { bool swedishDog = g.s.say.compare(0, 5, "Today") == 0;                     // or a sky event of the day
      const char *const *all = DOG_VOICES[2].fed;
      for (int i = 0; i < VOICE_LINES; i++) swedishDog = swedishDog || g.s.say == all[i];
      CHECK(swedishDog); }
    voiceLookup = nullptr; }

  { CHECK(crc32(0, (const uint8_t *)"123456789", 9) == 0xCBF43926u);          // the well known check value
    Bytes f = makePackage("star", {"en", "es"}); PackageInfo info;
    CHECK(packageOpen(readBytes, &f, (uint32_t)f.size(), true, info) == ""); CHECK(info.id == "star"); CHECK(info.languages == 2);
    CHECK(packageCheckTexts(readBytes, &f, info) == ""); CHECK(packageHasLanguage(info, "es")); CHECK(!packageHasLanguage(info, "sv"));
    Voice v; char buffer[PACKAGE_MAX_TEXT]; std::string name;
    CHECK(packageVoice(readBytes, &f, info, "es", buffer, v, name) == ""); CHECK(name == "Name es");
    CHECK(std::string(v.fed[0]) == "Line 0 es"); CHECK(std::string(v.station[1]) == "Line 41 es"); CHECK(std::string(v.cold[1]) == "Line 29 es");
    CHECK(packageVoice(readBytes, &f, info, "sv", buffer, v, name) != "");
    CHECK(info.imageSize[PI_BIRTHDAY] == 20 + 32); CHECK(info.imageSize[moveImage(3, 2)] == 20 + 41); CHECK(petImage(3, 3, true) == 31); }
  { Bytes f = makePackage("star", {"en"}); f[200] ^= 1; CHECK(openIt(f) == "the file is damaged"); CHECK(openIt(f, false) == ""); }   // one bit
  { Bytes f = makePackage("star", {"en"}); f[0] = 'X'; CHECK(openIt(f) == "this is not a companion file"); }
  { Bytes f = makePackage("star", {"en"}); f[4] = 2; CHECK(openIt(f) == "made for another version of TVgotchi"); }
  { Bytes f = makePackage("star", {"en"}); f.pop_back(); CHECK(openIt(f) == "the file has the wrong size"); }
  { Bytes f = makePackage("star", {"en"}); f.resize(30); CHECK(openIt(f) == "the file is too short"); }
  { Bytes f = makePackage("Star", {"en"}); CHECK(openIt(f) == "the name of the character is not plain"); }
  { Bytes f = makePackage("../x", {"en"}); CHECK(openIt(f) == "the name of the character is not plain"); }
  { Bytes f = makePackage("star", {"es"}, "", false); CHECK(openIt(f) == "English is missing"); }
  { Bytes f = makePackage("star", {"en", "es"}, "", true); CHECK(openIt(f) == "English is missing"); }
  { Bytes f = makePackage("star", {"en", "en"}); CHECK(openIt(f) == "a language is there twice"); }
  { Bytes f = makePackage("star", {"en"}, std::string(49, 'a')); PackageInfo info;
    CHECK(packageOpen(readBytes, &f, (uint32_t)f.size(), true, info) == ""); CHECK(packageCheckTexts(readBytes, &f, info) == "a line is too long"); }
  { Bytes f = makePackage("star", {"en"}, std::string(48, 'a')); PackageInfo info;
    CHECK(packageOpen(readBytes, &f, (uint32_t)f.size(), true, info) == ""); CHECK(packageCheckTexts(readBytes, &f, info) == ""); }
  for (int n = 48; n <= 49; n++) {                       // the length is counted in letters, not bytes
    std::string line; for (int i = 0; i < n; i++) line += "\xc3\xb1";
    Bytes f = makePackage("star", {"en"}, line); PackageInfo info;
    CHECK(packageOpen(readBytes, &f, (uint32_t)f.size(), true, info) == "");
    CHECK(packageCheckTexts(readBytes, &f, info) == (n == 48 ? "" : "a line is too long")); }

  { Cache c; c.weather = {{at(1), -2.5f, 7}}; c.weatherAt = at(1); c.events = {{"2026-12-02", "09:00", "A\tb"}};
    c.passes = {{at(1), at(1) + 60}}; c.placeName = "Lund"; c.weatherStatus = "ok"; c.lat = 55.7;
    Cache d; unpackCache(packCache(c), d); CHECK(packCache(c) == packCache(d)); CHECK(d.events[0].title == "A\tb"); }

  printf("%d checks, %d failed\n", total, failed);
  return failed ? 1 : 0;
}
