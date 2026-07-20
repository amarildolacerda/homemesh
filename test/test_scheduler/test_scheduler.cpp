#include <unity.h>
#include <scheduler.h>

TaskScheduler scheduler;

void setUp(void) {
    scheduler.init();
    scheduler.clear();
}

void tearDown(void) {
}

void test_add_agenda_returns_valid_id(void) {
    uint8_t id = scheduler.addAgenda(10, 30, true);
    TEST_ASSERT_EQUAL(1, id);
}

void test_add_cyclic_returns_valid_id(void) {
    uint8_t id = scheduler.addCyclic(15, false);
    TEST_ASSERT_EQUAL(1, id);
}

void test_add_timer_returns_valid_id(void) {
    uint8_t id = scheduler.addTimer(5, true);
    TEST_ASSERT_EQUAL(1, id);
}

void test_ids_increment(void) {
    uint8_t id1 = scheduler.addAgenda(8, 0, false);
    uint8_t id2 = scheduler.addCyclic(30, true);
    uint8_t id3 = scheduler.addTimer(10, false);
    TEST_ASSERT_EQUAL(1, id1);
    TEST_ASSERT_EQUAL(2, id2);
    TEST_ASSERT_EQUAL(3, id3);
}

void test_remove_existing_returns_true(void) {
    uint8_t id = scheduler.addAgenda(12, 0, true);
    TEST_ASSERT_TRUE(scheduler.remove(id));
}

void test_remove_nonexistent_returns_false(void) {
    TEST_ASSERT_FALSE(scheduler.remove(99));
}

void test_count_after_adds(void) {
    scheduler.addAgenda(8, 0, false);
    scheduler.addCyclic(30, true);
    TEST_ASSERT_EQUAL(2, scheduler.count());
}

void test_count_after_remove(void) {
    uint8_t id = scheduler.addAgenda(9, 0, true);
    scheduler.addCyclic(20, false);
    scheduler.remove(id);
    TEST_ASSERT_EQUAL(1, scheduler.count());
}

void test_set_state_returns_true_for_existing(void) {
    uint8_t id = scheduler.addAgenda(14, 0, false);
    TEST_ASSERT_TRUE(scheduler.setState(id, true));
}

void test_set_state_returns_false_for_nonexistent(void) {
    TEST_ASSERT_FALSE(scheduler.setState(99, true));
}

void test_get_state_after_set(void) {
    uint8_t id = scheduler.addCyclic(10, false);
    TEST_ASSERT_FALSE(scheduler.getState(id));
    scheduler.setState(id, true);
    TEST_ASSERT_TRUE(scheduler.getState(id));
}

void test_clear_removes_all(void) {
    scheduler.addAgenda(6, 0, true);
    scheduler.addCyclic(15, false);
    scheduler.addTimer(3, true);
    scheduler.clear();
    TEST_ASSERT_EQUAL(0, scheduler.count());
}

void test_load_from_json(void) {
    JsonDocument doc;
    JsonArray arr = doc["scheduler"].to<JsonArray>();
    JsonObject t1 = arr.add<JsonObject>();
    t1["id"] = 10;
    t1["type"] = 0;
    t1["active"] = true;
    t1["state"] = false;
    t1["hour"] = 7;
    t1["minute"] = 30;
    t1["interval"] = 0;
    t1["duration"] = 0;

    JsonObject t2 = arr.add<JsonObject>();
    t2["id"] = 20;
    t2["type"] = 1;
    t2["active"] = true;
    t2["state"] = true;
    t2["hour"] = 0;
    t2["minute"] = 0;
    t2["interval"] = 60;
    t2["duration"] = 0;

    scheduler.load(doc);
    TEST_ASSERT_EQUAL(2, scheduler.count());
}

void test_save_to_json(void) {
    scheduler.addAgenda(18, 45, true);
    scheduler.addCyclic(120, false);

    JsonDocument doc;
    scheduler.save(doc);

    JsonArray arr = doc["scheduler"].as<JsonArray>();
    TEST_ASSERT_EQUAL(2, arr.size());

    JsonObject t1 = arr[0];
    TEST_ASSERT_EQUAL(1, t1["id"].as<int>());
    TEST_ASSERT_EQUAL(18, t1["hour"].as<int>());
}

void test_task_type_access(void) {
    scheduler.addAgenda(10, 0, true);
    scheduler.addCyclic(25, false);
    scheduler.addTimer(7, true);

    const auto& tasks = scheduler.tasks();
    TEST_ASSERT_EQUAL(3, tasks.size());
    TEST_ASSERT_EQUAL(ScheduleType::Agenda, tasks[0].type);
    TEST_ASSERT_EQUAL(ScheduleType::Cyclic, tasks[1].type);
    TEST_ASSERT_EQUAL(ScheduleType::Timer, tasks[2].type);
}

int main(int argc, char** argv) {
    UNITY_BEGIN();
    RUN_TEST(test_add_agenda_returns_valid_id);
    RUN_TEST(test_add_cyclic_returns_valid_id);
    RUN_TEST(test_add_timer_returns_valid_id);
    RUN_TEST(test_ids_increment);
    RUN_TEST(test_remove_existing_returns_true);
    RUN_TEST(test_remove_nonexistent_returns_false);
    RUN_TEST(test_count_after_adds);
    RUN_TEST(test_count_after_remove);
    RUN_TEST(test_set_state_returns_true_for_existing);
    RUN_TEST(test_set_state_returns_false_for_nonexistent);
    RUN_TEST(test_get_state_after_set);
    RUN_TEST(test_clear_removes_all);
    RUN_TEST(test_load_from_json);
    RUN_TEST(test_save_to_json);
    RUN_TEST(test_task_type_access);
    return UNITY_END();
}
