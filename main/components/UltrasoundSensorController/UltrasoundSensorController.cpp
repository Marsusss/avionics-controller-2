#include "UltrasoundSensorController.h"
#include "../../config.h"
#include "../common/mcpwm_utils.h"
#include <array>
#include <cassert>
#include <climits>
#include <cstdint>

#ifdef TESTING_MODE
#include "../../../mocks/mock_mcpwm_cap.h"
#include "../../../mocks/mock_time.h"
#else
#include "driver/mcpwm_cap.h"
#include "driver/mcpwm_sync.h"
#include "esp_timer.h"
#endif

// NOTE: No bounds checking on sensor indices - intentional hard failure on bad index
// This follows "hard failures over silent errors" design principle

// HC-SR04 sensor array - compile-time fixed size, initialized in init()
static std::array<HC_SR04, NUM_ULTRASOUND_SENSORS> sensors;

void UltrasoundSensorController::init() {
    // Initialize sensor data
    for (uint8_t i = 0; i < NUM_ULTRASOUND_SENSORS; i++) {
        sensors[i].echo_pin = ULTRASOUND_ECHO_PINS[i];
        sensors[i].position = ULTRASOUND_POSITIONS[i];
        sensors[i].last_distance_mm = 0;
        sensors[i].trigger_to_rise_us = ULTRASOUND_TRIGGER_TO_RISE_US[i];
    }

    // Create synchronized trigger and capture system
    std::array<mcpwm_cap_channel_handle_t, NUM_ULTRASOUND_SENSORS> cap_channels;
    SynchronizedCaptureHandles handles;

    createSynchronizedTriggerAndCapture(ULTRASOUND_MCPWM_GROUP, ULTRASOUND_TIMER_RESOLUTION_HZ,
                                        ULTRASOUND_PERIOD_TICKS, ULTRASOUND_TRIGGER_PIN,
                                        ULTRASOUND_TRIGGER_PULSE_WIDTH_TICKS, ULTRASOUND_ECHO_PINS.data(),
                                        NUM_ULTRASOUND_SENSORS, ULTRASOUND_CAPTURE_PRESCALE,
                                        false, // capture_rising_edge
                                        true, // capture_falling_edge
                                        &handles, cap_channels.data());

    // Store capture timer (needed for calibration channel creation)
    capture_timer = handles.capture_timer;

    // Store channel handles in sensor structs
    for (uint8_t i = 0; i < NUM_ULTRASOUND_SENSORS; i++) {
        sensors[i].cap_channel = cap_channels[i];
    }

    // Auto-calibrate all sensors if enabled
    if (ULTRASOUND_AUTO_CALIBRATE) {
        calibrateSensors();
    }

    // Record initialization time AFTER hardware setup for accuracy
    init_time_us = esp_timer_get_time();
    next_action_time_us = init_time_us + ULTRASOUND_PERIOD_US - ULTRASOUND_READ_OFFSET_US;
}

void UltrasoundSensorController::updateDistances() {
    // Poll each capture channel for the latest echo falling edge
    for (uint8_t i = 0; i < NUM_ULTRASOUND_SENSORS; i++) {
        uint32_t capture_value;
        uint32_t capture_edge;

        const int result =
            mcpwm_capture_channel_get_last_capture(sensors[i].cap_channel, &capture_value, &capture_edge);
        assert(result == ESP_OK && "Capture channel failed to read");

        // Capture timer synced to trigger timer, resets to 0 on every trigger
        // capture_value = time from trigger HIGH to echo LOW
        // 16MHz = 16 ticks/us, power-of-2 enables compiler to use bit shift
        const uint32_t total_time_us = capture_value / (ULTRASOUND_CAPTURE_RESOLUTION_HZ / 1000000);

        // Subtract trigger-to-rise time to get actual sound travel time
        assert(total_time_us > sensors[i].trigger_to_rise_us &&
               "Capture time less than trigger-to-rise time: invalid measurement or wrong calibration");

        const uint32_t time_of_flight_us = total_time_us - sensors[i].trigger_to_rise_us;
        sensors[i].last_distance_mm = timeUsToDistanceMm(time_of_flight_us);
    }

    next_action_time_us += ULTRASOUND_PERIOD_US;
}

uint32_t UltrasoundSensorController::getDistance(uint8_t sensor_index) const {
    return sensors[sensor_index].last_distance_mm;
}

SensorPosition UltrasoundSensorController::getPosition(uint8_t sensor_index) const {
    return sensors[sensor_index].position;
}

