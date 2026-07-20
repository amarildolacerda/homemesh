#include "scheduler.h"
#include <Arduino.h>

void TaskScheduler::init() {
    _lastCheck = millis();
}

void TaskScheduler::update() {
    unsigned long now = millis();
    if (now - _lastCheck < 1000) return;
    _lastCheck = now;

    for (auto& task : _tasks) {
        if (!task.active) continue;

        switch (task.type) {
            case ScheduleType::Agenda: {
                // would need time lib integration
                break;
            }
            case ScheduleType::Cyclic: {
                unsigned long elapsed = (now - task.lastRun) / 60000;
                if (elapsed >= task.intervalMin) {
                    task.lastRun = now;
                    task.state = !task.state;
                    execute(task);
                }
                break;
            }
            case ScheduleType::Timer: {
                if (task.state) {
                    unsigned long elapsed = (now - task.timerStarted) / 60000;
                    if (elapsed >= task.durationMin) {
                        task.state = false;
                        execute(task);
                    }
                }
                break;
            }
        }
    }
}

uint8_t TaskScheduler::addAgenda(uint8_t hour, uint8_t minute, bool initialState) {
    ScheduleTask task;
    task.id = _nextId++;
    task.type = ScheduleType::Agenda;
    task.hour = hour;
    task.minute = minute;
    task.state = initialState;
    task.active = true;
    _tasks.push_back(task);
    return task.id;
}

uint8_t TaskScheduler::addCyclic(uint16_t intervalMin, bool initialState) {
    ScheduleTask task;
    task.id = _nextId++;
    task.type = ScheduleType::Cyclic;
    task.intervalMin = intervalMin;
    task.state = initialState;
    task.active = true;
    task.lastRun = millis();
    _tasks.push_back(task);
    return task.id;
}

uint8_t TaskScheduler::addTimer(uint16_t durationMin, bool initialState) {
    ScheduleTask task;
    task.id = _nextId++;
    task.type = ScheduleType::Timer;
    task.durationMin = durationMin;
    task.state = initialState;
    task.active = true;
    _tasks.push_back(task);
    return task.id;
}

bool TaskScheduler::remove(uint8_t id) {
    for (auto it = _tasks.begin(); it != _tasks.end(); ++it) {
        if (it->id == id) {
            _tasks.erase(it);
            return true;
        }
    }
    return false;
}

bool TaskScheduler::setState(uint8_t id, bool state) {
    for (auto& task : _tasks) {
        if (task.id == id) {
            task.state = state;
            if (task.type == ScheduleType::Timer && state) {
                task.timerStarted = millis();
            }
            execute(task);
            return true;
        }
    }
    return false;
}

bool TaskScheduler::getState(uint8_t id) {
    for (auto& task : _tasks) {
        if (task.id == id) return task.state;
    }
    return false;
}

void TaskScheduler::clear() {
    _tasks.clear();
    _nextId = 1;
}

void TaskScheduler::load(JsonDocument& doc) {
    _tasks.clear();
    JsonArray arr = doc["scheduler"].as<JsonArray>();
    for (JsonObject obj : arr) {
        ScheduleTask task;
        task.id = obj["id"];
        task.type = static_cast<ScheduleType>(obj["type"].as<int>());
        task.active = obj["active"];
        task.state = obj["state"];
        task.hour = obj["hour"];
        task.minute = obj["minute"];
        task.intervalMin = obj["interval"];
        task.durationMin = obj["duration"];
        task.lastRun = millis();
        _tasks.push_back(task);
        if (task.id >= _nextId) _nextId = task.id + 1;
    }
}

void TaskScheduler::save(JsonDocument& doc) {
    JsonArray arr = doc["scheduler"].to<JsonArray>();
    for (auto& task : _tasks) {
        JsonObject obj = arr.add<JsonObject>();
        obj["id"] = task.id;
        obj["type"] = static_cast<int>(task.type);
        obj["active"] = task.active;
        obj["state"] = task.state;
        obj["hour"] = task.hour;
        obj["minute"] = task.minute;
        obj["interval"] = task.intervalMin;
        obj["duration"] = task.durationMin;
    }
}

void TaskScheduler::onTrigger(ScheduleCallback cb) {
    _triggerCb = cb;
}

void TaskScheduler::execute(ScheduleTask& task) {
    if (_triggerCb) _triggerCb(task);
}
