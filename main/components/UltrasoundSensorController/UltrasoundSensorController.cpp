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
        // Initialize sensor data from config
        sensors[i].echo_pin = ULTRASOUND_ECHO_PINS[i];
        sensors[i].position = ULTRASOUND_POSITIONS[i];
        sensors[i].last_distance_mm = 0;

        // Auto-calibrate if trigger_to_rise_us is 0
        if (ULTRASOUND_TRIGGER_TO_RISE_US[i] == 0) {
            sensors[i].trigger_to_rise_us = calibrateSensor(i);
        } else {
            sensors[i].trigger_to_rise_us = ULTRASOUND_TRIGGER_TO_RISE_US[i];
        }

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

        // Get the latest captured value (falling edge timestamp)
        // This reads hardware capture register without using interrupts
        if (mcpwm_capture_channel_get_last_capture(sensors[i].cap_channel, &capture_value, &capture_edge) == ESP_OK) {
            // Capture timer is synced to trigger timer and resets to 0 on every trigger
            // capture_value = time from trigger HIGH to echo LOW
            // This includes: trigger_to_rise_us + actual_sound_travel_time
            uint32_t capture_ticks = capture_value;

            // Convert ticks to microseconds (at 20MHz resolution, 1 tick = 0.05us)
            uint32_t total_time_us = capture_ticks / (ULTRASOUND_CAPTURE_RESOLUTION_HZ / 1000000);

            // Subtract trigger-to-rise time to get actual sound travel time
            // trigger_to_rise_us accounts for: cable delay + HC-SR04 internal delay
            // This should never be negative - if it is, calibration is wrong or data is invalid
            assert(total_time_us > sensors[i].trigger_to_rise_us &&
                   "Capture time less than trigger-to-rise time: invalid measurement or wrong calibration");

            uint32_t time_of_flight_us = total_time_us - sensors[i].trigger_to_rise_us;

            // Calculate and store distance
            sensors[i].last_distance_mm = timeToDistance(time_of_flight_us);
        }
    }

    // Update next action time for next cycle (no need to update trigger timestamp - hardware synced)
    next_action_time_us += ULTRASOUND_PERIOD_US;
}

uint32_t UltrasoundSensorController::getDistance(uint8_t sensor_index) const {
    // No bounds checking - intentional hard failure on bad index
    return sensors[sensor_index].last_distance_mm;
}

char UltrasoundSensorController::getPosition(uint8_t sensor_index) const {
    // No bounds checking - intentional hard failure on bad index
    return sensors[sensor_index].position;
}

uint16_t UltrasoundSensorController::getTriggerToRise(uint8_t sensor_index) const {
    // No bounds checking - intentional hard failure on bad index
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

uint16_t UltrasoundSensorController::calibrateSensor(uint8_t sensor_index) {
    // Create temporary capture channel for RISING edge on echo pin
    mcpwm_cap_channel_handle_t temp_channel;
    mcpwm_capture_channel_config_t temp_config = {
        .gpio_num = sensors[sensor_index].echo_pin,
        .prescale = 1,
        .flags = {
            .neg_edge = false,  // Don't capture falling edge
            .pos_edge = true,   // Capture rising edge
            .pull_up = false,
            .pull_down = false,
            .invert_cap_signal = false,
            .io_loop_back = false,
            .keep_io_conf_at_exit = false
        }
    };
    mcpwm_new_capture_channel(capture_timer, &temp_config, &temp_channel);
    mcpwm_capture_channel_enable(temp_channel);

    // Collect samples
    uint16_t samples[ULTRASOUND_CALIBRATION_SAMPLES];
    uint16_t min_value = UINT16_MAX;
    uint16_t max_value = 0;
    uint32_t sum = 0;

    for (uint8_t i = 0; i < ULTRASOUND_CALIBRATION_SAMPLES; i++) {
        // Wait for one trigger cycle to complete
        uint64_t wait_until = esp_timer_get_time() + ULTRASOUND_PERIOD_US;
        while (esp_timer_get_time() < wait_until) {
            // Busy wait (could use delay, but this is init-time only)
        }

        // Read captured rising edge timestamp
        uint32_t capture_value;
        uint32_t capture_edge;
        if (mcpwm_capture_channel_get_last_capture(temp_channel, &capture_value, &capture_edge) == ESP_OK) {
            // Convert ticks to microseconds
            uint16_t rise_time_us = capture_value / (ULTRASOUND_CAPTURE_RESOLUTION_HZ / 1000000);

            samples[i] = rise_time_us;
            sum += rise_time_us;

            if (rise_time_us < min_value) min_value = rise_time_us;
            if (rise_time_us > max_value) max_value = rise_time_us;
        } else {
            // Failed to capture - retry this sample
            i--;
        }
    }

    // Calculate average
    uint16_t average = sum / ULTRASOUND_CALIBRATION_SAMPLES;

    // Check variance: (max - min) must be < 10% of average
    uint16_t variance = max_value - min_value;
    uint16_t max_allowed_variance = (average * ULTRASOUND_CALIBRATION_MAX_VARIANCE_PERCENT) / 100;

    assert(variance <= max_allowed_variance &&
           "Calibration failed: variance too high, check sensor connection or environment");

    // Clean up temporary channel
    mcpwm_capture_channel_disable(temp_channel);
    mcpwm_del_capture_channel(temp_channel);

#ifdef CALIBRATION_VERBOSE
    printf("Sensor %d calibration: avg=%u us, min=%u, max=%u, variance=%u (%.1f%%)\n",
           sensor_index, average, min_value, max_value, variance,
           (100.0 * variance) / average);
#endif

    return average;
}

uint32_t UltrasoundSensorController::timeToDistance(uint32_t time_of_flight_us) const {
    // Distance = (time * speed_of_sound) / 2
    // speed_of_sound = 343 m/s = 343000 mm/s = 343 mm/ms = 0.343 mm/us
    // For integer arithmetic: distance_mm = (time_us * 343000) / (1000000 * 2)
    // Simplified: distance_mm = (time_us * 343) / 2000
    return (time_of_flight_us * SPEED_OF_SOUND_M_PER_S) / 2000;
}
