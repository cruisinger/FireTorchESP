// Differences between ESP8266 and ESP32 in one place.
#pragma once
#include <Arduino.h>

#if defined(ESP8266)
  #include <ESP8266WiFi.h>
  #include <ESP8266WebServer.h>
  #include <ESP8266mDNS.h>
  typedef ESP8266WebServer HttpServer;
  inline uint32_t chipId() { return ESP.getChipId(); }
  inline uint32_t hardwareRandom() { return RANDOM_REG32; }
  inline void setHostName(const char *name) { WiFi.hostname(name); }
#elif defined(ESP32)
  #include <WiFi.h>
  #include <WebServer.h>
  #include <ESPmDNS.h>
  typedef WebServer HttpServer;
  inline uint32_t chipId() { return (uint32_t)(ESP.getEfuseMac() >> 24); }
  inline uint32_t hardwareRandom() { return esp_random(); }
  inline void setHostName(const char *name) { WiFi.setHostname(name); }
#else
  #error "Only ESP8266 and ESP32 are supported"
#endif
