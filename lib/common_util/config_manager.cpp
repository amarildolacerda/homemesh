#include "config_manager.h"

#if defined(ESP32)
#include <SPIFFS.h>
#define FS SPIFFS
#elif defined(ESP8266)
#include <LittleFS.h>
#define FS LittleFS
#endif

bool ConfigManager::begin(const char* filename) {
    _filename = filename;
    FS.begin();
    return load();
}

bool ConfigManager::load() {
    if (!FS.exists(_filename)) {
        reset();
        return save();
    }

    File file = FS.open(_filename, "r");
    if (!file) {
        reset();
        return false;
    }

    DeserializationError err = deserializeJson(_doc, file);
    file.close();

    if (err) {
        reset();
        return false;
    }

    _dirty = false;
    return true;
}

bool ConfigManager::save() {
    File file = FS.open(_filename, "w");
    if (!file) return false;

    serializeJson(_doc, file);
    file.close();
    _dirty = false;
    return true;
}

const char* ConfigManager::getDeviceName() {
    return get<const char*>("device_name", "homemesh_device");
}

const char* ConfigManager::getApiKey() {
    return get<const char*>("api_key", "admin");
}

int ConfigManager::getRelayPin() {
    return get<int>("relay_pin", 4);
}

void ConfigManager::setDeviceName(const char* name) {
    set("device_name", name);
}

void ConfigManager::setApiKey(const char* key) {
    set("api_key", key);
}

void ConfigManager::setRelayPin(int pin) {
    set("relay_pin", pin);
}

void ConfigManager::print() {
    serializeJsonPretty(_doc, Serial);
    Serial.println();
}

void ConfigManager::reset() {
    _doc.clear();
    _doc["device_name"] = "homemesh_device";
    _doc["api_key"] = "admin";
    _doc["relay_pin"] = 4;
    _dirty = true;
}
