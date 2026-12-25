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

I'm using a Step-down converter like this:
https://de.aliexpress.com/item/1005008871445827.html

All pins in the code are GPIO numbers. The original sketch had `LED_PIN 3`, which older FastLED versions read as D3.
The pins and the values for the first start are in [`config.h`](FireTorchESP/config.h).

**Mind the power supply:** the current limit is in mA at 5 V and starts at 1000 mA. Set it to what
your supply can deliver. Up to version 1 the number was used as milliwatts by mistake,
so the same value now allows about five times the current and the torch gets brighter.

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
