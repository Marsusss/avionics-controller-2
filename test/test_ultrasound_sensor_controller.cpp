#include "test_framework.h"
#include "../main/components/UltrasoundSensorController/UltrasoundSensorController.h"
#include "../main/config.h"
#include "../mocks/mock_events.h"
#include "../mocks/mock_timer.h"
#include "../mocks/mock_time.h"
#include <iostream>

TEST(testUltrasoundSensorControllerInit) {
    mockEventsClear();
    mockSetTime(1000000);
    mockSetAutoAdvanceTime(100);
    UltrasoundSensorController controller;

    controller.init();

    // Should see HAL_TIM_PWM_Init (trigger timer) and HAL_TIM_IC_Init (capture timer)
    bool found_pwm_init = false, found_ic_init = false;
    for (const auto& e : g_mock_events) {
        if (e.function_name == "HAL_TIM_PWM_Init") {
            found_pwm_init = true;
            ASSERT_CONTAINS(e.input_json, R"("prescaler": 83)");
            ASSERT_CONTAINS(e.input_json, R"("period": 31999)");  // 32000 - 1
        }
        if (e.function_name == "HAL_TIM_IC_Init") {
            found_ic_init = true;
            ASSERT_CONTAINS(e.input_json, R"("prescaler": 83)");
        }
    }
    ASSERT_EQ(true, found_pwm_init);
    ASSERT_EQ(true, found_ic_init);

    // Should configure master/slave sync
    bool found_master = false, found_slave = false;
    for (const auto& e : g_mock_events) {
        if (e.function_name == "HAL_TIMEx_MasterConfigSynchronization") {
            found_master = true;
            ASSERT_CONTAINS(e.input_json, R"("trigger": "UPDATE")");
        }
        if (e.function_name == "HAL_TIM_SlaveConfigSynchro") {
            found_slave = true;
            ASSERT_CONTAINS(e.input_json, R"("slave_mode": "RESET")");
        }
    }
    ASSERT_EQ(true, found_master);
    ASSERT_EQ(true, found_slave);

    // Should configure 4 capture channels with falling edge (normal mode)
    // Plus calibration reconfigures to rising then back to falling
    if (ULTRASOUND_AUTO_CALIBRATE) {
        bool found_rising = false;
        for (const auto& e : g_mock_events) {
            if (e.function_name == "HAL_TIM_IC_ConfigChannel") {
                if (e.input_json.find("\"polarity\": \"rising\"") != std::string::npos) {
                    found_rising = true;
                    break;
                }
            }
        }
        ASSERT_EQ(true, found_rising);
    }
}

TEST(testUpdateDistances) {
    mockEventsClear();
    mockClearCaptureValues();
    mockSetTime(1000000);
    mockSetAutoAdvanceTime(100);
    UltrasoundSensorController controller;

    controller.init();
    mockEventsClear();

    // At 1MHz tick rate (ULTRASOUND_CAPTURE_TICKS_PER_US = 1), ticks == microseconds
    // For 1000mm distance:
    //   TOF = 2*1000 / 343 = 5831us
    //   Total = 5831 + 400 (trigger_to_rise) = 6231us = 6231 ticks
    for (uint8_t i = 0; i < NUM_ULTRASOUND_SENSORS; i++) {
        mockSetCaptureValue(i, 6231);
    }

    controller.updateDistances();

    // Verify ReadCapturedValue was called for each sensor
    int read_count = 0;
    for (const auto& e : g_mock_events) {
        if (e.function_name == "HAL_TIM_ReadCapturedValue") read_count++;
    }
    ASSERT_EQ(NUM_ULTRASOUND_SENSORS, read_count);

    // distance = (5831 * 343) / 2000 = 999.8 -> 999 or 1000
    for (uint8_t i = 0; i < NUM_ULTRASOUND_SENSORS; i++) {
        uint32_t distance = controller.getDistance(i);
        ASSERT_EQ(true, distance >= 999 && distance <= 1001);
    }
}

TEST(testGetters) {
    mockEventsClear();
    mockSetTime(1000000);
    mockSetAutoAdvanceTime(100);
    UltrasoundSensorController controller;

    controller.init();

    ASSERT_EQ('F', controller.getPosition(0));
    ASSERT_EQ('B', controller.getPosition(1));
    ASSERT_EQ('L', controller.getPosition(2));
    ASSERT_EQ('R', controller.getPosition(3));

    for (uint8_t i = 0; i < NUM_ULTRASOUND_SENSORS; i++) {
        ASSERT_EQ(0U, controller.getDistance(i));
    }

    uint64_t next_action = controller.getTimeOfNextRequiredAction();
    ASSERT_EQ(true, next_action > 0);
}

TEST(testDistanceCalculation) {
    mockEventsClear();
    mockClearCaptureValues();
    mockSetTime(1000000);
    mockSetAutoAdvanceTime(100);
    UltrasoundSensorController controller;

    controller.init();
    mockEventsClear();

    struct { uint32_t distance_mm; } test_cases[] = {
        {100}, {500}, {1000}, {2000}
    };

    for (const auto& tc : test_cases) {
        mockClearCaptureValues();

        // TOF = distance_mm * 2000 / 343 (us)
        // Total = TOF + trigger_to_rise (400us)
        // At 1MHz, ticks == us
        uint32_t tof_us = (tc.distance_mm * 2000) / 343;
        uint32_t total_ticks = tof_us + 400;

        for (uint8_t i = 0; i < NUM_ULTRASOUND_SENSORS; i++) {
            mockSetCaptureValue(i, total_ticks);
        }

        mockEventsClear();
        controller.updateDistances();

        for (uint8_t i = 0; i < NUM_ULTRASOUND_SENSORS; i++) {
            uint32_t distance = controller.getDistance(i);
            ASSERT_EQ(true, distance >= tc.distance_mm - 1 && distance <= tc.distance_mm + 1);
        }
    }
}

int main() {
    std::cout << "Running Ultrasound Sensor Controller Tests..." << std::endl;
    std::cout << "==================================================" << std::endl;

    RUN_TEST(testUltrasoundSensorControllerInit);
    RUN_TEST(testUpdateDistances);
    RUN_TEST(testGetters);
    RUN_TEST(testDistanceCalculation);

    std::cout << "==================================================" << std::endl;
    std::cout << "All tests passed!" << std::endl;

    return 0;
}
