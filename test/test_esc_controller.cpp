#include <iostream>
#include "test_framework.h"
#include "../main/config.h"
#include "../main/components/ESCController/ESCController.h"
#include "../mocks/mock_events.h"

TEST(testESCControllerInit) {
    mockEventsClear();
    ESCController controller;

    controller.init();

    // Should see: HAL_TIM_PWM_Init, then per channel: ConfigChannel + Start
    bool found_init = false;
    for (const auto& e : g_mock_events) {
        if (e.function_name == "HAL_TIM_PWM_Init") {
            found_init = true;
            ASSERT_CONTAINS(e.input_json, R"("prescaler": 83)");   // 84MHz / 1MHz - 1
            ASSERT_CONTAINS(e.input_json, R"("period": 19999)");   // 20000 - 1 (ARR zero-indexed)
            break;
        }
    }
    ASSERT_EQ(true, found_init);

    // Should configure 4 channels with initial pulse = 1000 (ESC_THROTTLE_MIN_TICKS)
    int config_count = 0;
    for (const auto& e : g_mock_events) {
        if (e.function_name == "HAL_TIM_PWM_ConfigChannel") {
            ASSERT_CONTAINS(e.input_json, R"("pulse": 1000)");
            config_count++;
        }
    }
    ASSERT_EQ(NUM_ESCS, config_count);

    // Should start PWM on all 4 channels
    int start_count = 0;
    for (const auto& e : g_mock_events) {
        if (e.function_name == "HAL_TIM_PWM_Start") start_count++;
    }
    ASSERT_EQ(NUM_ESCS, start_count);
}

TEST(testSetAllThrottle) {
    mockEventsClear();
    ESCController controller;
    controller.init();
    mockEventsClear();

    struct { uint16_t throttle; uint16_t expected_ticks; } test_cases[] = {
        {0, 1000},     // 0% -> 1ms pulse
        {250, 1250},   // 25% -> 1.25ms pulse
        {500, 1500},   // 50% -> 1.5ms pulse
        {1000, 2000}   // 100% -> 2ms pulse
    };

    uint16_t throttles[NUM_ESCS] = {
        test_cases[0].throttle, test_cases[1].throttle,
        test_cases[2].throttle, test_cases[3].throttle
    };
    controller.setAllThrottle(throttles);

    const char* channel_names[] = {"CH1", "CH2", "CH3", "CH4"};
    int compare_idx = 0;
    for (const auto& e : g_mock_events) {
        if (e.function_name == "HAL_TIM_SetCompare") {
            ASSERT_CONTAINS(e.input_json,
                ("\"channel\": \"" + std::string(channel_names[compare_idx]) + "\"").c_str());
            ASSERT_CONTAINS(e.input_json,
                ("\"value\": " + std::to_string(test_cases[compare_idx].expected_ticks)).c_str());
            ASSERT_EQ(test_cases[compare_idx].throttle, controller.getThrottle(compare_idx));
            compare_idx++;
        }
    }
    ASSERT_EQ(4, compare_idx);
}

int main() {
    std::cout << "Running ESC Controller Tests..." << std::endl;
    std::cout << "==================================" << std::endl;

    RUN_TEST(testESCControllerInit);
    RUN_TEST(testSetAllThrottle);

    std::cout << "==================================" << std::endl;
    std::cout << "All tests passed!" << std::endl;

    return 0;
}
