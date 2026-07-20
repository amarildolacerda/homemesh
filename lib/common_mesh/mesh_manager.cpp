#include "mesh_manager.h"
#include <painlessMesh.h>

static painlessMesh mesh;

void MeshManager::init(const char* prefix, const char* password, uint16_t port) {
    mesh.init(prefix, password, port);

    mesh.onReceive([this](uint32_t from, String& msg) {
        this->internalReceive(from, msg);
    });

    mesh.onNewConnection([this](uint32_t nodeId) {
        if (_connectCb) _connectCb(nodeId);
    });

    mesh.onDroppedConnection([this](uint32_t nodeId) {
        if (_dropCb) _dropCb(nodeId);
    });
}

void MeshManager::update() {
    mesh.update();

    if (millis() - _lastCleanup > CLEANUP_INTERVAL) {
        _lastCleanup = millis();
        if (_recentMsgs.size() > MAX_CACHE) {
            _recentMsgs.clear();
        }
    }
}

bool MeshManager::send(uint32_t dest, const String& msg) {
    return mesh.sendSingle(dest, msg);
}

bool MeshManager::broadcast(const String& msg) {
    mesh.sendBroadcast(msg);
    return true;
}

std::vector<uint32_t> MeshManager::getNodeList() {
    return mesh.getNodeList();
}

uint32_t MeshManager::getNodeId() {
    return mesh.getNodeId();
}

void MeshManager::onReceive(MeshReceiveCallback cb) {
    _receiveCb = cb;
}

void MeshManager::onNewConnection(MeshEventCallback cb) {
    _connectCb = cb;
}

void MeshManager::onDroppedConnection(MeshEventCallback cb) {
    _dropCb = cb;
}

void MeshManager::internalReceive(uint32_t from, String& msg) {
    if (_recentMsgs.count(msg) > 0) return;

    if (_recentMsgs.size() >= MAX_CACHE) {
        _recentMsgs.clear();
    }
    _recentMsgs.insert(msg);

    if (_receiveCb) _receiveCb(from, msg);
}
