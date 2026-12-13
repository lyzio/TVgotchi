# TVgotchi program (ESP32)

> **Status:** compiles for the ESP32, not tested on hardware. The game rules, calendar reading and saving
> are tested on a computer.

## Parts
ESP32-WROOM-32 DevKit LiPo (Olimex), Waveshare 2.7" e-Paper HAT, 3.7 V LiPo battery, 13 jumper wires.
Wiring and enclosure are in the [main README](../README.md). GPIO numbers are in `include/config.h`.

## Build and upload
Install [PlatformIO](https://platformio.org/), connect the board with micro-USB, then:

    cd firmware
    pio run -t upload
    pio device monitor

## First start
Press a key on the greeting, then join the Wi-Fi **TVgotchi** (password on the screen) and open the
address shown there.

## Keys
| Key | Normally | In the menu |
|---|---|---|
| 1 | feed | down |
| 2 | cuddle | up |
| 3 | menu | choose |
| 4 | weather and info, press again for more | close |

The order of the keys on the screen board is not checked. Swap the numbers in `config.h` if needed.

## What they say
Each character has its own lines in English and Spanish, picked at random: `lib/core/phrases.h`.
Replies to food or a cuddle are sometimes about something else:
the weather (cold, warm, rain or snow), a space station pass later the same day, the moon phase, or a sky event that day.

## Sky events
Meteor showers, eclipses seen from Stockholm, solstices and equinoxes, supermoons, and Mars, Jupiter and Saturn
at their brightest. The pet mentions them the day before and on the day. They are calculated for December 2026
to 2030 by `tools/make_events.py` and built into the program; eclipse times are Swedish time.

## Limitations
- It sleeps between key presses. Weather, calendar and training are fetched every 30 minutes.
- The settings page is open only when chosen in the menu (and at first start), for 10 minutes.
  There is no admin code.
- The figure does not move, and there is no automatic update from GitHub.
- A key pressed while the screen is redrawing can be missed.
- Calendar times with another time zone are read as local time.
- A short list of time zones.
- Weather from SMHI, so the Nordic area only.

## To check on the real hardware
- Screen version (`SCREEN_V2`) and whether the picture is upside down (`setRotation` in `src/draw.cpp`).
- How long the battery lasts.
- The space station times (compare with a tracking site).

## Tests on a computer
    g++ -std=c++11 -Wall -Ilib/core lib/core/*.cpp test/test_core.cpp -o /tmp/t && /tmp/t

## Regenerating
`python3 tools/make_sprites.py` (pictures), `python3 tools/make_certs.py` (root certificates).

## Data sources
SMHI (weather), Open-Meteo/GeoNames (town lookup), Celestrak (space station), Intervals.icu (training).
