#include "store.h"
#include <cstdio>
#include <cstdlib>

namespace tv {

static std::string escape(const std::string &v) {
  std::string out;
  for (char c : v) {
    if (c == '\\') out += "\\\\";
    else if (c == '\n') out += "\\n";
    else if (c == '\t') out += "\\t";
    else if (c != '\r') out += c;
  }
  return out;
}

static std::string unescape(const std::string &v) {
  std::string out;
  for (size_t i = 0; i < v.size(); i++) {
    if (v[i] == '\\' && i + 1 < v.size()) { char c = v[++i]; out += c == 'n' ? '\n' : c == 't' ? '\t' : c; }
    else out += v[i];
  }
  return out;
}

#define TEXT_FIELDS(X) X(name) X(character) X(language) X(figureLanguage) X(birthday) X(startupMessage) X(timezone) X(say) \
  X(sleepFrom) X(sleepTo) X(place) X(icsUrl) X(intervalsKey) X(trainSource) X(openStrengthUrl) X(openStrengthKey) X(trained)
#define NUMBER_FIELDS(X) X(age) X(stock) X(sincePet) X(lastTick) X(sayUntil) X(vacationUntil) X(peekUntil) \
  X(newsUntil) X(trainSince) X(farewell)
#define FLAG_FIELDS(X) X(vacation) X(welcome) X(timeGuessed)

std::string pack(const State &s) {
  std::string out;
  char number[40];
#define T(f) out += std::string(#f "\t") + escape(s.f) + "\n";
#define N(f) snprintf(number, sizeof number, "%.3f", s.f); out += std::string(#f "\t") + number + "\n";
#define F(f) out += std::string(#f "\t") + (s.f ? "1" : "0") + "\n";
  TEXT_FIELDS(T) NUMBER_FIELDS(N) FLAG_FIELDS(F)
#undef T
#undef N
#undef F
  for (const std::string &c : s.counted) out += "counted\t" + escape(c) + "\n";
  for (const OwnDate &d : s.dates) out += "date\t" + d.day + "\t" + (d.yearly ? "1" : "0") + "\t" + escape(d.text) + "\n";
  return out;
}

void unpack(const std::string &text, State &s) {
  s.counted.clear();
  s.dates.clear();
  size_t from = 0;
  while (from < text.size()) {
    size_t end = text.find('\n', from);
    if (end == std::string::npos) end = text.size();
    std::string line = text.substr(from, end - from);
    from = end + 1;
    size_t tab = line.find('\t');
    if (tab == std::string::npos) continue;
    std::string key = line.substr(0, tab), value = line.substr(tab + 1);
#define T(f) if (key == #f) s.f = unescape(value);
#define N(f) if (key == #f) s.f = atof(value.c_str());
#define F(f) if (key == #f) s.f = value == "1";
    TEXT_FIELDS(T) NUMBER_FIELDS(N) FLAG_FIELDS(F)
#undef T
#undef N
#undef F
    if (key == "counted") s.counted.push_back(unescape(value));
    if (key == "date" && value.size() > 13) s.dates.push_back({value.substr(0, 10), unescape(value.substr(13)), value[11] == '1'});
  }
}

static std::vector<std::string> split(const std::string &line) {
  std::vector<std::string> out;
  size_t from = 0;
  for (;;) {
    size_t tab = line.find('\t', from);
    out.push_back(line.substr(from, tab == std::string::npos ? std::string::npos : tab - from));
    if (tab == std::string::npos) return out;
    from = tab + 1;
  }
}

std::string packCache(const Cache &c) {
  char buf[96];
  snprintf(buf, sizeof buf, "at\t%.0f\t%.0f\t%.6f\t%.6f\n", c.weatherAt, c.passesAt, c.lat, c.lon);
  std::string out = buf;
  out += "status\t" + c.weatherStatus + "\t" + c.calendarStatus + "\t" + c.trainingStatus + "\n";
  out += "place\t" + escape(c.placeName) + "\n";
  for (const Sample &w : c.weather) { snprintf(buf, sizeof buf, "w\t%.0f\t%.1f\t%d\n", w.at, w.temp, w.code); out += buf; }
  for (const Pass &p : c.passes) { snprintf(buf, sizeof buf, "p\t%.0f\t%.0f\n", p.start, p.end); out += buf; }
  for (const Event &e : c.events) out += "e\t" + e.day + "\t" + e.time + "\t" + escape(e.title) + "\n";
  return out;
}

void unpackCache(const std::string &text, Cache &c) {
  c = Cache();
  size_t from = 0;
  while (from < text.size()) {
    size_t end = text.find('\n', from);
    if (end == std::string::npos) end = text.size();
    std::vector<std::string> f = split(text.substr(from, end - from));
    from = end + 1;
    if (f[0] == "at" && f.size() == 5) {
      c.weatherAt = atof(f[1].c_str()); c.passesAt = atof(f[2].c_str()); c.lat = atof(f[3].c_str()); c.lon = atof(f[4].c_str());
    } else if (f[0] == "status" && f.size() == 4) {
      c.weatherStatus = f[1]; c.calendarStatus = f[2]; c.trainingStatus = f[3];
    } else if (f[0] == "place" && f.size() == 2) {
      c.placeName = unescape(f[1]);
    } else if (f[0] == "w" && f.size() == 4) {
      c.weather.push_back({atof(f[1].c_str()), (float)atof(f[2].c_str()), atoi(f[3].c_str())});
    } else if (f[0] == "p" && f.size() == 3) {
      c.passes.push_back({atof(f[1].c_str()), atof(f[2].c_str())});
    } else if (f[0] == "e" && f.size() == 4) {
      c.events.push_back({f[1], f[2], unescape(f[3])});
    }
  }
}

}  // namespace tv
