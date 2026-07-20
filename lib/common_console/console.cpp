#include "console.h"

#if defined(ESP32)
#include <WiFi.h>
#elif defined(ESP8266)
#include <ESP8266WiFi.h>
#endif

void Console::init(uint16_t port) {
    _telnet = new WiFiServer(port);
    _telnet->begin();
    _telnet->setNoDelay(true);

    addDefaultCommands();
}

void Console::update() {
    if (!_telnet) return;

    if (!_client || !_client.connected()) {
        _client = _telnet->available();
        _telnetReady = _client && _client.connected();
        if (_telnetReady) {
            _client.println();
            _client.println("HomeMesh Console");
            _client.println("Type 'h' for help");
            _client.print("> ");
        }
        return;
    }

    while (_client.available()) {
        char c = _client.read();
        if (c == '\n') {
            _client.println();
            String line = _buffer;
            _buffer = "";
            line.trim();
            if (line.length() > 0) {
                handleInput(line);
            }
            _client.print("> ");
        } else if (c == '\r') {
            // ignore
        } else if (c == '\b' || c == 127) {
            if (_buffer.length() > 0) {
                _buffer.remove(_buffer.length() - 1);
                _client.print("\b \b");
            }
        } else {
            _buffer += c;
            _client.print(c);
        }
    }
}

void Console::println(const String& line) {
    if (_client && _client.connected()) {
        _client.println(line);
    }
}

void Console::printf(const char* fmt, ...) {
    if (!_client || !_client.connected()) return;
    char buf[256];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    _client.print(buf);
}

void Console::onCommand(const char* cmd, ConsoleCommandHandler handler) {
    CommandEntry entry;
    entry.cmd = cmd;
    entry.handler = handler;
    _commands.push_back(entry);
}

void Console::addDefaultCommands() {
    onCommand("h", [this](const String&, const String&) { showHelp(); });
    onCommand("help", [this](const String&, const String&) { showHelp(); });
}

void Console::showHelp() {
    _client.println("Commands:");
    for (auto& entry : _commands) {
        char line[64];
        snprintf(line, sizeof(line), "  %-12s %s", entry.cmd.c_str(), entry.description.c_str());
        _client.println(line);
    }
}

void Console::handleInput(const String& line) {
    int space = line.indexOf(' ');
    String cmd = (space > 0) ? line.substring(0, space) : line;
    String args = (space > 0) ? line.substring(space + 1) : "";

    for (auto& entry : _commands) {
        if (entry.cmd == cmd) {
            entry.handler(cmd, args);
            return;
        }
    }

    _client.println("Unknown command. Type 'h' for help.");
}

bool Console::isConnected() {
    return _telnetReady && _client && _client.connected();
}
