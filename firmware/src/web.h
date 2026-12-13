#pragma once
#include "game.h"

// The settings page. Call webStart, then webHandle in a loop, then webStop.
void webStart(tv::Game &game);
void webHandle();
void webStop();
bool webChanged();                      // something was saved since the last call
bool webWifiChanged();                  // a new network was entered
