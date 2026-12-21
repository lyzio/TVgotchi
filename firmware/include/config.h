// Wiring and screen choice. GPIO numbers on the ESP32-WROOM-32 DevKit LiPo.
#pragma once

#define PIN_DIN   23
#define PIN_CLK   18
#define PIN_CS     5
#define PIN_DC    17
#define PIN_RST   16
#define PIN_BUSY   4
#define PIN_PWR   19

// The four keys on the screen board. If they come out in the wrong order, swap the numbers here.
#define PIN_FEED    32   // KEY1 (header pin 29)
#define PIN_CUDDLE  33   // KEY2 (header pin 31)
#define PIN_MENU    25   // KEY3 (header pin 33)
#define PIN_INFO    26   // KEY4 (header pin 35)

// The version of the screen board is chosen on the device: hold key 1 while it starts.

#define TV_VERSION "0.5.1"        // the same as in the file VERSION
#define REPO "lyzio/TVgotchi"     // where updates are fetched from

#define REFRESH_EVERY_S   1800   // fetch weather, calendar and training
#define SETTINGS_OPEN_S    600   // how long the settings page stays open
#define WAKE_EVERY_S        30   // how often it wakes to see if the picture changed
