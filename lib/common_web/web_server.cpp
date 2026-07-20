#include "web_server.h"

AppWebServer::AppWebServer() : _server(nullptr) {}

void AppWebServer::init(uint16_t port) {
    init("admin", port);
}

void AppWebServer::init(const char* apiKey, uint16_t port) {
    _apiKey = apiKey;
    _authEnabled = true;

    _server = new PlatformWebServer(port);

    _server->onNotFound([this]() {
        _server->send(404, "text/plain", "Not Found");
    });

    _server->begin();
}

void AppWebServer::handle() {
    if (_server) _server->handleClient();
}

void AppWebServer::onGet(const char* uri, WebHandler handler) {
    _server->on(uri, HTTP_GET, [this, handler]() {
        if (_authEnabled && !authenticate(*_server)) {
            _server->send(401, "application/json", "{\"error\":\"unauthorized\"}");
            return;
        }
        handler(*_server);
    });
}

void AppWebServer::onPost(const char* uri, WebHandler handler) {
    _server->on(uri, HTTP_POST, [this, handler]() {
        if (_authEnabled && !authenticate(*_server)) {
            _server->send(401, "application/json", "{\"error\":\"unauthorized\"}");
            return;
        }
        handler(*_server);
    });
}

void AppWebServer::onDelete(const char* uri, WebHandler handler) {
    _server->on(uri, HTTP_DELETE, [this, handler]() {
        if (_authEnabled && !authenticate(*_server)) {
            _server->send(401, "application/json", "{\"error\":\"unauthorized\"}");
            return;
        }
        handler(*_server);
    });
}

void AppWebServer::onStateGet(WebHandler handler) {
    onGet("/api/state", handler);
}

void AppWebServer::onStatePost(WebHandler handler) {
    onPost("/api/state", handler);
}

void AppWebServer::onConfigGet(WebHandler handler) {
    onGet("/api/config", handler);
}

void AppWebServer::onConfigPost(WebHandler handler) {
    onPost("/api/config", handler);
}

bool AppWebServer::authenticate(PlatformWebServer& srv) {
    if (!_authEnabled) return true;

    for (int i = 0; i < srv.headers(); i++) {
        if (srv.headerName(i) == "X-API-Key") {
            return srv.header(i) == _apiKey;
        }
    }
    if (srv.hasArg("api_key")) {
        return srv.arg("api_key") == _apiKey;
    }
    return false;
}

void AppWebServer::setApiKey(const String& key) {
    _apiKey = key;
    _authEnabled = true;
}

void AppWebServer::sendJson(PlatformWebServer& srv, const String& json, int code) {
    srv.send(code, "application/json", json);
}
