#include "relay.h"

void Relay::init(int pin) {
    _pin = pin;
    pinMode(_pin, OUTPUT);
    digitalWrite(_pin, LOW);
    _state = false;
}

void Relay::set(bool on) {
    if (on == _state) return;
    _state = on;
    digitalWrite(_pin, _state ? HIGH : LOW);
    if (_cb) _cb(_state);
}

void Relay::toggle() {
    set(!_state);
}

bool Relay::get() const {
    return _state;
}

int Relay::getPin() const {
    return _pin;
}

void Relay::onStateChange(RelayCallback cb) {
    _cb = cb;
}
