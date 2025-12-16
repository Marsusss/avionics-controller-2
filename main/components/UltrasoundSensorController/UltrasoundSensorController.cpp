#include "UltrasoundSensorController.h"
#include "../common/mcpwm_utils.h"
#include "../../config.h"
#include <cassert>

#ifdef TESTING_MODE
#include "../../../mocks/mock_mcpwm_cap.h"
#include "../../../mocks/mock_mcpwm_sync.h"
#include "../../../mocks/mock_time.h"
#else
#include "driver/mcpwm_cap.h"
#include "driver/mcpwm_sync.h"
#include "esp_timer.h"
#endif

// NOTE: No bounds checking on sensor indices - intentional hard failure on bad index
// This follows "hard failures over silent errors" design principle

// HC-SR04 sensor array - compile-time fixed size, initialized in init()
static HC_SR04 sensors[NUM_ULTRASOUND_SENSORS];

void UltrasoundSensorController::init() {
    // Create capture timer (shared for all echo captures)
    mcpwm_capture_timer_config_t cap_timer_config = {
        .group_id = ULTRASOUND_MCPWM_GROUP,
        .clk_src = MCPWM_CAPTURE_CLK_SRC_DEFAULT,
        .flags = {}
    };
    mcpwm_new_capture_timer(&cap_timer_config, &capture_timer);

    // Create trigger pulse using shared utility (single output)
    PWMOutputConfig trigger_output = {ULTRASOUND_TRIGGER_PIN, ULTRASOUND_TRIGGER_PULSE_WIDTH_TICKS};
    PWMOutputHandles trigger_handles;

    trigger_timer = createSquareWavePWMGenerator(
        ULTRASOUND_MCPWM_GROUP,
        ULTRASOUND_TIMER_RESOLUTION_HZ,
        ULTRASOUND_PERIOD_TICKS,
        &trigger_output,
        1,
        &trigger_handles
    );

    trigger_oper = trigger_handles.oper;
    trigger_gen = trigger_handles.gen;

    // Create sync source from trigger timer (triggers on timer empty = start of period)
    mcpwm_timer_sync_src_config_t sync_config = {
        .timer_event = MCPWM_TIMER_EVENT_EMPTY,  // Sync when trigger timer starts
        .flags = {}
    };
    mcpwm_new_timer_sync_src(trigger_timer, &sync_config, &sync_source);

    // Synchronize capture timer to trigger timer
    // Every time trigger timer resets (starts new trigger pulse), capture timer resets to 0
    mcpwm_capture_timer_sync_phase_config_t cap_sync_config = {
        .sync_src = sync_source,
        .count_value = 0,  // Reset capture timer to 0 on sync
        .direction = MCPWM_TIMER_DIRECTION_UP
    };
    mcpwm_capture_timer_set_phase_on_sync(capture_timer, &cap_sync_config);

    // Build capture channel configurations and initialize sensor data
    CaptureChannelConfig cap_configs[NUM_ULTRASOUND_SENSORS];
    mcpwm_cap_channel_handle_t cap_channels[NUM_ULTRASOUND_SENSORS];

    for (uint8_t i = 0; i < NUM_ULTRASOUND_SENSORS; i++) {
        sensors[i].echo_pin = ULTRASOUND_ECHO_PINS[i];
        sensors[i].position = ULTRASOUND_POSITIONS[i];
        sensors[i].last_distance_mm = 0;
        sensors[i].trigger_to_rise_us = ULTRASOUND_TRIGGER_TO_RISE_US[i];

        // Configure to capture falling edge only (echo pulse end)
        cap_configs[i].gpio_pin = sensors[i].echo_pin;
        cap_configs[i].capture_rising_edge = false;
        cap_configs[i].capture_falling_edge = true;
    }

    // Create and enable all capture channels using shared utility
    createCaptureChannels(capture_timer, cap_configs, NUM_ULTRASOUND_SENSORS, cap_channels);

    // Store channel handles in sensor structs
    for (uint8_t i = 0; i < NUM_ULTRASOUND_SENSORS; i++) {
        sensors[i].cap_channel = cap_channels[i];
    }

    // Auto-calibrate all sensors if enabled
    if (ULTRASOUND_AUTO_CALIBRATE) {
        calibrateSensors();
    }

    // Enable and start capture timer (trigger timer already started by createSquareWavePWMGenerator)
    mcpwm_capture_timer_enable(capture_timer);
    mcpwm_capture_timer_start(capture_timer);

    // Record initialization time AFTER hardware setup for accuracy
    init_time_us = esp_timer_get_time();
    // Schedule first read: period - read_offset after init
    next_action_time_us = init_time_us + ULTRASOUND_PERIOD_US - ULTRASOUND_READ_OFFSET_US;
}

