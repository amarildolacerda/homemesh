#pragma once

#include <Arduino.h>
#include <functional>

class AsyncWebServer;
class AsyncWebServerRequest;

using WebHandler = std::function<void(AsyncWebServerRequest* request)>;

class WebServer {
public:
    WebServer();

    void init(uint16_t port = 80);
    void init(const char* apiKey, uint16_t port = 80);

    void onGet(const char* uri, WebHandler handler);
    void onPost(const char* uri, WebHandler handler);
    void onDelete(const char* uri, WebHandler handler);

    void onStateGet(WebHandler handler);
    void onStatePost(WebHandler handler);
    void onConfigGet(WebHandler handler);
    void onConfigPost(WebHandler handler);

    bool authenticate(AsyncWebServerRequest* request);

    void setApiKey(const String& key);
    const String& getApiKey() const { return _apiKey; }

    AsyncWebServer& server() { return *_server; }

private:
    AsyncWebServer* _server;
    String _apiKey;
    bool _authEnabled = false;

    void sendJson(AsyncWebServerRequest* request, const String& json, int code = 200);
};
