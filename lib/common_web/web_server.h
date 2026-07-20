#pragma once

#include <Arduino.h>
#include <functional>

#if defined(ESP32)
#include <WebServer.h>
using PlatformWebServer = WebServer;
#elif defined(ESP8266)
#include <ESP8266WebServer.h>
using PlatformWebServer = ESP8266WebServer;
#endif

using WebHandler = std::function<void(PlatformWebServer& server)>;

class AppWebServer {
public:
    AppWebServer();

    void init(uint16_t port = 80);
    void init(const char* apiKey, uint16_t port = 80);
    void handle();

    void onGet(const char* uri, WebHandler handler);
    void onPost(const char* uri, WebHandler handler);
    void onDelete(const char* uri, WebHandler handler);

    void onStateGet(WebHandler handler);
    void onStatePost(WebHandler handler);
    void onConfigGet(WebHandler handler);
    void onConfigPost(WebHandler handler);

    bool authenticate(PlatformWebServer& server);

    void setApiKey(const String& key);
    const String& getApiKey() const { return _apiKey; }

    PlatformWebServer& server() { return *_server; }

    void sendJson(PlatformWebServer& server, const String& json, int code = 200);

private:
    PlatformWebServer* _server;
    String _apiKey;
    bool _authEnabled = false;
};
