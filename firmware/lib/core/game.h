// Game rules, first written in Python for the Pi version. No Arduino code here, so it can be tested on a computer.
#pragma once
#include <stdint.h>
#include <string>
#include <vector>
#include "voice.h"

namespace tv {

const double MINUTE_S = 60, HOUR_S = 3600, DAY_S = 86400, WEEK_S = 7 * DAY_S;
const double MEAL = WEEK_S / 3;              // one meal keeps it full for 56 hours
const double MINUTES_PER_MEAL = 40;          // of training
const double LONELY_AFTER = 3 * DAY_S;
const double BABY_AT = 10 * MINUTE_S, TEEN_AT = 2 * WEEK_S, ADULT_AT = 6 * WEEK_S;
const int VACATION_DAYS = 28;
const double OLD_AT = 365 * DAY_S;          // then it says goodbye, and a new egg comes
const double FAREWELL = WEEK_S;             // a week of goodbye when it is old
const double TALK_SECONDS = 20, MENU_TIMEOUT = 60, BIRTHDAY_PEEK = 5 * MINUTE_S;
const double NEWS_EVERY = 600, NEWS_FOR = 60; // messages: 1 minute out of every 10
const double WEATHER_MAX_AGE = 6 * HOUR_S;
const double FIRST_GUESS_TIME = 1767225600;  // used until the real time is known

enum Stage { EGG, BABY, TEEN, ADULT };
enum Mood { NORMAL, HAPPY, HUNGRY, SLEEP };
enum Key { FEED, CUDDLE, MENU, INFO };
enum View { V_PET, V_WELCOME, V_MENU, V_BIRTHDAY, V_INFO };
enum Action { NONE, OPEN_SETTINGS, OPEN_HOTSPOT, TURN_OFF };

struct OwnDate { std::string day, text; bool yearly; };          // day = "YYYY-MM-DD"
struct Event   { std::string day, time, title; };                // time = "HH:MM" or ""
struct Sample  { double at; float temp; int code; };
struct Pass    { double start, end; };
struct Activity{ std::string id, start; double seconds; };       // start = "YYYY-MM-DDTHH:MM:SS"

// Saved in flash.
struct State {
  std::string name, character = "dog", language = "en", figureLanguage = "en", birthday, startupMessage, timezone = "Europe/Stockholm";
  std::string say, sleepFrom = "22:00", sleepTo = "08:00", place, icsUrl, intervalsKey;
  std::string trainSource = "intervals", openStrengthUrl, openStrengthKey;   // where training comes from: "intervals" or "openstrength"
  double age = 0, stock = MEAL, sincePet = 0, lastTick = 0, sayUntil = 0, vacationUntil = 0, peekUntil = 0;
  double newsUntil = 0, trainSince = 0;
  double farewell = 0;                        // seconds left of saying goodbye when old, 0 = not saying goodbye
  bool vacation = false, welcome = false, timeGuessed = false;
  std::string trained;                        // day of the latest training
  std::vector<std::string> counted;           // "id@YYYY-MM-DD" of training already eaten
  std::vector<OwnDate> dates;
};

// Downloaded again after a restart.
struct Cache {
  std::vector<Sample> weather; double weatherAt = 0;
  std::vector<Event> events;
  std::vector<Pass> passes;    double passesAt = 0;
  std::string placeName, weatherStatus, calendarStatus, trainingStatus;
  double lat = 0, lon = 0;
};

struct Screen {
  View view = V_PET;
  Stage stage = EGG;
  Mood mood = NORMAL;
  std::string say;
  std::vector<std::string> lines;             // menu rows or info messages
  int index = 0;                              // chosen menu row or info page
  bool hungry = false, lonely = false;
};

Stage stageOf(double age);
bool asleep(double now, const std::string &from, const std::string &to);

class Game {
 public:
  State s;
  Cache c;
  void start(double now);                     // call once after loading
  void tick(double now);
  void timeBecameKnown(double now);           // first contact with a real clock
  Screen screen(double now);
  Action press(Key key, double now);
  void seed(uint32_t value) { random = value ? value : 1; }
  void newborn(double now);
  void prepare(double now);                   // before it is sent to someone
  void reset(double now);
  void setVacation(bool on, int days, double now);
  void setCharacter(const std::string &name, double now);
  void installed(const std::string &name, double now);   // a new package replaced the old one
  void addTraining(const std::vector<Activity> &found, double now);
 private:
  int menu = -1, info = -1;
  uint32_t random = 1;
  uint32_t roll();
  std::string reply(Key key, double now);
  double menuUntil = 0, infoUntil = 0;
  int menuSize() const { return 5; }
};

}  // namespace tv