void UltrasoundSensorController::updateDistances() {
    // Poll each capture channel for the latest echo falling edge
    for (uint8_t i = 0; i < NUM_ULTRASOUND_SENSORS; i++) {
        uint32_t capture_value;
        uint32_t capture_edge;

        int result = mcpwm_capture_channel_get_last_capture(sensors[i].cap_channel, &capture_value, &capture_edge);
        assert(result == ESP_OK && "Capture channel failed to read");

        // Capture timer synced to trigger timer, resets to 0 on every trigger
        // capture_value = time from trigger HIGH to echo LOW
        uint32_t total_time_us = capture_value / (ULTRASOUND_CAPTURE_RESOLUTION_HZ / 1000000);

        // Subtract trigger-to-rise time to get actual sound travel time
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

void UltrasoundSensorController::captureEdgeTimestamps(
    mcpwm_cap_channel_handle_t* channels,
    uint8_t num_channels,
    uint16_t* timestamps_out_us
) {
    // Wait for one trigger cycle to complete
    uint64_t wait_until = esp_timer_get_time() + ULTRASOUND_PERIOD_US;
    while (esp_timer_get_time() < wait_until) {}

    // Poll all channels and capture timestamps
    for (uint8_t i = 0; i < num_channels; i++) {
        uint32_t capture_value;
        uint32_t capture_edge;

        int result = mcpwm_capture_channel_get_last_capture(channels[i], &capture_value, &capture_edge);
        assert(result == ESP_OK && "Capture channel failed to read");

        timestamps_out_us[i] = capture_value / (ULTRASOUND_CAPTURE_RESOLUTION_HZ / 1000000);
    }
}

void UltrasoundSensorController::calibrateSensors() {
    // Build temporary capture channel configurations for RISING edge calibration
    CaptureChannelConfig temp_configs[NUM_ULTRASOUND_SENSORS];
    mcpwm_cap_channel_handle_t temp_channels[NUM_ULTRASOUND_SENSORS];

    for (uint8_t i = 0; i < NUM_ULTRASOUND_SENSORS; i++) {
        temp_configs[i].gpio_pin = sensors[i].echo_pin;
        temp_configs[i].capture_rising_edge = true;   // Capture rising edge for calibration
        temp_configs[i].capture_falling_edge = false;
    }

    // Create and enable all temporary channels using shared utility
    createCaptureChannels(capture_timer, temp_configs, NUM_ULTRASOUND_SENSORS, temp_channels);

    // Collect samples for all sensors in parallel
    uint16_t samples[NUM_ULTRASOUND_SENSORS][ULTRASOUND_CALIBRATION_SAMPLES];
    uint16_t timestamps[NUM_ULTRASOUND_SENSORS];

    for (uint8_t sample = 0; sample < ULTRASOUND_CALIBRATION_SAMPLES; sample++) {
        captureEdgeTimestamps(temp_channels, NUM_ULTRASOUND_SENSORS, timestamps);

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

#ifdef CALIBRATION_VERBOSE
        printf("Sensor %d calibration: avg=%u us, min=%u, max=%u, range=%u (%.1f%%)\n",
               i, average, min_value, max_value, range, (100.0 * range) / average);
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
