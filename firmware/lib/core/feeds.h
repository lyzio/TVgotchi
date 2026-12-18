// Moon, space station visibility, calendar files and the messages. No Arduino code here.
#pragma once
#include "game.h"

namespace tv {

std::string localFormat(double t, const char *format);
int daysFromCivil(int y, int m, int d);                  // days since 1970-01-01
void civilFromDays(int z, int &y, int &m, int &d);
std::string dayString(int days);
bool parseDay(const std::string &text, int &days);       // "YYYY-MM-DD"
double utcTime(int y, int mo, int d, int h, int mi, int s);
double localTime(int y, int mo, int d, int h, int mi, int s);

// OpenStrength (training minutes API). One finished workout is one training activity. The program gives no id, so the id is the
// start time in seconds. totalMin is strength plus warm-up, whole minutes.
Activity workoutActivity(double startedAt, int totalMinutes);
std::string minutesUrl(const std::string &address, double now);   // the last two weeks (and tomorrow, as for Intervals.icu)

int moon(double t, int &lit);                            // 0 new, 1 full, 2 waxing, 3 waning
bool stationVisible(double t, double satLat, double satLon, double satAltKm, double elevation,
                    double lat, double lon);

// Reads a calendar one piece at a time, so large files do not have to fit in memory.
class IcsReader {
 public:
  explicit IcsReader(double now);
  void feed(const char *data, size_t length);
  std::vector<Event> finish();                           // the coming week, sorted
 private:
  struct Found { std::string uid; Event e; int day; bool isOverride; };
  int first, last;
  bool inEvent = false;
  std::string raw, logical, uid, summary, rule;
  bool hasStart = false, allDay = false, cancelled = false;
  int startDay = 0, hour = 0, minute = 0, overrideDay = -1;
  std::vector<int> excluded;
  std::vector<Found> found;
  std::vector<std::pair<std::string, int>> moved;        // uid, original day of a moved repeat
  void physical(const std::string &line);
  void line(const std::string &line);
  void endEvent();
  void add(int day);
};

std::string fill(const std::string &text, const std::string &name);
// Sky events (events.h) on the given day, as text in the chosen language. Timed ones drop out once passed.
std::vector<std::string> skyEvents(const State &s, const std::string &day, const std::string &clock);
// What it says during its last week.
std::string farewellLine(const State &s);
std::vector<std::string> messages(const State &s, const Cache &c, double now);

}  // namespace tv
