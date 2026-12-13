#pragma once
#include "game.h"

// The settings page. Call webStart, then webHandle in a loop, then webStop.
void webStart(tv::Game &game, void (*fetchNow)());
void webHandle();
void webStop();
void forgetAdmin();                     // the code for the settings page

// Things the page asks the program to do, once the answer has reached the phone.
enum WebRequest { WEB_NOTHING, WEB_WIFI, WEB_PARCEL, WEB_RESET, WEB_INSTALL, WEB_RESTART };
WebRequest webRequest();
bool webChanged();                      // something was saved since the last call
bool webInstall();                      // download and install what was found on GitHub
