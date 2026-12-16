#include "game.h"
#include "feeds.h"
#include "text.h"
#include "phrases.h"
#include <algorithm>
#include <cmath>

VoiceLookup voiceLookup = nullptr;   // set by the program when it can read installed characters

namespace tv {

static const Text &words(const State &s) { return TEXTS[s.language == "es" ? 1 : 0]; }

// What the character says. The space dog is built in and is the fallback: for a character that is not installed,
// or whose package is broken, and for a language it does not have it is the English of that character, or else the dog.
static const Voice &voiceOf(const State &s) {
  if (s.character != "dog" && voiceLookup) {
    if (const Voice *v = voiceLookup(s.character.c_str(), s.figureLanguage.c_str())) return *v;
    if (const Voice *v = voiceLookup(s.character.c_str(), "en")) return *v;
  }
  return DOG_VOICES[s.figureLanguage == "es" ? 1 : s.figureLanguage == "sv" ? 2 : 0];
}

// The same pick for the same ten minutes, so the screen does not change every time it is checked.
static uint32_t slotPick(double now, uint32_t salt) {
  uint32_t x = (uint32_t)(long long)(now / NEWS_EVERY) * 2654435761u + salt * 40503u;
  x ^= x >> 15;
  x *= 2246822519u;
  return x ^ (x >> 13);
}

static const Sample *currentWeather(const Cache &c, double now) {
  if (c.weather.empty() || now - c.weatherAt >= WEATHER_MAX_AGE) return nullptr;
  const Sample *best = &c.weather[0];
  for (const Sample &w : c.weather)
    if (std::fabs(w.at - now) < std::fabs(best->at - now)) best = &w;
  return best;
}

uint32_t Game::roll() {
  random ^= random << 13;
  random ^= random >> 17;
  random ^= random << 5;
  return random;
}

// An answer to food or a cuddle. Sometimes about the weather, the space station or the moon.
// Never the same line twice in a row.
std::string Game::reply(Key key, double now) {
  const Voice &v = voiceOf(s);
  const char *const *lines = key == FEED ? v.fed : v.petted;
  int count = 6;
  std::string time;
  std::vector<std::string> sky = skyEvents(s, localFormat(now, "%Y-%m-%d"), localFormat(now, "%H:%M"));
  if (!sky.empty() && roll() % 3 == 0) {
    std::string line = std::string(TEXTS[s.language == "es"].today) + ": " + sky[roll() % sky.size()];
    if (line != s.say) return line;
  }
  uint32_t topic = roll() % 6;  // 0-1 weather, 2 station, 3 moon, otherwise the meal or the cuddle
  if (const Sample *w = topic < 2 ? currentWeather(c, now) : nullptr) {
    int code = w->code;
    bool snow = (code >= 15 && code <= 17) || (code >= 25 && code <= 27);
    bool rain = (code >= 8 && code <= 14) || (code >= 18 && code <= 24);
    const char *const *about = snow ? v.snow : rain ? v.rain : w->temp <= 2 ? v.cold : w->temp >= 20 ? v.warm : nullptr;
    if (about) { lines = about; count = 2; }
  }
  if (topic == 2)
    for (const Pass &p : c.passes)
      if (p.start > now && localFormat(p.start, "%Y-%m-%d") == localFormat(now, "%Y-%m-%d")) {
        time = localFormat(p.start, "%H:%M");
        lines = v.station;
        count = 2;
        break;
      }
  if (topic == 3) {
    int lit;
    lines = v.moon + moon(now, lit);
    count = 1;
  }
  int i = roll() % count;
  auto text = [&](int n) {
    std::string line = lines[n];
    size_t at = line.find("{time}");
    if (at != std::string::npos) line.replace(at, 6, time);
    return line;
  };
  if (s.say == text(i)) {
    if (count > 1) i = (i + 1) % count;
    else { lines = key == FEED ? v.fed : v.petted; i = roll() % 6; }
  }
  return text(i);
}

Stage stageOf(double age) { return age >= ADULT_AT ? ADULT : age >= TEEN_AT ? TEEN : age >= BABY_AT ? BABY : EGG; }

bool asleep(double now, const std::string &from, const std::string &to) {
  std::string clock = localFormat(now, "%H:%M");
  if (from <= to) return from <= clock && clock < to;
  return clock >= from || clock < to;
}

static bool isBirthday(const State &s, double now) {
  int day;
  if (!parseDay(s.birthday, day)) return false;
  std::string today = localFormat(now, "%m-%d"), born = s.birthday.substr(5);
  if (today == born) return true;
  // born 29 February: celebrate 1 March in ordinary years
  int y, m, d, t;
  if (born != "02-29" || today != "03-01" || !parseDay(localFormat(now, "%Y-%m-%d"), t)) return false;
  civilFromDays(t - 1, y, m, d);
  return d == 28;
}

void Game::start(double now) {
  if (s.lastTick == 0) { s.lastTick = now; s.trainSince = now; }
}

void Game::timeBecameKnown(double now) {
  if (!s.timeGuessed) return;
  s.timeGuessed = false;                       // do not age by the jump from the guessed time
  s.lastTick = now;
  s.trainSince = now;
  s.sayUntil = s.newsUntil = s.peekUntil = 0;
  if (s.vacation) s.vacationUntil = now + VACATION_DAYS * DAY_S;
}

void Game::tick(double now) {
  double passed = std::max(0.0, now - s.lastTick);
  s.lastTick = now;
  if (s.welcome) return;                       // life starts when the greeting is closed
  if (s.vacation) {                            // everything stands still on vacation
    if (s.vacationUntil && now >= s.vacationUntil) {
      passed = std::min(passed, now - s.vacationUntil);
      s.vacation = false;
      s.vacationUntil = 0;
    } else {
      return;
    }
  }
  if (stageOf(s.age) != EGG) {                 // an egg needs nothing
    s.stock = std::max(0.0, s.stock - passed);
    s.sincePet += passed;
  } else if (s.age + passed > BABY_AT) {       // hatched while we were not looking
    double over = s.age + passed - BABY_AT;
    s.stock = std::max(0.0, s.stock - over);
    s.sincePet += over;
  }
  s.age += passed;
  if (s.farewell > 0) {
    s.farewell -= passed;
    if (s.farewell <= 0) newborn(now);         // the new egg
  } else if (s.age >= OLD_AT) {
    s.farewell = FAREWELL;                     // always a full week, also after a long time switched off
  }
}

void Game::newborn(double now) {
  s.age = 0; s.stock = MEAL; s.sincePet = 0; s.say.clear(); s.sayUntil = 0;
  s.trainSince = now; s.counted.clear(); s.trained.clear();
  s.farewell = 0;
}

void Game::prepare(double now) {
  newborn(now);
  s.welcome = true; s.vacation = false; s.vacationUntil = 0;
  s.newsUntil = s.peekUntil = 0; s.lastTick = now;
}

void Game::reset(double now) {
  bool guessed = s.timeGuessed;
  s = State();
  c = Cache();
  s.lastTick = s.trainSince = now;
  s.timeGuessed = guessed;
  menu = info = -1;
}

void Game::setVacation(bool on, int days, double now) {
  tick(now);
  if (!on) { s.vacation = false; s.vacationUntil = 0; return; }
  if (days || !s.vacation) { s.vacation = true; s.vacationUntil = now + (days ? days : VACATION_DAYS) * DAY_S; }
}

// Another character: the old one is gone at once and a new egg of the new one comes. (The settings page asks first.)
void Game::setCharacter(const std::string &name, double now) {
  if (name.empty() || name.size() > 24) return;
  for (char c : name) if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_')) return;
  tick(now);
  if (name == s.character) return;
  s.character = name;
  newborn(now);
}

// A package was installed. It replaces the one that was there. A package of another character starts a new egg and
// a new choice of language; the same one again is only an update, so nothing about the character changes.
void Game::installed(const std::string &name, double now) {
  if (name == s.character) return;
  s.figureLanguage = "en";
  setCharacter(name, now);
}

void Game::addTraining(const std::vector<Activity> &found, double now) {
  tick(now);
  std::string since = localFormat(s.trainSince, "%Y-%m-%dT%H:%M:%S");
  std::string latest;
  for (const Activity &a : found) {
    std::string day = a.start.substr(0, 10);
    latest = std::max(latest, day);
    bool seen = false;
    for (const std::string &x : s.counted) seen = seen || x.compare(0, a.id.size() + 1, a.id + "@") == 0;
    if (seen || a.start < since) continue;
    s.counted.push_back(a.id + "@" + day);
    if (stageOf(s.age) != EGG)
      s.stock = std::min(WEEK_S, s.stock + a.seconds / 60 / MINUTES_PER_MEAL * MEAL);
  }
  std::string oldest = localFormat(now - 30 * DAY_S, "%Y-%m-%d");
  s.counted.erase(std::remove_if(s.counted.begin(), s.counted.end(), [&](const std::string &x) {
    return x.substr(x.rfind('@') + 1) < oldest;
  }), s.counted.end());
  s.trained = latest.empty() ? "none" : latest;
}

Screen Game::screen(double now) {
  tick(now);
  if (menu >= 0 && now >= menuUntil) menu = -1;
  if (info >= 0 && now >= infoUntil) info = -1;
  const Text &t = words(s);
  Screen out;
  out.stage = stageOf(s.age);
  bool alive = out.stage != EGG;
  out.hungry = alive && !s.vacation && s.stock <= 0;
  out.lonely = alive && !s.vacation && s.sincePet >= LONELY_AFTER;
  bool night = alive && asleep(now, s.sleepFrom, s.sleepTo);

  if (s.welcome) {
    out.view = V_WELCOME;
    out.say = s.startupMessage.empty() ? fill(t.hello, s.name) : s.startupMessage;
    return out;
  }
  if (menu >= 0) {
    out.view = V_MENU;
    out.lines = {s.vacation ? t.vacStop : t.vacStart, t.settings, t.ownWifi, t.back, t.off};
    out.index = menu;
    return out;
  }
  if (info >= 0) {
    out.view = V_INFO;
    out.lines = messages(s, c, now);
    out.index = info;
    return out;
  }
  if (isBirthday(s, now) && now >= s.peekUntil && !asleep(now, s.sleepFrom, s.sleepTo)) out.view = V_BIRTHDAY;

  bool passing = false;
  for (const Pass &p : c.passes) passing = passing || (p.start - 120 <= now && now < p.end);
  std::string say;
  const Voice &voice = voiceOf(s);
  if (night) {
    out.mood = SLEEP;
  } else if (!s.say.empty() && now < s.sayUntil) {
    out.mood = HAPPY;
    say = s.say;
  } else if (passing && alive && now >= s.newsUntil) {
    say = t.issNow;
  } else if (out.hungry && now >= s.newsUntil) {
    out.mood = HUNGRY;
    say = voice.hungry[slotPick(now, 1) % 4];
  } else if (out.lonely && now >= s.newsUntil) {
    out.mood = HUNGRY;
    say = voice.lonely[slotPick(now, 2) % 4];
  } else if (alive && s.farewell > 0 && now >= s.newsUntil) {
    say = farewellLine(s);
  } else if (alive && (now < s.newsUntil || std::fmod(now, NEWS_EVERY) < NEWS_FOR)) {
    std::vector<std::string> items = messages(s, c, now);
    // Every other time on average: something from the character instead of a reminder.
    if (items.empty() || slotPick(now, 3) % 2) say = voice.chatter[slotPick(now, 4) % 8];
    else say = items[slotPick(now, 5) % items.size()];
  }
  out.say = say.empty() ? say : fill(say, s.name);
  return out;
}

Action Game::press(Key key, double now) {
  tick(now);
  if (s.welcome) { s.welcome = false; s.trainSince = now; return NONE; }
  if (menu >= 0 && now >= menuUntil) menu = -1;
  if (menu >= 0) {                             // FEED down, CUDDLE up, MENU choose, INFO close
    menuUntil = now + MENU_TIMEOUT;
    if (key == FEED) menu = (menu + 1) % menuSize();
    else if (key == CUDDLE) menu = (menu + menuSize() - 1) % menuSize();
    else if (key == INFO) menu = -1;
    else {
      int chosen = menu;
      menu = -1;
      if (chosen == 0) setVacation(!s.vacation, 0, now);
      else if (chosen == 1) return OPEN_SETTINGS;
      else if (chosen == 2) return OPEN_HOTSPOT;
      else if (chosen == 4) return TURN_OFF;
    }
    return NONE;
  }
  if (key == MENU) { info = -1; menu = 0; menuUntil = now + MENU_TIMEOUT; return NONE; }
  if (key == INFO) {                           // press again for the next page, after the last: close
    size_t pages = (messages(s, c, now).size() + 2) / 3;
    info = info + 1 >= (int)pages ? -1 : info + 1;
    infoUntil = now + MENU_TIMEOUT;
    return NONE;
  }
  info = -1;
  if (isBirthday(s, now) && now >= s.peekUntil) { s.peekUntil = now + BIRTHDAY_PEEK; return NONE; }
  if (stageOf(s.age) == EGG) return NONE;      // an egg cannot eat or cuddle
  if (key == FEED) s.stock = std::max(s.stock, MEAL);
  else s.sincePet = 0;
  s.say = reply(key, now);
  s.sayUntil = now + TALK_SECONDS;
  return NONE;
}

}  // namespace tv
