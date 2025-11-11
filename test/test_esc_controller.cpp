#include <iostream>
#include "test_framework.h"
#include "../main/config.h"
#include "../main/components/ESCController/ESCController.h"
#include "../mocks/mock_events.h"

TEST(testESCControllerInit) {
    mockEventsClear();
    ESCController controller;

    controller.init();

    // Should configure 4 RMT channels (one per ESC)
    int config_count = 0;
    int transmit_count = 0;
    for (const auto& event : g_mock_events) {
        if (event.function_name == "rmt_config_tx_channel") config_count++;
        if (event.function_name == "rmt_transmit_pulse") transmit_count++;
    }

    ASSERT_EQ(4, config_count);
    ASSERT_EQ(4, transmit_count);  // Initial throttle to 0

    // Verify first ESC configuration
    ASSERT_CONTAINS(g_mock_events[0].input_json, R"("gpio_pin": 1)");
    ASSERT_CONTAINS(g_mock_events[0].input_json, R"("channel": 0)");
    ASSERT_CONTAINS(g_mock_events[0].input_json, R"("resolution_hz": 1000000)");

    // Verify initial throttle pulse (0% = 1000us)
    ASSERT_CONTAINS(g_mock_events[1].input_json, R"("pulse_width_us": 1000)");
}

TEST(testSetSingleThrottle) {
    mockEventsClear();
    ESCController controller;

    controller.init();
    mockEventsClear();  // Clear init events

    // Set motor 0 to 50% (throttle = 500)
    controller.setThrottle(0, 500);

    ASSERT_EQ(1, static_cast<int>(g_mock_events.size()));
    ASSERT_EQ("rmt_transmit_pulse", g_mock_events[0].function_name);
    ASSERT_CONTAINS(g_mock_events[0].input_json, R"("channel": 0)");
    ASSERT_CONTAINS(g_mock_events[0].input_json, R"("pulse_width_us": 1500)");  // 1000 + 500

    // Verify throttle is stored
    ASSERT_EQ(500, controller.getThrottle(0));
}

TEST(testSetAllThrottle) {
    mockEventsClear();
    ESCController controller;

    controller.init();
    mockEventsClear();

    // Set all motors to 75% (throttle = 750)
    controller.setAllThrottle(750);

    ASSERT_EQ(4, static_cast<int>(g_mock_events.size()));

    // Verify all 4 transmissions
    for (int i = 0; i < 4; i++) {
        ASSERT_EQ("rmt_transmit_pulse", g_mock_events[i].function_name);
        ASSERT_CONTAINS(g_mock_events[i].input_json, R"("pulse_width_us": 1750)");  // 1000 + 750
    }

    // Verify all throttles are stored
    for (int i = 0; i < 4; i++) {
        ASSERT_EQ(750, controller.getThrottle(i));
    }
}

TEST(testThrottleClamping) {
    mockEventsClear();
    ESCController controller;

    controller.init();
    mockEventsClear();

    // Try to set throttle above maximum (should clamp to 1000)
    controller.setThrottle(0, 1500);

    ASSERT_EQ("rmt_transmit_pulse", g_mock_events[0].function_name);
    ASSERT_CONTAINS(g_mock_events[0].input_json, R"("pulse_width_us": 2000)");  // 1000 + 1000 (clamped)
    ASSERT_EQ(1000, controller.getThrottle(0));
}

int main() {
    std::cout << "Running ESC Controller Tests..." << std::endl;
    std::cout << "=============================" << std::endl;

    RUN_TEST(testESCControllerInit);
    RUN_TEST(testSetSingleThrottle);
    RUN_TEST(testSetAllThrottle);
    RUN_TEST(testThrottleClamping);

    std::cout << "=============================" << std::endl;
    std::cout << "All tests passed!" << std::endl;

    return 0;
}
