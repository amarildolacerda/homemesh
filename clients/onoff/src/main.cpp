#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <DNSServer.h>
#include <WiFiManager.h>
#include <ArduinoJson.h>

#include <config_manager.h>
#include <mesh_manager.h>
#include <web_server.h>
#include <console.h>
#include <scheduler.h>

#include "relay.h"

ConfigManager config;
MeshManager mesh;
WebServer web;
Console console;
Scheduler scheduler;
Relay relay;

// --- Mesh callbacks ---
void onMeshReceive(uint32_t from, String& msg) {
    StaticJsonDocument<128> doc;
    DeserializationError err = deserializeJson(doc, msg);
    if (err) return;

    const char* cmd = doc["cmd"];
    if (!strcmp(cmd, "state")) {
        const char* val = doc["val"];
        relay.set(!strcmp(val, "on"));
    } else if (!strcmp(cmd, "ping")) {
        String src = doc["src"].as<String>();
        StaticJsonDocument<64> resp;
        resp["cmd"] = "pong";
        resp["val"] = relay.get() ? "on" : "off";
        resp["src"] = config.getDeviceName();
        String out;
        serializeJson(resp, out);
        mesh.send(from, out);
    }
}

void onNewConnection(uint32_t nodeId) {
    console.printf("New mesh node: %u\n", nodeId);
}

void onDroppedConnection(uint32_t nodeId) {
    console.printf("Mesh node dropped: %u\n", nodeId);
}

// --- Relay callback ---
void onRelayChange(bool state) {
    StaticJsonDocument<64> doc;
    doc["cmd"] = "state";
    doc["val"] = state ? "on" : "off";
    doc["src"] = config.getDeviceName();
    String out;
    serializeJson(doc, out);
    mesh.broadcast(out);
}

// --- Web API handlers ---
void handleStateGet(AsyncWebServerRequest* request) {
    StaticJsonDocument<128> doc;
    doc["on"] = relay.get();
    doc["pin"] = relay.getPin();
    JsonArray arr = doc.createNestedArray("scheduler");
    for (auto& t : scheduler.tasks()) {
        JsonObject obj = arr.createNestedObject();
        obj["id"] = t.id;
        obj["type"] = static_cast<int>(t.type);
        obj["state"] = t.state;
    }
    String out;
    serializeJson(doc, out);
    request->send(200, "application/json", out);
}

void handleStatePost(AsyncWebServerRequest* request) {
    if (!request->hasParam("on", true)) {
        request->send(400, "application/json", "{\"error\":\"missing 'on' param\"}");
        return;
    }
    String val = request->getParam("on", true)->value();
    relay.set(val == "true" || val == "1" || val == "on");
    request->send(200, "application/json", "{\"ok\":true}");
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
    doc["relay_pin"] = relay.getPin();
    doc["relay_state"] = relay.get();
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
    console.printf("Relay: %s\n", relay.get() ? "ON" : "OFF");
    console.printf("Uptime: %lus\n", millis() / 1000);
}

void consoleRelay(const String&, const String& args) {
    args.trim();
    if (args == "on") relay.set(true);
    else if (args == "off") relay.set(false);
    else if (args == "toggle") relay.toggle();
    else console.println("Usage: relay on|off|toggle");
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
    web.onPost("/api/state", handleStatePost);
    web.onPost("/api/restart", handleRestartPost);

    int relayPin = config.getRelayPin();
    relay.init(relayPin);
    relay.onStateChange(onRelayChange);

    scheduler.init();

    console.init();
    console.onCommand("restart", consoleRestart);
    console.onCommand("r", consoleRestart);
    console.onCommand("state", consoleState);
    console.onCommand("s", consoleState);
    console.onCommand("relay", consoleRelay);
    console.onCommand("config", consoleConfig);
}

// --- Loop ---
void loop() {
    mesh.update();
    scheduler.update();
    console.update();
    WiFiManager::process();
}
