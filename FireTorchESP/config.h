// Everything you may want to adapt to your own torch.
#pragma once

#define FW_VERSION "2.0.0-dev2"

// ---- LED panel -------------------------------------------------------------
// The strip is wound around a tube: LED 0 is at the bottom, each winding is one row.
// Both numbers can be changed in the web interface, these are only the first values.
#define DEFAULT_LEDS_PER_WINDING 14
#define DEFAULT_WINDINGS         22
#define MIN_LEDS_PER_WINDING     3
#define MAX_LEDS_PER_WINDING     60
#define MIN_WINDINGS             3
#define MAX_WINDINGS             200
#define MAX_LEDS       600    // memory is reserved for this many
#define LED_CHIPSET    WS2812B
#define LED_COLOR_ORDER GRB
#define LED_VOLTAGE    5

// ---- Pins ------------------------------------------------------------------
#if defined(ESP8266)
  #define LED_PIN       0    // D3 on NodeMCU / D1 mini (GPIO number, not the D number)
  #define EFFECT_BUTTON 14   // D5, next effect
  #define WLAN_BUTTON   5    // D1, hold to erase the WiFi credentials
#else                        // ESP32: not tested on hardware yet
  #define LED_PIN       16
  #define EFFECT_BUTTON 14
  #define WLAN_BUTTON   27
#endif
#define WLAN_BUTTON_HOLD_MS 3000

// ---- Defaults on first start -----------------------------------------------
#define DEFAULT_EFFECT      17     // Firetorch
#define DEFAULT_BRIGHTNESS  63     // 0-255
#define DEFAULT_POWER_MA    1000   // current limit for the LEDs in mA, must fit your power supply
#define MIN_POWER_MA        100
#define MAX_POWER_MA        10000

// ---- Network ---------------------------------------------------------------
#define HOST_NAME      "LED-Fackel"
#define PORTAL_SSID    "LED-config"  // access point for entering the WiFi credentials
#define FALLBACK_SSID  "LED-Fackel"  // access point if no WiFi was configured in time
#define AP_PASSWORD    "password"    // for both access points, at least 8 characters
#define PORTAL_TIMEOUT_S 120
#define OTA_PASSWORD   ""            // empty = updates over WiFi without password

// ---- MQTT ------------------------------------------------------------------
// Server and login are entered in the web interface or in the WiFi portal.
#define MQTT_DEFAULT_PORT 1883
#define MQTT_TOPIC_STATE  "tele/ledtorch/prg"
#define MQTT_TOPIC_CMND   "cmnd/ledtorch/"
