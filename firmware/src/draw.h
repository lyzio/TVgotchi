#pragma once
#include <Arduino.h>
#include "game.h"

void drawBegin(bool switchVersion);             // true: change between screen V1 and V2
// Redraws only when the picture is different from the last one.
void drawGame(const tv::Screen &screen, const tv::State &state);
void drawWifiSetup(const String &language, const String &password, const String &address);
void drawSettings(const String &language, const String &address);
void drawOff(const String &language);
void drawMove(const tv::Screen &screen, const tv::State &state, bool (*interrupted)());
void drawParcel(const tv::State &state);
void drawUpdating(const String &language);
void drawForget();                      // draw again next time even if nothing changed
