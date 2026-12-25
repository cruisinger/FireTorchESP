# FireTorchESP
LED effects including an impressive fire torch for an ESP8266 and WS2812B LEDs.

The strip is wound around a tube: the first LED is at the bottom, each winding is one row.
The number of windings and of LEDs per winding is set in the web interface.

## Hardware
| | ESP8266 pin |
|---|---|
| LED data (a level shifter is recommended) | GPIO0 (D3) |
| Button "next effect", to GND | GPIO14 (D5) |
| Button "erase WiFi", to GND, hold for 3 seconds | GPIO5 (D1) |

All pins in the code are GPIO numbers. The original sketch had `LED_PIN 3`, which older FastLED versions read as D3.
The pins and the values for the first start are in [`config.h`](FireTorchESP/config.h).

**Mind the power supply:** the current limit is in mA at 5 V and starts at 1000 mA. Set it to what
your supply can deliver. Up to version 1 the number was used as milliwatts by mistake,
so the same value now allows about five times the current and the torch gets brighter.

## Building the torch
<img src="hardware/IMG_4261.jpeg" alt="The burning torch" width="300"> <img src="hardware/IMG_4262.jpeg" alt="Tube with LED strip, covers and battery" width="300">

![Assembly](hardware/V4-8-Montage.png)

For a 3D view you can rotate, download [`V4-8-Fackel.html`](hardware/V4-8-Fackel.html) and open it in a browser (in German).

### Printed parts
| File | Part |
|---|---|
| [`V4-8-Zylinder.stl`](hardware/V4-8-Zylinder.stl) | Tube for the LED strip, 84 mm wide and 232 mm high |
| [`V4-1-Deckel.stl`](hardware/V4-1-Deckel.stl) | Top cover, held by three screws from the side |
| [`V4-Standboden.stl`](hardware/V4-Standboden.stl) | Flat screw-in bottom, for a torch that stands on a table |
| [`Stielboden-P230.stl`](hardware/Stielboden-P230.stl) | Screw-in bottom with a thread for a broomstick, for carrying the torch around |
| [`Probe-P230.stl`](hardware/Probe-P230.stl) | Small test piece for the broomstick thread, print it first to check the fit |
| [`V4-6-Traeger-SW485.stl`](hardware/V4-6-Traeger-SW485.stl) | Carrier for the step-down converter and the battery, slides into the tube |
| [`V4-ESP-Fach.stl`](hardware/V4-ESP-Fach.stl) | Holder for the ESP8266, sits above the battery |

You need only one of the two bottoms.

### Other parts
- ESP8266 board, for example a Wemos D1 mini
- WS2812B LED strip, a level shifter for the data line is recommended
- One of the power supplies below, with matching plugs
- Step-down converter [like this one](https://de.aliexpress.com/item/1005008871445827.html), not needed with a 5 V power supply
- Three screws for the top cover, screws for the converter, straps for the battery and the ESP8266

<img src="hardware/IMG_4263.jpeg" alt="Step-down converter on the carrier" width="300"> <img src="hardware/IMG_4264.jpeg" alt="ESP8266 and level shifter in the holder" width="225">

### Power supply
| Source | Step-down converter |
|---|---|
| Battery, I use a 3S LiPo with 1200 mAh that fits into the carrier | needed |
| Power supply with 12 V or more, within the input range of the converter | needed |
| 5 V power supply with enough current | not needed |

- **Current:** 5 A is usually plenty, and the converter can deliver it. 2 A already works quite well, unless you want to
  light up a stadium. Set the power limit in the web interface to match. It covers only the LEDs, so leave some reserve for the ESP8266.
- **Feed the strip at both ends:** connect 5 V and GND at the top and at the bottom of the strip, both from the same supply.
  The ESP8266 needs the same GND.
- **Set the converter to 5 V before you connect the strip and the ESP8266.** A higher voltage destroys them.

### Battery
- The battery cannot be charged inside the torch. Take it out and charge it with a suitable LiPo balance charger.
- The firmware does not monitor the battery. Use a LiPo alarm or a cut-off to protect it from deep discharge.
- Put a fuse close to the battery and never use a damaged or swollen one.

## Installation
**Arduino IDE:** open `FireTorchESP/FireTorchESP.ino`, install the board package *esp8266* (3.1.2) and the libraries
*FastLED* (3.10.10), *PubSubClient* (2.8) and *WiFiManager* by tzapu (2.0.17), choose your board and upload.

**PlatformIO:** `pio run -t upload`

On the first start the torch opens the access point `LED-config` (password `password`). Connect to it and choose your WiFi.
The torch burns meanwhile. After two minutes without input it opens its own access point `LED-Fackel` instead.
In your network the web interface is at `http://led-fackel.local`.

## Fire settings
| Web interface | Address and MQTT | Effect |
|---|---|---|
| Step (ms) | `speed` | time per step, smaller is faster |
| Fire hue | `fc1` | 1 reaches from red to yellow-green, 10 stays red |
| Fire saturation | `fc2` | lower is whiter |
| Fire brightness | `fc3` | limit for the brightest parts |
| Fire contrast | `fc4` | higher makes the flames brighter and taller |
| LEDs per winding, Windings | - | size of the torch, 600 LEDs at most |

Every effect keeps its own settings, also after a restart.

## Control from other programs
- `GET /set?effect=17&brightness=63&powerlimit=1000&speed=50` sets any values in one request, `GET /json` returns the state.
  The addresses of version 1 such as `/firetorch?speed=50` and `/ledoff` still work, `/c.php` does not.
- MQTT: `cmnd/ledtorch/prg` selects an effect (0 = off, 17 = fire), `bright`, `powcap`, `red`, `green`, `blue`, `speed`,
  `fc1` to `fc4` and the other parameters work the same way. The running effect is published to `tele/ledtorch/prg`.
  Server and login are entered in the web interface.

There is no login. Use the torch only in a network you trust and do not make it reachable from the internet.

## Changing the code
| File | Content |
|---|---|
| `effects_fire.cpp` | the fire torch |
| `effects_strip.cpp`, `effects_matrix.cpp` | effects along the strip and 2D effects |
| `effects.cpp` | list of effects with their default values |
| `leds.cpp` | LED buffer, size, scaling of the 2D effects |
| `settings.cpp`, `mqtt.cpp`, `web.cpp`, `page.h` | saved settings, MQTT, web server, web page |
| `platform.h` | differences between ESP8266 and ESP32 (ESP32 is prepared, but not tested) |

`test/run.sh` runs all effects on the computer in several sizes.

## Origin
This project combines [All LEDStrip effects in one](https://www.tweaking4all.com/forums/topic/all-effects-esp8266-with-web-interface/#post-12058),
the Arduino driven ["Fackelmob"](http://mrks.de/project/Elektrischer_Fackelmob/22) by mrks, adapted for the ESP8266, and
[FunkyClouds Compendium](https://github.com/StefanPetrick/FunkyClouds) by Stefan Petrick (MIT license).
