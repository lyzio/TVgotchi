// Run on a computer:  g++ -std=c++11 -Wall -Ilib/core lib/core/*.cpp test/test_core.cpp -o /tmp/t && /tmp/t
#include "feeds.h"
#include "store.h"
#include "phrases.h"
#include "events.h"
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

static Game fresh(double now) { Game g; g.start(now); return g; }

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

  { State a; a.name = "A\tb\\n"; a.startupMessage = "two\nlines"; a.stock = 123.5; a.vacation = true;
    a.counted = {"i1@2026-12-01"}; a.dates = {{"2026-12-24", "Jul\nafton", true}};
    State b; unpack(pack(a), b);
    CHECK(pack(a) == pack(b)); CHECK(b.name == a.name); CHECK(b.dates[0].text == "Jul\nafton"); }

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

  { Game g = fresh(t0); g.s.character = "astronaut"; double now = t0 + HOUR_S;
    g.c.passes.resize(1); g.c.passes[0].start = now + 600;
    bool station = false, moonSaid = false, raw = false;
    for (int i = 0; i < 100; i++) { g.press(FEED, now + i); station = station || g.s.say.find("station") != std::string::npos
        || g.s.say.find("ISS") != std::string::npos; moonSaid = moonSaid || g.s.say.find("moon") != std::string::npos;
      raw = raw || g.s.say.find("{time}") != std::string::npos; }
    CHECK(station); CHECK(moonSaid); CHECK(!raw); }

  { Game g = fresh(t0); g.s.character = "astronaut"; bool station = false;   // no pass, nothing made up
    for (int i = 0; i < 100; i++) { g.press(FEED, t0 + HOUR_S + i); station = station || g.s.say.find("station") != std::string::npos; }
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
    for (auto &character : VOICES) for (const Voice &v : character) {
      const char *const *all = v.fed;
      for (size_t i = 0; i < sizeof(Voice) / sizeof(char *); i++) {
        size_t n = 0; for (const char *p = all[i]; *p; p++) n += (*p & 0xC0) != 0x80;
        longest = n > longest ? n : longest; } }
    CHECK(longest <= 48); }

  { Game g = fresh(t0);                                     // a year old: a week of goodbye, then an egg
    Screen a = g.screen(t0 + OLD_AT + 1); CHECK(a.stage == ADULT); CHECK(g.s.farewell == FAREWELL);
    CHECK(farewellLine(g.s) == "I'm old now... my time is near. A new egg comes in 7 days.");
    CHECK(g.screen(t0 + OLD_AT + 6 * DAY_S).stage == ADULT);
    CHECK(g.screen(t0 + OLD_AT + 8 * DAY_S).stage == EGG); CHECK(g.s.farewell == 0); }

  { Game g = fresh(t0); g.setCharacter("dog", t0 + 60); CHECK(g.s.character == "dog"); CHECK(g.s.farewell == 0); }  // an egg
  { Game g = fresh(t0); g.setCharacter("dog", t0 + DAY_S); CHECK(g.s.character == "star"); CHECK(g.s.farewell == FAREWELL);
    g.setCharacter("star", t0 + DAY_S + 1); CHECK(g.s.farewell == 0); CHECK(g.s.nextCharacter.empty());
    g.setCharacter("dog", t0 + DAY_S + 2); CHECK(g.screen(t0 + 7 * DAY_S).stage != EGG);
    CHECK(g.screen(t0 + 9 * DAY_S).stage == EGG); CHECK(g.s.character == "dog"); CHECK(g.s.nextCharacter.empty()); }

  { Cache c; c.weather = {{at(1), -2.5f, 7}}; c.weatherAt = at(1); c.events = {{"2026-12-02", "09:00", "A\tb"}};
    c.passes = {{at(1), at(1) + 60}}; c.placeName = "Lund"; c.weatherStatus = "ok"; c.lat = 55.7;
    Cache d; unpackCache(packCache(c), d); CHECK(packCache(c) == packCache(d)); CHECK(d.events[0].title == "A\tb"); }

  printf("%d checks, %d failed\n", total, failed);
  return failed ? 1 : 0;
}
