#pragma once

#include <Arduino.h>
#include <PubSubClient.h>
#include <functional>
#include <map>

#if defined(ESP32)
#include <WiFi.h>
#elif defined(ESP8266)
#include <ESP8266WiFi.h>
#endif

using MqttCommandCallback = std::function<void(const String& deviceId, const String& command, const String& value)>;

class MqttBridge {
public:
    void init(const char* broker, uint16_t port, const char* user, const char* pass);
    void loop();
    void publishState(const String& deviceId, const String& state);
    void publishAvailability(const String& deviceId, bool online);
    void publishDiscovery(const String& deviceId, const String& name, const String& type);

    void onCommand(MqttCommandCallback cb);

    bool isConnected();

    PubSubClient& client() { return _client; }

    void callback(char* topic, byte* payload, unsigned int length);

    WiFiClient _wifiClient;
    PubSubClient _client;
    MqttCommandCallback _cmdCb = nullptr;
    String _broker;
    uint16_t _port;
    String _user;
    String _pass;
    unsigned long _lastReconnect = 0;

    void connect();
    void subscribeToCommands();
};
