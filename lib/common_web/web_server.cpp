#include "web_server.h"
#include <ESPAsyncWebServer.h>

WebServer::WebServer() : _server(nullptr) {}

void WebServer::init(uint16_t port) {
    init("admin", port);
}

void WebServer::init(const char* apiKey, uint16_t port) {
    _apiKey = apiKey;
    _authEnabled = true;

    _server = new AsyncWebServer(port);

    _server->onNotFound([](AsyncWebServerRequest* request) {
        request->send(404, "text/plain", "Not Found");
    });

    _server->begin();
}

void WebServer::onGet(const char* uri, WebHandler handler) {
    _server->on(uri, HTTP_GET, handler);
}

void WebServer::onPost(const char* uri, WebHandler handler) {
    _server->on(uri, HTTP_POST, [this, handler](AsyncWebServerRequest* request) {
        if (_authEnabled && !authenticate(request)) {
            request->send(401, "application/json", "{\"error\":\"unauthorized\"}");
            return;
        }
        handler(request);
    });
}

void WebServer::onDelete(const char* uri, WebHandler handler) {
    _server->on(uri, HTTP_DELETE, [this, handler](AsyncWebServerRequest* request) {
        if (_authEnabled && !authenticate(request)) {
            request->send(401, "application/json", "{\"error\":\"unauthorized\"}");
            return;
        }
        handler(request);
    });
}

void WebServer::sendJson(AsyncWebServerRequest* request, const String& json, int code) {
    AsyncWebServerResponse* response = request->beginResponse(code, "application/json", json);
    response->addHeader("Access-Control-Allow-Origin", "*");
    request->send(response);
}

void WebServer::onStateGet(WebHandler handler) {
    onGet("/api/state", handler);
}

void WebServer::onStatePost(WebHandler handler) {
    onPost("/api/state", handler);
}

void WebServer::onConfigGet(WebHandler handler) {
    onGet("/api/config", handler);
}

void WebServer::onConfigPost(WebHandler handler) {
    onPost("/api/config", handler);
}

bool WebServer::authenticate(AsyncWebServerRequest* request) {
    if (!_authEnabled) return true;
    if (request->hasHeader("X-API-Key")) {
        return request->header("X-API-Key") == _apiKey;
    }
    if (request->hasParam("api_key")) {
        return request->getParam("api_key")->value() == _apiKey;
    }
    return false;
}

void WebServer::setApiKey(const String& key) {
    _apiKey = key;
    _authEnabled = true;
}


