#pragma once

#include <Arduino.h>
#include <functional>
#include <vector>

#if defined(ESP32)
#include <WiFi.h>
#elif defined(ESP8266)
#include <ESP8266WiFi.h>
#endif

using ConsoleCommandHandler = std::function<void(const String& cmd, const String& args)>;

class Console {
public:
    void init(uint16_t port = 23);
    void update();
    void println(const String& line);
    void printf(const char* fmt, ...);

    void onCommand(const char* cmd, ConsoleCommandHandler handler);
    void addDefaultCommands();

    bool isConnected();

private:
    void handleInput(const String& line);
    void showHelp();

    struct CommandEntry {
        String cmd;
        String description;
        ConsoleCommandHandler handler;
    };

    std::vector<CommandEntry> _commands;
    String _buffer;
    bool _telnetReady = false;
    WiFiServer* _telnet = nullptr;
    WiFiClient _client;
    unsigned long _lastAttempt = 0;
};
