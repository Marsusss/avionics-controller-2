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

    // Configure each sensor's capture channel
    for (uint8_t i = 0; i < NUM_ULTRASOUND_SENSORS; i++) {
        sensors[i].echo_pin = ULTRASOUND_ECHO_PINS[i];
        sensors[i].position = ULTRASOUND_POSITIONS[i];
        sensors[i].last_distance_mm = 0;

        // Set trigger-to-rise from config (will be overwritten if auto-calibrating)
        sensors[i].trigger_to_rise_us = ULTRASOUND_TRIGGER_TO_RISE_US[i];

        // Create capture channel for echo pin
        // Capture falling edge only (echo pulse end)
        mcpwm_capture_channel_config_t cap_ch_config = {
            .gpio_num = sensors[i].echo_pin,
            .prescale = 1,
            .flags = {
                .neg_edge = true,   // Capture falling edge
                .pos_edge = false,  // Don't capture rising edge
                .pull_up = false,
                .pull_down = false,
                .invert_cap_signal = false,
                .io_loop_back = false,
                .keep_io_conf_at_exit = false
            }
        };
        mcpwm_new_capture_channel(capture_timer, &cap_ch_config, &sensors[i].cap_channel);

        // Enable capture channel (no callback needed - we poll instead)
        mcpwm_capture_channel_enable(sensors[i].cap_channel);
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

        if (mcpwm_capture_channel_get_last_capture(sensors[i].cap_channel, &capture_value, &capture_edge) == ESP_OK) {
            // Capture timer synced to trigger timer, resets to 0 on every trigger
            // capture_value = time from trigger HIGH to echo LOW
            uint32_t total_time_us = capture_value / (ULTRASOUND_CAPTURE_RESOLUTION_HZ / 1000000);

            // Subtract trigger-to-rise time to get actual sound travel time
            assert(total_time_us > sensors[i].trigger_to_rise_us &&
                   "Capture time less than trigger-to-rise time: invalid measurement or wrong calibration");

            uint32_t time_of_flight_us = total_time_us - sensors[i].trigger_to_rise_us;
            sensors[i].last_distance_mm = timeToDistance(time_of_flight_us);
        }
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
    // Most efficient: just return incremented value
    // Assumes updateDistances() is called each cycle on schedule
    uint64_t scheduled_time = next_action_time_us;

    // Sanity check: if timing has drifted significantly, recalculate
    // This catches unforeseen issues but shouldn't happen in normal operation
    int64_t drift = (int64_t)(scheduled_time - esp_timer_get_time());

    // If drift is > 10ms off (should be ~30ms ahead), recalculate from scratch
    if (drift < 20000 || drift > 40000) {
        // Deep trouble - timing is off! Recalculate from init time
        uint64_t time_since_init = esp_timer_get_time() - init_time_us;
        uint64_t cycles_elapsed = time_since_init / ULTRASOUND_PERIOD_US;
        scheduled_time = init_time_us + ((cycles_elapsed + 1) * ULTRASOUND_PERIOD_US) - 2000;
    }

    return scheduled_time;
}

uint8_t UltrasoundSensorController::captureEdgeTimestamps(
    mcpwm_cap_channel_handle_t* channels,
    uint8_t num_channels,
    uint16_t* timestamps_out_us
) {
    // Wait for one trigger cycle to complete
    uint64_t wait_until = esp_timer_get_time() + ULTRASOUND_PERIOD_US;
    while (esp_timer_get_time() < wait_until) {}

    // Poll all channels and capture timestamps
    uint8_t successful_captures = 0;
    for (uint8_t i = 0; i < num_channels; i++) {
        uint32_t capture_value;
        uint32_t capture_edge;

        if (mcpwm_capture_channel_get_last_capture(channels[i], &capture_value, &capture_edge) == ESP_OK) {
            timestamps_out_us[i] = capture_value / (ULTRASOUND_CAPTURE_RESOLUTION_HZ / 1000000);
            successful_captures++;
        } else {
            timestamps_out_us[i] = 0;  // Mark failed capture
        }
    }

    return successful_captures;
}

void UltrasoundSensorController::calibrateSensors() {
    // Create temporary capture channels for RISING edge on all echo pins (parallel setup)
    mcpwm_cap_channel_handle_t temp_channels[NUM_ULTRASOUND_SENSORS];

    for (uint8_t i = 0; i < NUM_ULTRASOUND_SENSORS; i++) {
        mcpwm_capture_channel_config_t temp_config = {
            .gpio_num = sensors[i].echo_pin,
            .prescale = 1,
            .flags = {
                .neg_edge = false,
                .pos_edge = true,  // Capture rising edge for calibration
                .pull_up = false,
                .pull_down = false,
                .invert_cap_signal = false,
                .io_loop_back = false,
                .keep_io_conf_at_exit = false
            }
        };
        mcpwm_new_capture_channel(capture_timer, &temp_config, &temp_channels[i]);
        mcpwm_capture_channel_enable(temp_channels[i]);
    }

    // Collect samples for all sensors in parallel
    uint16_t samples[NUM_ULTRASOUND_SENSORS][ULTRASOUND_CALIBRATION_SAMPLES];
    uint16_t timestamps[NUM_ULTRASOUND_SENSORS];

    for (uint8_t sample = 0; sample < ULTRASOUND_CALIBRATION_SAMPLES; sample++) {
        uint8_t captured = captureEdgeTimestamps(temp_channels, NUM_ULTRASOUND_SENSORS, timestamps);

        // Retry if not all sensors captured successfully
        if (captured < NUM_ULTRASOUND_SENSORS) {
            sample--;
            continue;
        }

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

uint32_t UltrasoundSensorController::timeToDistance(uint32_t time_of_flight_us) const {
    // Distance = (time * speed_of_sound) / 2
    // speed_of_sound = 343 m/s = 343000 mm/s = 343 mm/ms = 0.343 mm/us
    // For integer arithmetic: distance_mm = (time_us * 343000) / (1000000 * 2)
    // Simplified: distance_mm = (time_us * 343) / 2000
    return (time_of_flight_us * SPEED_OF_SOUND_M_PER_S) / 2000;
}
