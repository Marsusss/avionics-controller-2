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

// Last trigger timestamp (in capture timer ticks) for calculating time-of-flight
static uint32_t last_trigger_timestamp = 0;

// Capture callback for echo pin falling edge
static bool IRAM_ATTR on_echo_fall(mcpwm_cap_channel_handle_t cap_channel,
                                    const mcpwm_capture_event_data_t* edata,
                                    void* user_data) {
    HC_SR04* sensor = (HC_SR04*)user_data;

    if (edata->cap_edge == MCPWM_CAP_EDGE_NEG) {  // Falling edge
        // Calculate time-of-flight: fall_time - trigger_time - trigger_to_rise_time
        uint32_t time_of_flight_ticks = edata->cap_value - last_trigger_timestamp;

        // Convert ticks to microseconds (at 1MHz resolution, 1 tick = 1us)
        uint32_t time_of_flight_us = time_of_flight_ticks;

        // Subtract trigger-to-rise time
        if (time_of_flight_us > sensor->trigger_to_rise_us) {
            time_of_flight_us -= sensor->trigger_to_rise_us;

            // Calculate distance: (time * 343mm) / (1000us * 2)
            // Distance = (time_of_flight_us * 343) / 2000
            sensor->last_distance_mm = (time_of_flight_us * SPEED_OF_SOUND_MM_PER_1000US) / 2000;
        }
    }

    return false;  // Don't yield from ISR
}

void UltrasoundSensorController::init() {
    // Create capture timer (shared for all echo captures)
    mcpwm_capture_timer_config_t cap_timer_config = {
        .group_id = 0,
        .clk_src = MCPWM_CAPTURE_CLK_SRC_DEFAULT,
        .flags = {}
    };
    mcpwm_new_capture_timer(&cap_timer_config, &capture_timer);

    // Create trigger timer (periodic trigger for all sensors)
    mcpwm_timer_config_t timer_config = {
        .group_id = 1,  // Use different group from ESC
        .clk_src = MCPWM_TIMER_CLK_SRC_DEFAULT,
        .resolution_hz = ULTRASOUND_TIMER_RESOLUTION_HZ,
        .count_mode = MCPWM_TIMER_COUNT_MODE_UP,
        .period_ticks = ULTRASOUND_PERIOD_TICKS,
        .flags = {}
    };
    mcpwm_new_timer(&timer_config, &trigger_timer);

    // Configure each sensor
    for (uint8_t i = 0; i < NUM_ULTRASOUND_SENSORS; i++) {
        // Initialize sensor data from config
        sensors[i].trigger_pin = ULTRASOUND_TRIGGER_PINS[i];
        sensors[i].echo_pin = ULTRASOUND_ECHO_PINS[i];
        sensors[i].trigger_to_rise_us = ULTRASOUND_TRIGGER_TO_RISE_US[i];
        sensors[i].position = ULTRASOUND_POSITIONS[i];
        sensors[i].last_distance_mm = 0;

        // Create operator for trigger pulse
        mcpwm_operator_config_t oper_config = {
            .group_id = 1,  // Same group as trigger timer
            .flags = {}
        };
        mcpwm_new_operator(&oper_config, &sensors[i].trigger_oper);

        // Connect operator to trigger timer
        mcpwm_operator_connect_timer(sensors[i].trigger_oper, trigger_timer);

        // Create comparator for 10us trigger pulse
        mcpwm_cmpr_handle_t trigger_cmpr;
        mcpwm_comparator_config_t cmpr_config = {
            .flags = {}
        };
        mcpwm_new_comparator(sensors[i].trigger_oper, &cmpr_config, &trigger_cmpr);

        // Set compare value for 10us pulse width
        mcpwm_comparator_set_compare_value(trigger_cmpr, ULTRASOUND_TRIGGER_PULSE_TICKS);

        // Create generator for trigger pin
        mcpwm_generator_config_t gen_config = {
            .gen_gpio_num = sensors[i].trigger_pin,
            .flags = {}
        };
        mcpwm_new_generator(sensors[i].trigger_oper, &gen_config, &sensors[i].trigger_gen);

        // Set generator actions for trigger pulse:
        // - Set HIGH on timer empty (start of period) - this is the trigger
        // - Set LOW after 10us (on compare match)
        mcpwm_generator_set_action_on_timer_event(sensors[i].trigger_gen,
            MCPWM_GEN_TIMER_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, MCPWM_TIMER_EVENT_EMPTY, MCPWM_GEN_ACTION_HIGH));
        mcpwm_generator_set_action_on_compare_event(sensors[i].trigger_gen,
            MCPWM_GEN_COMPARE_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, trigger_cmpr, MCPWM_GEN_ACTION_LOW));

        // Create capture channel for echo pin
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

        // Register capture callback
        mcpwm_capture_event_callbacks_t cbs = {
            .on_cap = on_echo_fall
        };
        mcpwm_capture_channel_register_event_callbacks(sensors[i].cap_channel, &cbs, &sensors[i]);
    }

    // Enable and start timers
    mcpwm_capture_timer_enable(capture_timer);
    mcpwm_capture_timer_start(capture_timer);

    mcpwm_timer_enable(trigger_timer);
    mcpwm_timer_start_stop(trigger_timer, MCPWM_TIMER_START_NO_STOP);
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
    // speed_of_sound = 343 mm per 1000 us
    // Distance_mm = (time_of_flight_us * 343) / 2000
    return (time_of_flight_us * SPEED_OF_SOUND_MM_PER_1000US) / 2000;
}
