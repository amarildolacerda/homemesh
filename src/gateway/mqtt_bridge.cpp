#include "mqtt_bridge.h"

#if defined(ESP32)
#include <WiFi.h>
#elif defined(ESP8266)
#include <ESP8266WiFi.h>
#endif

static MqttBridge* instance = nullptr;

static void mqttCallback(char* topic, byte* payload, unsigned int length) {
    if (instance) {
        instance->callback(topic, payload, length);
    }
}

void MqttBridge::init(const char* broker, uint16_t port, const char* user, const char* pass) {
    _broker = broker;
    _port = port;
    _user = user;
    _pass = pass;

    _client.setClient(_wifiClient);
    _client.setServer(broker, port);
    _client.setCallback(mqttCallback);

    instance = this;
}

void MqttBridge::loop() {
    if (!_client.connected()) {
        unsigned long now = millis();
        if (now - _lastReconnect > 5000) {
            _lastReconnect = now;
            connect();
        }
        return;
    }
    _client.loop();
}

void MqttBridge::connect() {
    String clientId = "homemesh_gw_" + String(random(0xffff), HEX);

    bool ok = false;
    if (_user.length() > 0) {
        ok = _client.connect(clientId.c_str(), _user.c_str(), _pass.c_str());
    } else {
        ok = _client.connect(clientId.c_str());
    }

    if (ok) {
        subscribeToCommands();
        publishAvailability("gateway", true);
    }
}

void MqttBridge::publishState(const String& deviceId, const String& state) {
    String topic = "homemesh/" + deviceId + "/state";
    _client.publish(topic.c_str(), state.c_str(), true);
}

void MqttBridge::publishAvailability(const String& deviceId, bool online) {
    String topic = "homemesh/" + deviceId + "/availability";
    _client.publish(topic.c_str(), online ? "online" : "offline", true);
}

void MqttBridge::publishDiscovery(const String& deviceId, const String& name, const String& type) {
    String topic = "homeassistant/" + type + "/" + deviceId + "/config";

    StaticJsonDocument<256> doc;
    doc["name"] = name;
    doc["unique_id"] = deviceId;
    doc["state_topic"] = "homemesh/" + deviceId + "/state";
    doc["command_topic"] = "homemesh/" + deviceId + "/command";
    doc["availability_topic"] = "homemesh/" + deviceId + "/availability";
    doc["payload_on"] = "on";
    doc["payload_off"] = "off";
    doc["state_on"] = "on";
    doc["state_off"] = "off";
    doc["optimistic"] = false;
    doc["qos"] = 1;
    doc["retain"] = true;

    String payload;
    serializeJson(doc, payload);
    _client.publish(topic.c_str(), payload.c_str(), true);

    publishAvailability(deviceId, true);
}

void MqttBridge::onCommand(MqttCommandCallback cb) {
    _cmdCb = cb;
}

bool MqttBridge::isConnected() const {
    return _client.connected();
}

void MqttBridge::setWill(const String& topic, const String& message) {
    _client.setWill(topic.c_str(), message.c_str(), true);
}

void MqttBridge::callback(char* topic, byte* payload, unsigned int length) {
    String t = String(topic);
    String msg;
    for (unsigned int i = 0; i < length; i++) {
        msg += (char)payload[i];
    }

    if (!_cmdCb) return;

    if (t.startsWith("homemesh/") && t.endsWith("/command")) {
        int start = 9; // length of "homemesh/"
        int end = t.length() - 8; // length of "/command"
        String deviceId = t.substring(start, end);
        _cmdCb(deviceId, "state", msg);
    }
}

void MqttBridge::subscribeToCommands() {
    _client.subscribe("homemesh/+/command");
}
