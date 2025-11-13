#include <iostream>
#include "test_framework.h"
#include "../main/config.h"
#include "../main/components/ESCController/ESCController.h"
#include "../mocks/mock_events.h"

TEST(testESCControllerInit) {
    mockEventsClear();
    ESCController controller;

    controller.init();

    // Should have: 4x rmt_new_tx_channel, 4x rmt_enable, 4x create_throttle_encoder, 4x rmt_transmit
    int channel_count = 0;
    int enable_count = 0;
    int encoder_count = 0;
    int transmit_count = 0;

    for (const auto& event : g_mock_events) {
        if (event.function_name == "rmt_new_tx_channel") channel_count++;
        if (event.function_name == "rmt_enable") enable_count++;
        if (event.function_name == "create_throttle_encoder") encoder_count++;
        if (event.function_name == "rmt_transmit") transmit_count++;
    }

    ASSERT_EQ(4, channel_count);
    ASSERT_EQ(4, enable_count);
    ASSERT_EQ(4, encoder_count);
    ASSERT_EQ(4, transmit_count);

    // Verify first channel configuration (first event should be rmt_new_tx_channel for GPIO 1)
    ASSERT_EQ("rmt_new_tx_channel", g_mock_events[0].function_name);
    ASSERT_CONTAINS(g_mock_events[0].input_json, R"("gpio_num": 1)");
    ASSERT_CONTAINS(g_mock_events[0].input_json, R"("resolution_hz": 1000000)");
    ASSERT_CONTAINS(g_mock_events[0].input_json, R"("mem_block_symbols": 64)");

    // Verify infinite loop transmission (loop_count = -1)
    bool found_infinite_loop = false;
    for (const auto& event : g_mock_events) {
        if (event.function_name == "rmt_transmit" &&
            event.input_json.find(R"("loop_count": -1)") != std::string::npos) {
            found_infinite_loop = true;
            break;
        }
    }
    ASSERT_EQ(true, found_infinite_loop);
}

TEST(testSetSingleThrottle) {
    mockEventsClear();
    ESCController controller;

    controller.init();
    mockEventsClear();  // Clear init events

    // Set motor 0 to 50% (throttle = 500)
    controller.setThrottle(0, 500);

    // With encoder-based approach, setThrottle generates NO mock events
    // It only updates the volatile variable
    ASSERT_EQ(0, static_cast<int>(g_mock_events.size()));

    // Verify throttle is stored (should be 500)
    ASSERT_EQ(500, controller.getThrottle(0));
}

TEST(testSetAllThrottle) {
    mockEventsClear();
    ESCController controller;

    controller.init();
    mockEventsClear();

    // Set all motors to different throttle values using an array
    uint16_t throttles[4] = {250, 500, 750, 1000};
    controller.setAllThrottle(throttles);

    // With encoder-based approach, setAllThrottle generates NO mock events
    ASSERT_EQ(0, static_cast<int>(g_mock_events.size()));

    // Verify all throttles are stored correctly
    ASSERT_EQ(250, controller.getThrottle(0));
    ASSERT_EQ(500, controller.getThrottle(1));
    ASSERT_EQ(750, controller.getThrottle(2));
    ASSERT_EQ(1000, controller.getThrottle(3));
}

TEST(testThrottleClamping) {
    mockEventsClear();
    ESCController controller;

    controller.init();
    mockEventsClear();

    // Try to set throttle above maximum (should clamp to 1000)
    controller.setThrottle(0, 1500);

    // No mock events (encoder-based approach)
    ASSERT_EQ(0, static_cast<int>(g_mock_events.size()));

    // Should be clamped to 1000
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
