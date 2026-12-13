# TVgotchi

> **New:** a smaller, battery powered version with an ESP32 is being drafted: see [ESP32.md](ESP32.md). The guide below is for the Raspberry Pi 4 version.

A tiny desk TV with a tamagotchi-like pet on an e-ink screen. One button pets it, one feeds it. It runs on its own Raspberry Pi 4.

![Render of the enclosure](images/enclosure.png)

> **Status: untested build.** The enclosure has been checked against 3D models of the Pi 4 and the screen, but it has not been printed or assembled yet. The software has not been tested on real hardware.

**Size:** 104 × 108 × 44 mm (width × height including legs × depth).

The plan is for a small language model on the Pi to comment on your calendar, training and the weather.

## Parts

Prices are from [Electrokit](https://www.electrokit.com) (Sweden), December 2026, excluding shipping. Any store works if the part matches the description.

| Part | What to look for | Qty | Electrokit no. | Price (SEK) |
|---|---|---|---|---|
| [Raspberry Pi 4 Model B](https://www.electrokit.com/en/raspberry-pi-4-model-b/1gb) | 1 GB or more | 1 | 41017108 | 449.00 |
| Waveshare 2.7" e-Paper HAT | Black/white, 264×176. V2 is needed for partial refresh | 1 | 41022501 | 299.00 |
| [Booster header](https://electrokit.com/en/product/booster-header-for-raspberry-pi) | 2×20, 2.54 mm, 8.5 mm body | 1 | 41017685 | 36.00 |
| [microSD card](https://www.electrokit.com/en/product.php/28907) | 32 GB | 1 | 41038500 | 129.00 |
| Tactile switch | 12×12×8.5 mm, through-hole | 2 | 41003910 | 7.80 |
| [USB cable](https://www.electrokit.com/en/usb-kabel-a-hane-c-hane-0.5m) | USB-A to USB-C, 0.5 m | 1 | 41016106 | 29.00 |
| [USB-C adapter](https://www.electrokit.com/en/usb-c-vertikal-adapter-usb-4.0-240w) (may not be needed) | Vertical 90° | 1 | 41024067 | 39.00 |
| [Heat sink set for Raspberry Pi](https://www.electrokit.com/en/kylflansar-1/) | For the processor | 1 | 41032768 | 23.00 |
| **Total** | | | | **1011.80** |

You also need:

- A USB charger, 5 V 3 A
- A 3D printer and filament
- A soldering iron, solder and thin hook-up wire
- An SD card reader

## 1. Print

| File | Part |
|---|---|
| [enclosure_shell.stl](stl/enclosure_shell.stl) | Front, sides and legs |
| [enclosure_back.stl](stl/enclosure_back.stl) | Back lid |
| [enclosure_button_bar.stl](stl/enclosure_button_bar.stl) | Bar that holds the buttons |

- Print all three **in the orientation they have in the file**.
- Supports should not be needed. Check the preview in your slicer.
- Print the back lid first. It is quick, and should measure 104 × 86 mm.

To change the design, edit [enclosure/tvgotchi.scad](enclosure/tvgotchi.scad) in [OpenSCAD](https://openscad.org).

## 2. Solder the buttons

**Unplug the power first.** If you are new to soldering, practise on something else.

![Wiring diagram](images/wiring.png)

| Button | One leg | Diagonally opposite leg |
|---|---|---|
| Pet (left, seen from the front) | Pin 31 (BCM 6) | GND, pin 34 |
| Feed (right) | Pin 29 (BCM 5) | GND, pin 34 |

1. Cut three wires for the Pi: one for each button and one for ground. Make them longer than you think you need.
2. Join one leg of each button with a short wire, and add the ground wire to it.
3. Solder a signal wire to the diagonally opposite leg of each button.
4. Solder the three wires to pins 29, 31 and 34 on the **underside** of the Pi. Heat for 2–3 seconds at a time.
5. Check that no solder bridges two pins.

The software enables the internal pull-ups, so a pressed button reads as low.

## 3. Assemble

1. Put the microSD card, with the [software](#software) on it, in the Pi. It is hard to reach after assembly.
2. Stick a heat sink on the processor, then press the booster header onto the Pi's pins.
3. Press the screen onto the booster header. Check that it sits firmly.
4. Turn the shell upside down and put the buttons in the holders under the top.
5. Slide the button bar in from the back, on the two ledges. The legs and wires go into the notches. No glue is needed; the back lid locks the bar.
6. Turn the shell back. Slide the Pi and screen in from the back, screen first, into the guides. Do not force it.
7. Plug the power cable in through the hole in the bottom.
8. Press the back lid into place. Its four pegs hold the Pi forward. If the lid does not close, change `pi_back` in the OpenSCAD file.

## Software

Download from [Releases](https://github.com/lyzio/TVgotchi/releases): a ready SD card image or a `.deb` package. Installation and rules are described on the [main branch](https://github.com/lyzio/TVgotchi/tree/main#readme). SPI, which the screen uses, is turned on automatically.

## If you build it

The fit of the booster header, buttons, button bar, cable and back lid is unverified. Please open an issue with anything that does not fit.

## License

[GNU General Public License v3.0](LICENSE).
