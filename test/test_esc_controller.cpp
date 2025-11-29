#include <iostream>
#include "test_framework.h"
#include "../main/config.h"
#include "../main/components/ESCController/ESCController.h"
#include "../mocks/mock_events.h"

TEST(testESCControllerInit) {
    mockEventsClear();
    ESCController controller;

    controller.init();

    // Count MCPWM function calls
    int timer_count = 0;
    int operator_count = 0;
    int connect_count = 0;
    int comparator_count = 0;
    int set_compare_count = 0;
    int generator_count = 0;
    int timer_event_count = 0;
    int compare_event_count = 0;
    int timer_enable_count = 0;
    int timer_start_count = 0;

    for (const auto& event : g_mock_events) {
        if (event.function_name == "mcpwm_new_timer") timer_count++;
        if (event.function_name == "mcpwm_new_operator") operator_count++;
        if (event.function_name == "mcpwm_operator_connect_timer") connect_count++;
        if (event.function_name == "mcpwm_new_comparator") comparator_count++;
        if (event.function_name == "mcpwm_comparator_set_compare_value") set_compare_count++;
        if (event.function_name == "mcpwm_new_generator") generator_count++;
        if (event.function_name == "mcpwm_generator_set_action_on_timer_event") timer_event_count++;
        if (event.function_name == "mcpwm_generator_set_action_on_compare_event") compare_event_count++;
        if (event.function_name == "mcpwm_timer_enable") timer_enable_count++;
        if (event.function_name == "mcpwm_timer_start_stop") timer_start_count++;
    }

    // Verify call counts
    ASSERT_EQ(1, timer_count);          // 1 shared timer
    ASSERT_EQ(4, operator_count);       // 4 operators (one per ESC)
    ASSERT_EQ(4, connect_count);        // 4 connections
    ASSERT_EQ(4, comparator_count);     // 4 comparators
    ASSERT_EQ(4, set_compare_count);    // 4 initial compare values
    ASSERT_EQ(4, generator_count);      // 4 generators
    ASSERT_EQ(4, timer_event_count);    // 4 timer event actions
    ASSERT_EQ(4, compare_event_count);  // 4 compare event actions
    ASSERT_EQ(1, timer_enable_count);   // 1 timer enable
    ASSERT_EQ(1, timer_start_count);    // 1 timer start

    // Verify timer configuration
    for (const auto& event : g_mock_events) {
        if (event.function_name == "mcpwm_new_timer") {
            ASSERT_CONTAINS(event.input_json, R"("group_id": 0)");
            ASSERT_CONTAINS(event.input_json, R"("resolution_hz": 20000000)");  // 20MHz
            ASSERT_CONTAINS(event.input_json, R"("count_mode": 0)");  // UP mode
            ASSERT_CONTAINS(event.input_json, R"("period_ticks": 400000)");  // 20ms
        }
    }

    // Verify initial compare values (all should be 20000 = 0% throttle)
    for (const auto& event : g_mock_events) {
        if (event.function_name == "mcpwm_comparator_set_compare_value") {
            ASSERT_CONTAINS(event.input_json, R"("cmp_value": 20000)");
        }
    }
}

TEST(testSetAllThrottle) {
    mockEventsClear();
    ESCController controller;

    controller.init();
    mockEventsClear();

    // Test boundary and intermediate values: 0%, 25%, 50%, 100%
    struct {
        uint16_t throttle;
        uint16_t expected_ticks;
    } test_cases[] = {
        {0, 20000},      // 0% → 1ms pulse → 20000 ticks
        {5000, 25000},   // 25% → 1.25ms pulse → 25000 ticks
        {10000, 30000},  // 50% → 1.5ms pulse → 30000 ticks
        {20000, 40000}   // 100% → 2ms pulse → 40000 ticks
    };

    uint16_t throttles[NUM_ESCS] = {test_cases[0].throttle, test_cases[1].throttle,
                                     test_cases[2].throttle, test_cases[3].throttle};
    controller.setAllThrottle(throttles);

    // Should generate 4 mcpwm_comparator_set_compare_value calls
    ASSERT_EQ(4, static_cast<int>(g_mock_events.size()));

    for (int i = 0; i < 4; i++) {
        ASSERT_EQ("mcpwm_comparator_set_compare_value", g_mock_events[i].function_name);
        ASSERT_CONTAINS(g_mock_events[i].input_json,
                        ("\"cmp_value\": " + std::to_string(test_cases[i].expected_ticks)).c_str());
        ASSERT_EQ(test_cases[i].throttle, controller.getThrottle(i));
    }
}

int main() {
    std::cout << "Running ESC Controller Tests (MCPWM)..." << std::endl;
    std::cout << "========================================" << std::endl;

    RUN_TEST(testESCControllerInit);
    RUN_TEST(testSetAllThrottle);

    std::cout << "========================================" << std::endl;
    std::cout << "All tests passed!" << std::endl;

    return 0;
}
