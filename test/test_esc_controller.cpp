#include <iostream>
#include "test_framework.h"
#include "../main/config.h"
#include "../main/components/ESCController/ESCController.h"
#include "../mocks/mock_events.h"

TEST(testESCControllerInit) {
    mockEventsClear();
    ESCController controller;

    controller.init();

    // Should have: 4x rmt_new_tx_channel, 4x rmt_enable, 4x rmt_new_copy_encoder
    // NO rmt_transmit during init (scheduler-driven)
    int channel_count = 0;
    int enable_count = 0;
    int encoder_count = 0;
    int transmit_count = 0;

    for (const auto& event : g_mock_events) {
        if (event.function_name == "rmt_new_tx_channel") channel_count++;
        if (event.function_name == "rmt_enable") enable_count++;
        if (event.function_name == "rmt_new_copy_encoder") encoder_count++;
        if (event.function_name == "rmt_transmit") transmit_count++;
    }

    ASSERT_EQ(4, channel_count);
    ASSERT_EQ(4, enable_count);
    ASSERT_EQ(4, encoder_count);
    ASSERT_EQ(0, transmit_count);  // No transmission during init

    // Verify first channel configuration uses parameterized values
    ASSERT_EQ("rmt_new_tx_channel", g_mock_events[0].function_name);
    ASSERT_CONTAINS(g_mock_events[0].input_json, R"("gpio_num": 1)");
    ASSERT_CONTAINS(g_mock_events[0].input_json, R"("resolution_hz": 1000000)");
    ASSERT_CONTAINS(g_mock_events[0].input_json, R"("mem_block_symbols": 64)");

    // Verify scheduler timing is initialized (should trigger immediately)
    ASSERT_EQ(0, controller.getNextActionTime());
}

TEST(testSetAllThrottle) {
    mockEventsClear();
    ESCController controller;

    controller.init();
    mockEventsClear();

    // Set all motors to different throttle values using compile-time sized array
    uint16_t throttles[NUM_ESCS] = {250, 500, 750, 1000};
    controller.setAllThrottle(throttles);

    // setAllThrottle generates NO mock events
    ASSERT_EQ(0, static_cast<int>(g_mock_events.size()));

    // Verify all throttles are stored correctly
    ASSERT_EQ(250, controller.getThrottle(0));
    ASSERT_EQ(500, controller.getThrottle(1));
    ASSERT_EQ(750, controller.getThrottle(2));
    ASSERT_EQ(1000, controller.getThrottle(3));
}

TEST(testPerformScheduledAction) {
    mockEventsClear();
    ESCController controller;

    controller.init();

    // Set different throttle values for each motor
    controller.setThrottle(0, 0);     // 0% = 1000us
    controller.setThrottle(1, 500);   // 50% = 1500us
    controller.setThrottle(2, 750);   // 75% = 1750us
    controller.setThrottle(3, 1000);  // 100% = 2000us

    uint64_t initial_time = controller.getNextActionTime();
    mockEventsClear();  // Clear init and setThrottle events

    // Perform scheduled action - should transmit all 4 ESCs
    controller.performScheduledAction();

    // Should have exactly 4 rmt_transmit calls
    int transmit_count = 0;
    for (const auto& event : g_mock_events) {
        if (event.function_name == "rmt_transmit") transmit_count++;
    }
    ASSERT_EQ(4, transmit_count);

    // Verify all transmissions use loop_count = 0 (transmit once, not infinite)
    for (const auto& event : g_mock_events) {
        if (event.function_name == "rmt_transmit") {
            ASSERT_CONTAINS(event.input_json, R"("loop_count": 0)");
        }
    }

    // Verify symbol data for each motor using array of expected values
    // Format: {duration0 (high pulse), duration1 (low pulse)}
    uint16_t expected_symbols[4][2] = {
        {1000, 19000},  // Motor 0: 0% throttle = 1000us high, 19000us low
        {1500, 18500},  // Motor 1: 50% throttle = 1500us high, 18500us low
        {1750, 18250},  // Motor 2: 75% throttle = 1750us high, 18250us low
        {2000, 18000}   // Motor 3: 100% throttle = 2000us high, 18000us low
    };

    for (int i = 0; i < 4; i++) {
        ASSERT_CONTAINS(g_mock_events[i].input_json,
                        ("\"duration0\": " + std::to_string(expected_symbols[i][0])).c_str());
        ASSERT_CONTAINS(g_mock_events[i].input_json, R"("level0": 1)");
        ASSERT_CONTAINS(g_mock_events[i].input_json,
                        ("\"duration1\": " + std::to_string(expected_symbols[i][1])).c_str());
        ASSERT_CONTAINS(g_mock_events[i].input_json, R"("level1": 0)");
    }

    // Verify scheduler timing is updated (should add 20000us to previous time)
    ASSERT_EQ(initial_time + ESC_PERIOD_US, controller.getNextActionTime());
}

TEST(testSchedulerIntegration) {
    mockEventsClear();
    ESCController controller;

    controller.init();

    // Initial time should be 0 (trigger immediately)
    ASSERT_EQ(0, controller.getNextActionTime());

    // Verify consistent 20ms timing intervals over multiple cycles
    for (int i = 1; i <= 3; i++) {
        controller.performScheduledAction();
        ASSERT_EQ(i * ESC_PERIOD_US, controller.getNextActionTime());
    }

    mockEventsClear();
}

int main() {
    std::cout << "Running ESC Controller Tests..." << std::endl;
    std::cout << "=============================" << std::endl;

    RUN_TEST(testESCControllerInit);
    RUN_TEST(testSetAllThrottle);
    RUN_TEST(testPerformScheduledAction);
    RUN_TEST(testSchedulerIntegration);

    std::cout << "=============================" << std::endl;
    std::cout << "All tests passed!" << std::endl;

    return 0;
}
