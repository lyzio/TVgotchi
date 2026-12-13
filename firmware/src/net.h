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
void refreshAll(tv::Game &game, double now);   // needs Wi-Fi; slow
