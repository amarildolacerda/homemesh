#pragma once

#include <Arduino.h>
#include <functional>

using RelayCallback = std::function<void(bool state)>;

class Relay {
public:
    void init(int pin);
    void set(bool on);
    void toggle();
    bool get() const;
    int getPin() const;

    void onStateChange(RelayCallback cb);

private:
    int _pin = -1;
    bool _state = false;
    RelayCallback _cb = nullptr;
};
