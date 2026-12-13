# TVgotchi

> **Archive.** This is the Raspberry Pi 4 version. The current version (ESP32) is on `main`. Drawings for this one are in `hardware/`.

Software for a tiny e-ink companion on a Raspberry Pi 4: a space friend who DJs, gets hungry and grows up.
The enclosure, parts list and build guide are on the [hardware branch](https://github.com/lyzio/TVgotchi/tree/hardware).

> **Status:** not tested on real hardware yet.

## Install

Get the files from [Releases](https://github.com/lyzio/TVgotchi/releases).

### Ready SD card image
1. Write `tvgotchi_*.img.xz` to the SD card with Raspberry Pi Imager ("Use custom").
2. Put the card in the Pi and power it. The first start takes a while.
3. Connect to the Wi-Fi network **TVgotchi** (the password is on the screen) and open http://10.42.0.1.

The image has no user login or SSH, and its Wi-Fi country is Sweden.
Screen options are in `tvgotchi.txt` on the boot partition.

### Package, on Raspberry Pi OS Lite (64-bit)
    sudo apt update
    sudo apt install ./tvgotchi_*_all.deb
    sudo reboot

Screen options are in `/etc/default/tvgotchi`.

## Update
Settings page (or the button menu) → Update. It needs internet, installs the newest release from GitHub
and keeps the companion and your settings. Only with the `.deb` package or the SD card image.

## Screen
The default is a 2.7" V2 screen **without** partial refresh. Add `--partial` for movement,
or `--screen v1` for the older screen.

## Buttons
Right (BCM 5) feeds, left (BCM 6) cuddles. Double press opens the menu, or skips the Wi-Fi screen.
In the menu: right goes down, left goes up, double press selects.

## Rules
- Baby after 10 minutes, teen after 2 weeks, adult after 6 weeks. It never dies.
- 3 meals a week, a cuddle every 3 days.
- 40 minutes of training (Intervals.icu, optional) = 1 meal, at most one week ahead.
- Vacation mode: everything stands still, 4 weeks unless you choose another length.
- "Make the next start the real one" and "Reset" also erase the saved Wi-Fi networks on the Pi.

## Run on a computer
    python3 -m venv .venv
    .venv/bin/pip install -r requirements.txt
    .venv/bin/python -m tvgotchi

Open http://localhost:8080. Add `--lan` to reach it from a phone. Tests: `.venv/bin/python -m unittest`

## Not there yet
The language model (LFM2.5-350M) and CalDAV.

## Data sources
SMHI (weather, Nordic area only), Open-Meteo/GeoNames (town lookup), Celestrak (space station),
Intervals.icu (training).

## License
[GNU General Public License v3.0](LICENSE)
