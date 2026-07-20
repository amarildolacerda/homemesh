#pragma once

#include <Arduino.h>
#include <functional>
#include <vector>
#include <set>

using MeshReceiveCallback = std::function<void(uint32_t from, String& msg)>;
using MeshEventCallback = std::function<void(uint32_t nodeId)>;

class MeshManager {
public:
    void init(const char* prefix, const char* password, uint16_t port = 5555);
    void update();

    bool send(uint32_t dest, const String& msg);
    bool broadcast(const String& msg);
    std::vector<uint32_t> getNodeList();

    uint32_t getNodeId();

    void onReceive(MeshReceiveCallback cb);
    void onNewConnection(MeshEventCallback cb);
    void onDroppedConnection(MeshEventCallback cb);

private:
    void internalReceive(uint32_t from, String& msg);

    MeshReceiveCallback _receiveCb = nullptr;
    MeshEventCallback _connectCb = nullptr;
    MeshEventCallback _dropCb = nullptr;

    std::set<String> _recentMsgs;
    unsigned long _lastCleanup = 0;

    static const size_t MAX_CACHE = 32;
    static const unsigned long CLEANUP_INTERVAL = 30000;
};