uint16_t UltrasoundSensorController::getTriggerToRise(uint8_t sensor_index) const {
    return sensors[sensor_index].trigger_to_rise_us;
}

uint64_t UltrasoundSensorController::getTimeOfNextRequiredAction() const {
    return next_action_time_us;
}

void UltrasoundSensorController::captureEdgeTimestamps(mcpwm_cap_channel_handle_t* channels,
                                                       uint8_t num_channels, uint16_t* timestamps_out_us) {
    // Wait for one trigger cycle to complete
    const uint64_t wait_until = static_cast<uint64_t>(esp_timer_get_time()) + ULTRASOUND_PERIOD_US;
    while (static_cast<uint64_t>(esp_timer_get_time()) < wait_until) {
    }

    // Poll all channels and capture timestamps
    for (uint8_t i = 0; i < num_channels; i++) {
        uint32_t capture_value;
        uint32_t capture_edge;

        const int result = mcpwm_capture_channel_get_last_capture(channels[i], &capture_value, &capture_edge);
        assert(result == ESP_OK && "Capture channel failed to read");

        timestamps_out_us[i] =
            static_cast<uint16_t>(capture_value / (ULTRASOUND_CAPTURE_RESOLUTION_HZ / 1000000));
    }
}

void UltrasoundSensorController::calibrateSensors() {
    // Create temporary capture channels for RISING edge calibration
    std::array<mcpwm_cap_channel_handle_t, NUM_ULTRASOUND_SENSORS> temp_channels;
    createCaptureChannels(capture_timer, ULTRASOUND_ECHO_PINS.data(), NUM_ULTRASOUND_SENSORS,
                          ULTRASOUND_CAPTURE_PRESCALE,
                          true, // capture_rising_edge
                          false, // capture_falling_edge
                          temp_channels.data());

    // Collect samples for all sensors in parallel
    std::array<std::array<uint16_t, ULTRASOUND_CALIBRATION_SAMPLES>, NUM_ULTRASOUND_SENSORS> samples;
    std::array<uint16_t, NUM_ULTRASOUND_SENSORS> timestamps;

    for (uint8_t sample = 0; sample < ULTRASOUND_CALIBRATION_SAMPLES; sample++) {
        captureEdgeTimestamps(temp_channels.data(), NUM_ULTRASOUND_SENSORS, timestamps.data());

        // Store samples
        for (uint8_t i = 0; i < NUM_ULTRASOUND_SENSORS; i++) {
            samples[i][sample] = timestamps[i];
        }
    }

    // Calculate statistics and validate for each sensor
    for (uint8_t i = 0; i < NUM_ULTRASOUND_SENSORS; i++) {
        uint16_t min_value = UINT16_MAX;
        uint16_t max_value = 0;
        uint32_t sum = 0;

        for (uint8_t sample = 0; sample < ULTRASOUND_CALIBRATION_SAMPLES; sample++) {
            const uint16_t value = samples[i][sample];
            sum += value;
            if (value < min_value) {
                min_value = value;
            }
            if (value > max_value) {
                max_value = value;
            }
        }

        const uint16_t average = static_cast<uint16_t>(sum / ULTRASOUND_CALIBRATION_SAMPLES);
        const uint16_t range = max_value - min_value;
        const uint16_t max_allowed_range =
            static_cast<uint16_t>((average * ULTRASOUND_CALIBRATION_MAX_RANGE_PERCENT) / 100);

        assert(range <= max_allowed_range &&
               "Calibration failed: range too high, check sensor connection or environment");

        sensors[i].trigger_to_rise_us = average;

#ifdef CALIBRATION_VERBOSE
        printf("Sensor %d calibration: avg=%u us, min=%u, max=%u, range=%u (%.1f%%)\n", i, average, min_value,
               max_value, range, (100.0 * range) / average);
#endif
    }

    // Clean up temporary channels
    for (uint8_t i = 0; i < NUM_ULTRASOUND_SENSORS; i++) {
        mcpwm_capture_channel_disable(temp_channels[i]);
        mcpwm_del_capture_channel(temp_channels[i]);
    }
}

uint32_t UltrasoundSensorController::timeUsToDistanceMm(uint32_t time_of_flight_us) const {
    // Distance = (time * speed_of_sound) / 2
    // speed_of_sound = 343 m/s = 343000 mm/s = 343 mm/ms = 0.343 mm/us
    // For integer arithmetic: distance_mm = (time_us * 343000) / (1000000 * 2)
    // Simplified: distance_mm = (time_us * 343) / 2000
    return (time_of_flight_us * SPEED_OF_SOUND_M_PER_S) / 2000;
}
