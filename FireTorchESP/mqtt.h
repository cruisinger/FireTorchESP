#pragma once
void mqttBegin();                 // also call after the MQTT settings were changed
void mqttLoop();
bool mqttConnected();
