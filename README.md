# TVgotchi

A tiny desk TV with a tamagotchi-like space friend on an e-ink screen. Feed it, cuddle it, and it tells you
about the weather, your calendar, your training and when the space station passes. ESP32, battery, no soldering.

> **Draft.** The program compiles but has not run on real hardware. Nothing is printed or wired yet.

![enclosure](images/enclosure_esp32.png)

## Parts (Electrokit)
| Part | Art. no. | Qty | SEK |
|---|---|---|---|
| Waveshare 2.7" e-Paper HAT, b/w | 41022501 | 1 | 299 |
| ESP32-WROOM-32 DevKit LiPo (Olimex) | 41017634 | 1 | 179 |
| LiPo battery 1500 mAh, 50 × 35 × 8 mm | 41016064 | 1 | 149 |
| Jumper wires male–female, 15 cm, 10 pcs | 41035552 | 2 | 44 |
| Micro-USB panel cable | 41015227 | 1 | 79 |
| Screw M2.5 × 4 (screen board) | 41010771 | 3 | 2.25 |
| Screw M2.5 × 8 countersunk (back) | 41013913 | 2 | 1.10 |
| **Total** | | | **about 753** |

Also: a micro-USB cable to your charger. Prices and stock may have changed.

## Battery: check polarity first
The board maker recommends its own batteries. Compare the **+ and −** printed by the connector on the board
with the red and black wire **before** plugging in. Reversed polarity can destroy the board.

## Print
| File | Notes |
|---|---|
| `stl/tvgotchi_esp32_shell.stl` | front face down |
| `stl/tvgotchi_esp32_lid.stl` | back face down |
| `stl/tvgotchi_esp32_cap.stl` | print 4, these are the buttons |
| `stl/tvgotchi_esp32_comb.stl` | cable comb, lies flat |
| `stl/tvgotchi_esp32_bar.stl` | battery bar |

Source: `enclosure/tvgotchi_esp32.scad`.

## Wiring
13 wires, male end into the screen board's socket, female end on the ESP32 pins. Power unplugged.

![wiring](images/wiring_esp32.png)

## Assembly
1. Drop the four key caps into the holes from the inside, flat side showing inwards.
2. Plug the 13 wires into the screen board.
3. Lay the screen board against the front and fix it with 3 × M2.5 × 4. The fourth corner has no free hole.
   Push the cable comb up over the wires, close behind the plugs, until it clicks into the ceiling.
4. On the back lid: screw on the USB panel connector, slide the ESP32 board into its holders (USB end towards
   the side with the longer free space), lay the battery in the tray, then push the bar into the two notches.
   Put a zip tie through the loop next to the board and around the wires, not too tight.
5. Connect wires, USB plug and battery (after the polarity check).
6. Put the lid on, top hook first, and fix it with 2 × M2.5 × 8 from underneath.

## Measure when the parts arrive
- How far the wire plugs stick out of the screen socket (assumed 14 mm). The cable comb sits right behind them.
- ESP32 board size (assumed 48 × 28 × 1.6 mm) and what sits near its short ends, where the holders grip.
- The USB panel connector: opening (assumed 12 × 8 mm) and body depth. Its two holes are 18 mm apart.
- Screen board hole positions and key height (taken from the maker's 3D model).

## Program
Build, keys, settings and limitations: [firmware/README.md](firmware/README.md).

## Raspberry Pi version
The earlier version for a Raspberry Pi 4 is on the [pi-archive](https://github.com/lyzio/TVgotchi/tree/pi-archive) branch.

## License
[GNU General Public License v3.0](LICENSE)
