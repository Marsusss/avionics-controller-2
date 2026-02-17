#include <iostream>
#include <sstream>
#include "test_framework.h"
#include "../main/config.h"
#include "../main/led_blink.h"
#include "../mocks/mock_events.h"
#include "../mocks/mock_gpio.h"

TEST(testLedBlinkInit) {
    mockEventsClear();

    ledBlinkInit();

    ASSERT_EQ(1, static_cast<int>(g_mock_events.size()));
    ASSERT_EQ("gpio_config", g_mock_events[0].function_name);
    ASSERT_CONTAINS(g_mock_events[0].input_json, R"("mode": 1)");

    std::ostringstream expected_mask;
    expected_mask << R"("pin_bit_mask": )" << (1ULL << LED_GPIO_PIN);
    ASSERT_CONTAINS(g_mock_events[0].input_json, expected_mask.str());
}

TEST(testLedBlinkTiming) {
    mockEventsClear();

    ledBlinkCycle();

    ASSERT_EQ(4, static_cast<int>(g_mock_events.size()));

    for (const auto& event : g_mock_events) {
        ASSERT_TRUE(event.end_time_us >= event.start_time_us);
        ASSERT_EQ(event.delta_time_us, event.end_time_us - event.start_time_us);
    }
}

TEST(testMultipleCycles) {
    mockEventsClear();

    ledBlinkCycle();
    ledBlinkCycle();
    ledBlinkCycle();

    ASSERT_EQ(12, static_cast<int>(g_mock_events.size()));

    for (int cycle = 0; cycle < 3; cycle++) {
        int base = cycle * 4;

        ASSERT_EQ("gpio_set_level", g_mock_events[base + 0].function_name);
        ASSERT_CONTAINS(g_mock_events[base + 0].input_json,
            ("\"gpio_num\": " + std::to_string(LED_GPIO_PIN)).c_str());
        ASSERT_CONTAINS(g_mock_events[base + 0].input_json, R"("level": 1)");

        ASSERT_EQ("vTaskDelay", g_mock_events[base + 1].function_name);
        ASSERT_CONTAINS(g_mock_events[base + 1].input_json, R"("ticks": 1000)");

        ASSERT_EQ("gpio_set_level", g_mock_events[base + 2].function_name);
        ASSERT_CONTAINS(g_mock_events[base + 2].input_json,
            ("\"gpio_num\": " + std::to_string(LED_GPIO_PIN)).c_str());
        ASSERT_CONTAINS(g_mock_events[base + 2].input_json, R"("level": 0)");

        ASSERT_EQ("vTaskDelay", g_mock_events[base + 3].function_name);
        ASSERT_CONTAINS(g_mock_events[base + 3].input_json, R"("ticks": 2000)");
    }
}

int main() {
    std::cout << "Running LED Blink Tests..." << std::endl;
    std::cout << "=============================" << std::endl;

    RUN_TEST(testLedBlinkInit);
    RUN_TEST(testLedBlinkTiming);
    RUN_TEST(testMultipleCycles);

    std::cout << "=============================" << std::endl;
    std::cout << "All tests passed!" << std::endl;

    return 0;
}
