#pragma once
#include <Arduino.h>
#include "game.h"

struct Zone { const char *name, *rule; };
extern const Zone ZONES[];
extern const int ZONE_COUNT;
void useZone(const std::string &name);

bool savedWifi(String &ssid, String &password);
void saveWifi(const String &ssid, const String &password);
void forgetWifi();
String hotspotPassword();
bool connectWifi();                     // to the saved network
void wifiOff();
bool clockKnown();
void syncClock();

// Everything that is downloaded. Works on its own copy, so the keys keep working meanwhile.
struct Fetch {
  tv::State s;
  tv::Cache c;
  std::vector<tv::Activity> training;
  bool clock = false;                          // the real time is known
  volatile bool done = false;
};
void fetchAll(Fetch &f, double now);           // needs Wi-Fi; slow

// The cached downloads, kept over a restart.
void saveCache(const tv::Cache &c);
void loadCache(tv::Cache &c);

// The newest version on GitHub that is newer than this one. "" if there is none, "?" if GitHub did not answer.
String newestVersion(String &url, String &sha256);
bool installUpdate(const String &url, const String &sha256);

// Character packages (see lib/core/package.h) in the newest release that has any.
struct FigureOffer { String id, url, sha256, previewUrl; int size; };
bool availableFigures(std::vector<FigureOffer> &out);          // false if GitHub did not answer
// Downloads one and installs it. "" if it worked, otherwise why not, in English. id: the character that came.
std::string installFigure(const String &url, const String &sha256, std::string &id);
