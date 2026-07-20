#include <Arduino.h>
#if defined(ESP32)
#include <WiFi.h>
#endif
#include <DNSServer.h>
#include <WiFiManager.h>
#include <ArduinoJson.h>

#include <config_manager.h>
#include <mesh_manager.h>
#include <web_server.h>
#include <console.h>

#include "mqtt_bridge.h"

ConfigManager config;
MeshManager mesh;
WebServer web;
Console console;
MqttBridge mqtt;

// --- Mesh → MQTT ---
void onMeshReceive(uint32_t from, String& msg) {
    StaticJsonDocument<128> doc;
    DeserializationError err = deserializeJson(doc, msg);
    if (err) return;

    const char* cmd = doc["cmd"];
    const char* src = doc["src"];

    if (!strcmp(cmd, "state")) {
        String stateTopic = "homemesh/" + String(src) + "/state";
        mqtt.publishState(src, doc["val"].as<String>());
    } else if (!strcmp(cmd, "pong")) {
        String stateTopic = "homemesh/" + String(src) + "/state";
        mqtt.publishState(src, doc["val"].as<String>());
    }
}

void onNewConnection(uint32_t nodeId) {
    console.printf("New mesh node: %u\n", nodeId);
    mqtt.publishDiscovery(String(nodeId), "Node_" + String(nodeId), "switch");
}

void onDroppedConnection(uint32_t nodeId) {
    console.printf("Mesh node dropped: %u\n", nodeId);
    mqtt.publishAvailability(String(nodeId), false);
}

// --- MQTT → Mesh ---
void onMqttCommand(const String& deviceId, const String& command, const String& value) {
    uint32_t nodeId = deviceId.toInt();
    if (nodeId == 0) return;

    StaticJsonDocument<64> doc;
    doc["cmd"] = command;
    doc["val"] = value;
    doc["src"] = "gateway";
    String out;
    serializeJson(doc, out);
    mesh.send(nodeId, out);
}

// --- Web API ---
void handleStateGet(AsyncWebServerRequest* request) {
    StaticJsonDocument<192> doc;
    doc["device"] = config.getDeviceName();
    doc["id"] = mesh.getNodeId();
    doc["mqtt"] = mqtt.isConnected() ? "connected" : "disconnected";
    doc["mesh_size"] = mesh.getNodeList().size();

    JsonArray nodes = doc.createNestedArray("nodes");
    for (auto id : mesh.getNodeList()) {
        JsonObject n = nodes.createNestedObject();
        n["id"] = id;
    }

    String out;
    serializeJson(doc, out);
    request->send(200, "application/json", out);
}

void handleNodesGet(AsyncWebServerRequest* request) {
    StaticJsonDocument<256> doc;
    auto nodes = mesh.getNodeList();
    doc["count"] = nodes.size();
    JsonArray arr = doc.createNestedArray("nodes");
    for (auto id : nodes) {
        arr.add(id);
    }
    String out;
    serializeJson(doc, out);
    request->send(200, "application/json", out);
}

void handleInfoGet(AsyncWebServerRequest* request) {
    StaticJsonDocument<192> doc;
    doc["device"] = config.getDeviceName();
    doc["id"] = mesh.getNodeId();
    doc["mac"] = WiFi.macAddress();
    doc["ip"] = WiFi.localIP().toString();
    doc["rssi"] = WiFi.RSSI();
    doc["uptime"] = millis() / 1000;
    doc["version"] = "0.0.1";
    doc["mqtt"] = mqtt.isConnected() ? "connected" : "disconnected";
    String out;
    serializeJson(doc, out);
    request->send(200, "application/json", out);
}

void handleRestartPost(AsyncWebServerRequest* request) {
    request->send(200, "application/json", "{\"ok\":true}");
    ESP.restart();
}

// --- Console commands ---
void consoleRestart(const String&, const String&) {
    console.println("Restarting...");
    ESP.restart();
}

void consoleState(const String&, const String&) {
    console.printf("Device: %s\n", config.getDeviceName());
    console.printf("IP: %s\n", WiFi.localIP().toString().c_str());
    console.printf("Mesh ID: %u\n", mesh.getNodeId());
    console.printf("MQTT: %s\n", mqtt.isConnected() ? "connected" : "disconnected");
    console.printf("Mesh nodes: %zu\n", mesh.getNodeList().size());
    console.printf("Uptime: %lus\n", millis() / 1000);
}

void consoleConfig(const String&, const String& args) {
    args.trim();
    if (args.length() > 0) {
        int eq = args.indexOf('=');
        if (eq > 0) {
            String key = args.substring(0, eq);
            String val = args.substring(eq + 1);
            key.trim();
            val.trim();
            config.set(key.c_str(), val.c_str());
            config.save();
            console.printf("Set %s = %s\n", key.c_str(), val.c_str());
            return;
        }
    }
    config.print();
}

void consoleNodes(const String&, const String&) {
    auto nodes = mesh.getNodeList();
    console.printf("Mesh nodes (%zu):\n", nodes.size());
    for (auto id : nodes) {
        console.printf("  %u\n", id);
    }
}

// --- Setup ---
void setup() {
    Serial.begin(115200);

    config.begin();

    WiFiManager wm;
    wm.setConfigPortalBlocking(false);
    wm.autoConnect(config.getDeviceName());

    mesh.init("HomeMesh", "homemesh123");
    mesh.onReceive(onMeshReceive);
    mesh.onNewConnection(onNewConnection);
    mesh.onDroppedConnection(onDroppedConnection);

    web.init(config.getApiKey());
    web.onGet("/api/info", handleInfoGet);
    web.onGet("/api/state", handleStateGet);
    web.onGet("/api/nodes", handleNodesGet);
    web.onPost("/api/restart", handleRestartPost);

    mqtt.init(
        config.get<const char*>("mqtt_broker", "192.168.1.100"),
        config.get<int>("mqtt_port", 1883),
        config.get<const char*>("mqtt_user", ""),
        config.get<const char*>("mqtt_pass", "")
    );
    mqtt.onCommand(onMqttCommand);

    console.init();
    console.onCommand("restart", consoleRestart);
    console.onCommand("r", consoleRestart);
    console.onCommand("state", consoleState);
    console.onCommand("s", consoleState);
    console.onCommand("config", consoleConfig);
    console.onCommand("nodes", consoleNodes);
}

// --- Loop ---
void loop() {
    mesh.update();
    mqtt.loop();
    console.update();
}
