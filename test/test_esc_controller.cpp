#include "../main/components/ESCController/ESCController.h"
#include "../main/config.h"
#include "../mocks/mock_events.h"
#include "test_framework.h"
#include <array>
#include <iostream>

TEST(testESCControllerInit) {
    mockEventsClear();
    ESCController controller;

    controller.init();

    // Should call createSquareWavePWMGenerator once
    ASSERT_EQ(1, static_cast<int>(g_mock_events.size()));
    ASSERT_EQ("createSquareWavePWMGenerator", g_mock_events[0].function_name);

    // Verify parameters passed to createSquareWavePWMGenerator
    const auto& event = g_mock_events[0];
    ASSERT_CONTAINS(event.input_json, R"("group_id": 0)");
    ASSERT_CONTAINS(event.input_json, R"("resolution_hz": 20000000)"); // 20MHz
    ASSERT_CONTAINS(event.input_json, R"("period_ticks": 400000)"); // 20ms
    ASSERT_CONTAINS(event.input_json, R"("num_outputs": 4)"); // 4 ESCs

    // Verify all 4 outputs configured with correct pins and initial pulse width
    ASSERT_CONTAINS(event.input_json, R"("gpio_pin": 1)");
    ASSERT_CONTAINS(event.input_json, R"("gpio_pin": 2)");
    ASSERT_CONTAINS(event.input_json, R"("gpio_pin": 6)");
    ASSERT_CONTAINS(event.input_json, R"("gpio_pin": 7)");
    ASSERT_CONTAINS(event.input_json, R"("pulse_width_ticks": 20000)"); // 0% throttle = 1ms = 20000 ticks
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
        {0, 20000}, // 0% → 1ms pulse → 20000 ticks
        {5000, 25000}, // 25% → 1.25ms pulse → 25000 ticks
        {10000, 30000}, // 50% → 1.5ms pulse → 30000 ticks
        {20000, 40000} // 100% → 2ms pulse → 40000 ticks
    };

    std::array<uint16_t, NUM_ESCS> throttles = {test_cases[0].throttle, test_cases[1].throttle,
                                                test_cases[2].throttle, test_cases[3].throttle};
    controller.setAllThrottle(throttles);

    // ESC 0 stays at 0% throttle (same as init), so no-op guard skips the hardware write
    // Only ESCs 1-3 generate mcpwm_comparator_set_compare_value calls
    ASSERT_EQ(3, static_cast<int>(g_mock_events.size()));

    for (uint8_t i = 0; i < 3; i++) {
        ASSERT_EQ("mcpwm_comparator_set_compare_value", g_mock_events[i].function_name);
        ASSERT_CONTAINS(g_mock_events[i].input_json,
                        ("\"cmp_value\": " + std::to_string(test_cases[i + 1].expected_ticks)).c_str());
    }

    // Verify all throttle values via getter (including the no-op ESC 0)
    for (uint8_t i = 0; i < 4; i++) {
        ASSERT_EQ(test_cases[i].throttle, controller.getThrottle(i));
    }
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
