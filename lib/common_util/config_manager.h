#pragma once

#include <ArduinoJson.h>
#include <functional>

class ConfigManager {
public:
    bool begin(const char* filename = "/config.json");
    bool load();
    bool save();

    template <typename T>
    T get(const char* key, T defaultValue = T()) {
        return _doc[key] | defaultValue;
    }

    template <typename T>
    void set(const char* key, T value) {
        _doc[key] = value;
        _dirty = true;
    }

    bool isDirty() const { return _dirty; }
    JsonDocument& doc() { return _doc; }

    const char* getDeviceName();
    const char* getApiKey();
    int getRelayPin();

    void setDeviceName(const char* name);
    void setApiKey(const char* key);
    void setRelayPin(int pin);

    void print();
    void reset();

private:
    JsonDocument _doc;
    const char* _filename;
    bool _dirty = false;
};
