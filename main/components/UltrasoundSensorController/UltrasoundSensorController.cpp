#include "UltrasoundSensorController.h"
#include "../../config.h"
#include <cassert>

#ifdef TESTING_MODE
#include "../../../mocks/mock_mcpwm_cap.h"
#include "../../../mocks/mock_mcpwm.h"
#else
#include "driver/mcpwm_prelude.h"
#include "driver/mcpwm_cap.h"
#endif

// HC-SR04 sensor array - compile-time fixed size, initialized in init()
static HC_SR04 sensors[NUM_ULTRASOUND_SENSORS];

void UltrasoundSensorController::init() {
    // Create capture timer (shared for all echo captures)
    mcpwm_capture_timer_config_t cap_timer_config = {
        .group_id = 0,  // Same group as ESC
        .clk_src = MCPWM_CAPTURE_CLK_SRC_DEFAULT,
        .flags = {}
    };
    mcpwm_new_capture_timer(&cap_timer_config, &capture_timer);

    // Create trigger timer (periodic trigger for all sensors)
    // Using group 0, timer 1 (ESC uses group 0, timer 0)
    mcpwm_timer_config_t timer_config = {
        .group_id = 0,  // Same group as ESC, different timer index
        .clk_src = MCPWM_TIMER_CLK_SRC_DEFAULT,
        .resolution_hz = ULTRASOUND_TIMER_RESOLUTION_HZ,  // 20MHz
        .count_mode = MCPWM_TIMER_COUNT_MODE_UP,
        .period_ticks = ULTRASOUND_PERIOD_TICKS,  // 32ms period
        .flags = {}
    };
    mcpwm_new_timer(&timer_config, &trigger_timer);

    // Create shared operator for trigger pulse
    mcpwm_operator_config_t oper_config = {
        .group_id = 0,
        .flags = {}
    };
    mcpwm_new_operator(&oper_config, &trigger_oper);

    // Connect operator to trigger timer
    mcpwm_operator_connect_timer(trigger_oper, trigger_timer);

    // Create comparator for 10us trigger pulse
    mcpwm_cmpr_handle_t trigger_cmpr;
    mcpwm_comparator_config_t cmpr_config = {
        .flags = {}
    };
    mcpwm_new_comparator(trigger_oper, &cmpr_config, &trigger_cmpr);

    // Set compare value for 10us pulse width
    mcpwm_comparator_set_compare_value(trigger_cmpr, ULTRASOUND_TRIGGER_PULSE_WIDTH_TICKS);

    // Create generator for shared trigger pin
    mcpwm_generator_config_t gen_config = {
        .gen_gpio_num = ULTRASOUND_TRIGGER_PIN,
        .flags = {}
    };
    mcpwm_new_generator(trigger_oper, &gen_config, &trigger_gen);

    // Set generator actions for trigger pulse:
    // - Set HIGH on timer empty (start of period) - this is the trigger
    // - Set LOW after 10us (on compare match)
    mcpwm_generator_set_action_on_timer_event(trigger_gen,
        MCPWM_GEN_TIMER_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, MCPWM_TIMER_EVENT_EMPTY, MCPWM_GEN_ACTION_HIGH));
    mcpwm_generator_set_action_on_compare_event(trigger_gen,
        MCPWM_GEN_COMPARE_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, trigger_cmpr, MCPWM_GEN_ACTION_LOW));

    // Configure each sensor's capture channel
    for (uint8_t i = 0; i < NUM_ULTRASOUND_SENSORS; i++) {
        // Initialize sensor data from config
        sensors[i].echo_pin = ULTRASOUND_ECHO_PINS[i];
        sensors[i].trigger_to_rise_us = ULTRASOUND_TRIGGER_TO_RISE_US[i];
        sensors[i].position = ULTRASOUND_POSITIONS[i];
        sensors[i].last_distance_mm = 0;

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

    // Enable and start timers (hardware runs continuously)
    mcpwm_capture_timer_enable(capture_timer);
    mcpwm_capture_timer_start(capture_timer);

    mcpwm_timer_enable(trigger_timer);
    mcpwm_timer_start_stop(trigger_timer, MCPWM_TIMER_START_NO_STOP);

    // Initialize trigger timestamp to 0
    last_trigger_timestamp = 0;
}

void UltrasoundSensorController::updateDistances() {
    // Poll each capture channel for the latest echo falling edge
    for (uint8_t i = 0; i < NUM_ULTRASOUND_SENSORS; i++) {
        uint32_t capture_value;
        uint32_t capture_edge;

        // Get the latest captured value (falling edge timestamp)
        // This reads hardware capture register without using interrupts
        if (mcpwm_capture_channel_get_last_capture(sensors[i].cap_channel, &capture_value, &capture_edge) == ESP_OK) {
            // Calculate time-of-flight: fall_time - trigger_time - trigger_to_rise_time
            uint32_t time_of_flight_ticks = capture_value - last_trigger_timestamp;

            // Convert ticks to microseconds (at 20MHz resolution, 1 tick = 0.05us)
            uint32_t time_of_flight_us = time_of_flight_ticks / (ULTRASOUND_CAPTURE_RESOLUTION_HZ / 1000000);

            // Subtract trigger-to-rise time
            if (time_of_flight_us > sensors[i].trigger_to_rise_us) {
                time_of_flight_us -= sensors[i].trigger_to_rise_us;

                // Calculate and store distance
                sensors[i].last_distance_mm = timeToDistance(time_of_flight_us);
            }
        }
    }

    // Update trigger timestamp for next measurement cycle
    // This could be improved by reading the actual timer value at trigger time
    last_trigger_timestamp += ULTRASOUND_PERIOD_TICKS;
}

uint32_t UltrasoundSensorController::getDistance(uint8_t sensor_index) const {
    // No bounds checking - intentional hard failure on bad index
    return sensors[sensor_index].last_distance_mm;
}

char UltrasoundSensorController::getPosition(uint8_t sensor_index) const {
    // No bounds checking - intentional hard failure on bad index
    return sensors[sensor_index].position;
}

uint32_t UltrasoundSensorController::timeToDistance(uint32_t time_of_flight_us) const {
    // Distance = (time * speed_of_sound) / 2
    // speed_of_sound = 343 m/s = 343000 mm/s = 343 mm/ms = 0.343 mm/us
    // For integer arithmetic: distance_mm = (time_us * 343000) / (1000000 * 2)
    // Simplified: distance_mm = (time_us * 343) / 2000
    return (time_of_flight_us * SPEED_OF_SOUND_M_PER_S) / 2000;
}
