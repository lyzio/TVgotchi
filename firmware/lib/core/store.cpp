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

#define TEXT_FIELDS(X) X(name) X(character) X(language) X(birthday) X(startupMessage) X(timezone) X(say) \
  X(sleepFrom) X(sleepTo) X(place) X(icsUrl) X(intervalsKey) X(trained)
#define NUMBER_FIELDS(X) X(age) X(stock) X(sincePet) X(lastTick) X(sayUntil) X(vacationUntil) X(peekUntil) \
  X(newsUntil) X(trainSince)
#define FLAG_FIELDS(X) X(vacation) X(welcome) X(armed) X(timeGuessed)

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

}  // namespace tv
