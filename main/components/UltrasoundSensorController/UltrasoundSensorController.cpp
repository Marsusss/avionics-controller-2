#include "UltrasoundSensorController.h"
#include "../common/timer_utils.h"
#include "../../config.h"
#include <cassert>

#ifdef TESTING_MODE
#include "../../../mocks/mock_time.h"
#else
#include "stm32f4xx_hal.h"
#endif

static HC_SR04 sensors[NUM_ULTRASOUND_SENSORS];

// get_time_us: returns current time in microseconds
// On real hardware: HAL_GetTick() * 1000 (ms -> us) or DWT cycle counter
// In tests: mock
static uint64_t get_time_us() {
#ifdef TESTING_MODE
    return esp_timer_get_time();
#else
    return static_cast<uint64_t>(HAL_GetTick()) * 1000;
#endif
}

void UltrasoundSensorController::init() {
    for (uint8_t i = 0; i < NUM_ULTRASOUND_SENSORS; i++) {
        sensors[i].echo_pin = ULTRASOUND_ECHO_PINS[i];
        sensors[i].channel_index = i;
        sensors[i].position = ULTRASOUND_POSITIONS[i];
        sensors[i].last_distance_mm = 0;
        sensors[i].trigger_to_rise_us = ULTRASOUND_TRIGGER_TO_RISE_US[i];
    }

    SynchronizedCaptureHandle handles = initSynchronizedTriggerAndCapture(
        ULTRASOUND_TRIGGER_PRESCALER,
        ULTRASOUND_PERIOD_TICKS,
        ULTRASOUND_TRIGGER_PULSE_WIDTH_TICKS,
        ULTRASOUND_CAPTURE_PRESCALER,
        NUM_ULTRASOUND_SENSORS,
        true  // capture falling edge
    );

    trigger_timer = handles.trigger_timer;
    capture_timer = handles.capture_timer;

    if (ULTRASOUND_AUTO_CALIBRATE) {
        calibrateSensors();
    }

    init_time_us = get_time_us();
    next_action_time_us = init_time_us + ULTRASOUND_PERIOD_US - ULTRASOUND_READ_OFFSET_US;
}

void UltrasoundSensorController::updateDistances() {
    for (uint8_t i = 0; i < NUM_ULTRASOUND_SENSORS; i++) {
        uint32_t capture_value = readCaptureValue(capture_timer, sensors[i].channel_index);

        // At 1MHz tick rate, capture_value is directly in microseconds
        uint32_t total_time_us = capture_value / ULTRASOUND_CAPTURE_TICKS_PER_US;

        assert(total_time_us > sensors[i].trigger_to_rise_us &&
               "Capture time less than trigger-to-rise time: invalid measurement or wrong calibration");

        uint32_t time_of_flight_us = total_time_us - sensors[i].trigger_to_rise_us;
        sensors[i].last_distance_mm = timeUsToDistanceMm(time_of_flight_us);
    }

    next_action_time_us += ULTRASOUND_PERIOD_US;
}

uint32_t UltrasoundSensorController::getDistance(uint8_t sensor_index) const {
    return sensors[sensor_index].last_distance_mm;
}

char UltrasoundSensorController::getPosition(uint8_t sensor_index) const {
    return sensors[sensor_index].position;
}

uint16_t UltrasoundSensorController::getTriggerToRise(uint8_t sensor_index) const {
    return sensors[sensor_index].trigger_to_rise_us;
}

uint64_t UltrasoundSensorController::getTimeOfNextRequiredAction() const {
    return next_action_time_us;
}

void UltrasoundSensorController::calibrationWaitAndCapture(uint16_t* timestamps_out_us) {
    uint64_t wait_until = get_time_us() + ULTRASOUND_PERIOD_US;
    while (get_time_us() < wait_until) {}

    for (uint8_t i = 0; i < NUM_ULTRASOUND_SENSORS; i++) {
        uint32_t capture_value = readCaptureValue(capture_timer, i);
        timestamps_out_us[i] = capture_value / ULTRASOUND_CAPTURE_TICKS_PER_US;
    }
}

void UltrasoundSensorController::calibrateSensors() {
    // Reconfigure capture channels for rising edge (calibration)
    configureCaptureEdge(capture_timer, NUM_ULTRASOUND_SENSORS, false);  // false = rising edge

    uint16_t samples[NUM_ULTRASOUND_SENSORS][ULTRASOUND_CALIBRATION_SAMPLES];
    uint16_t timestamps[NUM_ULTRASOUND_SENSORS];

    for (uint8_t sample = 0; sample < ULTRASOUND_CALIBRATION_SAMPLES; sample++) {
        calibrationWaitAndCapture(timestamps);
        for (uint8_t i = 0; i < NUM_ULTRASOUND_SENSORS; i++) {
            samples[i][sample] = timestamps[i];
        }
    }

    for (uint8_t i = 0; i < NUM_ULTRASOUND_SENSORS; i++) {
        uint16_t min_value = UINT16_MAX;
        uint16_t max_value = 0;
        uint32_t sum = 0;

        for (uint8_t sample = 0; sample < ULTRASOUND_CALIBRATION_SAMPLES; sample++) {
            uint16_t value = samples[i][sample];
            sum += value;
            if (value < min_value) min_value = value;
            if (value > max_value) max_value = value;
        }

        uint16_t average = sum / ULTRASOUND_CALIBRATION_SAMPLES;
        uint16_t range = max_value - min_value;
        uint16_t max_allowed_range = (average * ULTRASOUND_CALIBRATION_MAX_RANGE_PERCENT) / 100;

        assert(range <= max_allowed_range &&
               "Calibration failed: range too high, check sensor connection or environment");

        sensors[i].trigger_to_rise_us = average;
    }

    // Restore capture channels to falling edge (normal operation)
    restoreCaptureEdge(capture_timer, NUM_ULTRASOUND_SENSORS, true);  // true = falling edge
}

uint32_t UltrasoundSensorController::timeUsToDistanceMm(uint32_t time_of_flight_us) const {
    return (time_of_flight_us * SPEED_OF_SOUND_M_PER_S) / 2000;
}
