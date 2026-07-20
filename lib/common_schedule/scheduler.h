#pragma once

#include <ArduinoJson.h>
#include <stdint.h>
#include <stddef.h>
#include <vector>
#include <functional>

enum class ScheduleType {
    Agenda,
    Cyclic,
    Timer
};

struct ScheduleTask {
    uint8_t id;
    ScheduleType type;
    bool active = false;
    bool state = false;

    // Agenda
    uint8_t hour = 0;
    uint8_t minute = 0;

    // Cyclic
    uint16_t intervalMin = 0;

    // Timer
    uint16_t durationMin = 0;

    unsigned long lastRun = 0;
    unsigned long timerStarted = 0;
};

using ScheduleCallback = std::function<void(const ScheduleTask& task)>;

class TaskScheduler {
public:
    void init();
    void update();

    uint8_t addAgenda(uint8_t hour, uint8_t minute, bool initialState);
    uint8_t addCyclic(uint16_t intervalMin, bool initialState);
    uint8_t addTimer(uint16_t durationMin, bool initialState);

    bool remove(uint8_t id);
    bool setState(uint8_t id, bool state);
    bool getState(uint8_t id);

    void clear();
    void load(JsonDocument& doc);
    void save(JsonDocument& doc);

    void onTrigger(ScheduleCallback cb);

    size_t count() const { return _tasks.size(); }
    const std::vector<ScheduleTask>& tasks() const { return _tasks; }

private:
    void execute(ScheduleTask& task);

    std::vector<ScheduleTask> _tasks;
    ScheduleCallback _triggerCb = nullptr;
    uint8_t _nextId = 1;
    unsigned long _lastCheck = 0;
};
