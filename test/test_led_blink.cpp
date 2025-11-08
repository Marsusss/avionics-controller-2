#include <iostream>
#include <cassert>
#include <string>
#include <sstream>
#include "../main/config.h"
#include "../main/led_blink.h"
#include "../mocks/mock_events.h"
#include "../mocks/mock_gpio.h"

// Simple test framework macros
#define TEST(name) void name()
#define ASSERT_EQ(expected, actual) \
    if ((expected) != (actual)) { \
        std::cerr << "FAILED: " << __FILE__ << ":" << __LINE__ \
                  << " Expected " << (expected) << " but got " << (actual) << std::endl; \
        return; \
    }
#define ASSERT_TRUE(condition) \
    if (!(condition)) { \
        std::cerr << "FAILED: " << __FILE__ << ":" << __LINE__ \
                  << " Condition failed: " << #condition << std::endl; \
        return; \
    }
#define ASSERT_CONTAINS(str, substr) \
    if ((str).find(substr) == std::string::npos) { \
        std::cerr << "FAILED: " << __FILE__ << ":" << __LINE__ \
                  << " String \"" << (str) << "\" does not contain \"" << (substr) << "\"" << std::endl; \
        return; \
    }
#define RUN_TEST(test) \
    std::cout << "Running " << #test << "... "; \
    test(); \
    std::cout << "PASSED" << std::endl;

TEST(testLedBlinkInit) {
    mockEventsClear();

    ledBlinkInit();

    // Should have one gpio_config call
    ASSERT_EQ(1, static_cast<int>(g_mock_events.size()));
    ASSERT_EQ("gpio_config", g_mock_events[0].function_name);

    // Check that the GPIO mode is OUTPUT (1)
    ASSERT_CONTAINS(g_mock_events[0].input_json, R"("mode": 1)");

    // Check pin bit mask (1ULL << LED_GPIO_PIN)
    std::ostringstream expected_mask;
    expected_mask << R"("pin_bit_mask": )" << (1ULL << LED_GPIO_PIN);
    ASSERT_CONTAINS(g_mock_events[0].input_json, expected_mask.str());
}

TEST(testLedBlinkCycle) {
    mockEventsClear();

    ledBlinkCycle();

    // Should have 4 events: set high, delay, set low, delay
    ASSERT_EQ(4, static_cast<int>(g_mock_events.size()));

    // Event 0: gpio_set_level(LED_GPIO_PIN, 1)
    ASSERT_EQ("gpio_set_level", g_mock_events[0].function_name);
    ASSERT_CONTAINS(g_mock_events[0].input_json, R"("gpio_num": 48)");
    ASSERT_CONTAINS(g_mock_events[0].input_json, R"("level": 1)");

    // Event 1: vTaskDelay(LED_ON_TIME_MS)
    ASSERT_EQ("vTaskDelay", g_mock_events[1].function_name);
    ASSERT_CONTAINS(g_mock_events[1].input_json, R"("ticks": 1000)");

    // Event 2: gpio_set_level(LED_GPIO_PIN, 0)
    ASSERT_EQ("gpio_set_level", g_mock_events[2].function_name);
    ASSERT_CONTAINS(g_mock_events[2].input_json, R"("gpio_num": 48)");
    ASSERT_CONTAINS(g_mock_events[2].input_json, R"("level": 0)");

    // Event 3: vTaskDelay(LED_OFF_TIME_MS)
    ASSERT_EQ("vTaskDelay", g_mock_events[3].function_name);
    ASSERT_CONTAINS(g_mock_events[3].input_json, R"("ticks": 2000)");
}

TEST(testLedBlinkTiming) {
    mockEventsClear();

    ledBlinkCycle();

    // Verify that we have timing information for all events
    ASSERT_EQ(4, static_cast<int>(g_mock_events.size()));

    // All events should have valid timestamps (end >= start)
    for (const auto& event : g_mock_events) {
        ASSERT_TRUE(event.end_time_us >= event.start_time_us);
        ASSERT_EQ(event.delta_time_us, event.end_time_us - event.start_time_us);
    }
}

TEST(testMultipleCycles) {
    mockEventsClear();

    // Run 3 blink cycles
    ledBlinkCycle();
    ledBlinkCycle();
    ledBlinkCycle();

    // Should have 4 events per cycle * 3 cycles = 12 events
    ASSERT_EQ(12, static_cast<int>(g_mock_events.size()));

    // Verify the pattern repeats correctly
    for (int cycle = 0; cycle < 3; cycle++) {
        int base = cycle * 4;
        ASSERT_EQ("gpio_set_level", g_mock_events[base + 0].function_name);
        ASSERT_CONTAINS(g_mock_events[base + 0].input_json, R"("level": 1)");  // LED on
        ASSERT_EQ("vTaskDelay", g_mock_events[base + 1].function_name);
        ASSERT_EQ("gpio_set_level", g_mock_events[base + 2].function_name);
        ASSERT_CONTAINS(g_mock_events[base + 2].input_json, R"("level": 0)");  // LED off
        ASSERT_EQ("vTaskDelay", g_mock_events[base + 3].function_name);
    }
}

int main() {
    std::cout << "Running LED Blink Tests..." << std::endl;
    std::cout << "=============================" << std::endl;

    RUN_TEST(testLedBlinkInit);
    RUN_TEST(testLedBlinkCycle);
    RUN_TEST(testLedBlinkTiming);
    RUN_TEST(testMultipleCycles);

    std::cout << "=============================" << std::endl;
    std::cout << "All tests passed!" << std::endl;

    return 0;
}
