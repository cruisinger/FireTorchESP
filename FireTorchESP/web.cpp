// Web interface.
//   GET  /              the page (page.h)
//   GET  /json          current state
//   GET  /json/effects  all effects with the parameters they use
//   GET  /set?...       effect=17&brightness=63&powerlimit=1000&speed=50&red=... in one request
//                       reset=1 restores the default parameters of the effect
//   GET  /firetorch?... the addresses of version 1 still work: effect name plus parameters
//   POST /size          perwinding, windings
//   POST /mqtt          server, port, user, password
//   POST /erasewlan     forget the WiFi credentials and restart
#include "web.h"
#include "config.h"
#include "mqtt.h"
#include "page.h"
#include "platform.h"
#include "settings.h"

static HttpServer server(80);

// JSON string content. Control characters are dropped.
static String jsonEscape(const char *text) {
  String out;
  for (; *text; text++) {
    if (*text == '"' || *text == '\\') out += '\\';
    if ((uint8_t)*text >= 0x20) out += *text;
  }
  return out;
}

static void sendState() {
  char json[704];
  snprintf(json, sizeof(json),
    "{\"version\":\"" FW_VERSION "\",\"uptime\":%lu,\"heap\":%u,\"rssi\":%d,"
    "\"effect\":%u,\"brightness\":%u,\"powerlimit\":%u,\"perwinding\":%u,\"windings\":%u,"
    "\"red\":%u,\"green\":%u,\"blue\":%u,\"speed\":%u,\"eyewidth\":%u,\"eyespace\":%u,"
    "\"fade\":%u,\"fadespeed\":%u,\"flashes\":%u,\"delay\":%u,\"pause\":%u,"
    "\"fc1\":%u,\"fc2\":%u,\"fc3\":%u,\"fc4\":%u,",
    (unsigned long)(millis() / 1000), (unsigned)ESP.getFreeHeap(), (int)WiFi.RSSI(),
    effectCurrent(), settings.brightness, settings.powerLimitMa, settings.ledsPerWinding, settings.windings,
    fx.red, fx.green, fx.blue, fx.speed, fx.eyeWidth, fx.eyeSpace,
    fx.fade, fx.fadeSpeed, fx.flashes, fx.delay, fx.pause,
    fx.fc1, fx.fc2, fx.fc3, fx.fc4);
  String message(json);
#if defined(ESP8266)
  message += "\"vcc\":" + String(ESP.getVcc()) + ",";
#endif
  message += "\"mqtt\":{\"connected\":" + String(mqttConnected() ? "true" : "false") +
             ",\"port\":" + String(settings.mqttPort) +
             ",\"server\":\"" + jsonEscape(settings.mqttServer) +
             "\",\"user\":\"" + jsonEscape(settings.mqttUser) + "\"}}";
  server.send(200, "application/json", message);
}

static void sendEffects() {
  String message;
  message.reserve(EFFECT_COUNT * 40);
  message = '[';
  for (uint8_t i = 0; i < EFFECT_COUNT; i++) {
    if (i) message += ',';
    message += "{\"name\":\"" + String(effects[i].name) + "\",\"uses\":" + String(effects[i].uses) + "}";
  }
  message += ']';
  server.send(200, "application/json", message);
}

// Applies all parameters of the request except the effect number.
static void applyArguments() {
  for (int i = 0; i < server.args(); i++) {
    const String name = server.argName(i);
    if (name == "effect" || name == "reset" || name == "plain") continue;
    const String text = server.arg(i);
    const long value = text == "true" ? 1 : text.toInt();
    if (name == "brightness") setBrightness(value);
    else if (name == "powerlimit") setPowerLimit(value);
    else effectSetParam(name.c_str(), value);
  }
  settingsChanged();
}

static void handleSet() {
  if (server.hasArg("effect")) {
    const long number = server.arg("effect").toInt();
    if (number < 0 || number >= EFFECT_COUNT) {
      server.send(400, "text/plain", "Unknown effect");
      return;
    }
    effectSelect(number);
  }
  if (server.hasArg("reset")) effectResetParams();
  applyArguments();
  sendState();
}

static void handleSize() {
  if (!setTorchSize(server.arg("perwinding").toInt(), server.arg("windings").toInt())) {
    server.send(400, "text/plain", "Size not possible");
    return;
  }
  settingsSaveNow();
  sendState();
}

static void handleMqtt() {
  copyText(settings.mqttServer, sizeof(settings.mqttServer), server.arg("server").c_str());
  copyText(settings.mqttUser, sizeof(settings.mqttUser), server.arg("user").c_str());
  // the page never receives the password, so an empty field means "unchanged"
  if (server.arg("password").length()) {
    copyText(settings.mqttPassword, sizeof(settings.mqttPassword), server.arg("password").c_str());
  }
  const long port = server.arg("port").toInt();
  settings.mqttPort = port > 0 && port <= 65535 ? port : MQTT_DEFAULT_PORT;
  settingsSaveNow();
  mqttBegin();
  sendState();
}

static void handleEraseWlan() {
  extern void eraseWlanAndRestart();        // FireTorchESP.ino
  server.send(200, "text/plain", "WiFi credentials erased, restarting");
  delay(200);
  eraseWlanAndRestart();
}

// Addresses of version 1: /firetorch?speed=50, /ledoff, /brightness?brightness=63
static void handleOther() {
  String path = server.uri().substring(1);
  if (path == "brightness" || path == "powerlimit") {
    applyArguments();
    sendState();
    return;
  }
  if (path.equalsIgnoreCase("ledoff")) path = effects[0].name;
  for (uint8_t i = 0; i < EFFECT_COUNT; i++) {
    if (path.equalsIgnoreCase(effects[i].name)) {
      effectSelect(i);
      applyArguments();
      sendState();
      return;
    }
  }
  server.send(404, "text/plain", "Not found");
}

void webBegin() {
  server.on("/", HTTP_GET, []() { server.send_P(200, "text/html", PAGE); });
  server.on("/json", HTTP_GET, sendState);
  server.on("/json/effects", HTTP_GET, sendEffects);
  server.on("/set", HTTP_GET, handleSet);
  server.on("/size", HTTP_POST, handleSize);
  server.on("/mqtt", HTTP_POST, handleMqtt);
  server.on("/erasewlan", HTTP_POST, handleEraseWlan);
  server.onNotFound(handleOther);
  server.begin();
}

void webLoop() { server.handleClient(); }
