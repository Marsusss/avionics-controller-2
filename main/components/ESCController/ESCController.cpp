#include "ESCController.h"
#include "../../config.h"
#include <cassert>

#ifdef TESTING_MODE
#include "../../../mocks/mock_mcpwm.h"
#else
#include "driver/mcpwm_prelude.h"
#endif

// ESC array - compile-time fixed size, initialized in init()
static ESC escs[NUM_ESCS];

void ESCController::init() {
    // Create shared timer for all ESCs
    // UP-DOWN counting: 0→200000→0 = 400000 ticks = 20ms period at 20MHz
    // Allows 100Hz update rate (updates at both TEZ and TEP)
    mcpwm_timer_config_t timer_config = {
        .group_id = 0,
        .clk_src = MCPWM_TIMER_CLK_SRC_DEFAULT,
        .resolution_hz = ESC_TIMER_RESOLUTION_HZ,   // 20MHz (0.05us per tick)
        .count_mode = MCPWM_TIMER_COUNT_MODE_UP_DOWN,
        .period_ticks = ESC_PERIOD_TICKS / 2,       // 200000 ticks (half period for UP-DOWN)
        .flags = {}
    };
    mcpwm_new_timer(&timer_config, &timer);

    // Configure each ESC with its own operator, comparator, and generator
    for (uint8_t i = 0; i < NUM_ESCS; i++) {
        // Initialize ESC data
        escs[i].gpio_pin = ESC_GPIO_PINS[i];
        escs[i].pulse_ticks = ESC_THROTTLE_MIN_TICKS;  // 0% throttle = 20000 ticks

        // Create operator for this ESC
        mcpwm_operator_config_t oper_config = {
            .group_id = 0,  // Same group as timer
            .flags = {}
        };
        mcpwm_new_operator(&oper_config, &escs[i].oper);

        // Connect operator to timer
        mcpwm_operator_connect_timer(escs[i].oper, timer);

        // Create comparator for pulse width control
        // Update on both timer zero (TEZ) and timer peak (TEP) for 100Hz update rate
        mcpwm_comparator_config_t cmpr_config = {
            .flags = {
                .update_cmp_on_tez = true,  // Update on timer zero (bottom of count)
                .update_cmp_on_tep = true   // Update on timer peak (top of count)
            }
        };
        mcpwm_new_comparator(escs[i].oper, &cmpr_config, &escs[i].cmpr);

        // Set initial compare value (0% throttle = 20000 ticks)
        mcpwm_comparator_set_compare_value(escs[i].cmpr, ESC_THROTTLE_MIN_TICKS);

        // Create generator attached to this operator
        mcpwm_generator_config_t gen_config = {
            .gen_gpio_num = escs[i].gpio_pin,
            .flags = {}
        };
        mcpwm_new_generator(escs[i].oper, &gen_config, &escs[i].gen);

        // Set generator actions:
        // - Set HIGH on timer empty (start of period)
        // - Set LOW on compare match (pulse width reached)
        mcpwm_generator_set_action_on_timer_event(escs[i].gen,
            MCPWM_GEN_TIMER_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, MCPWM_TIMER_EVENT_EMPTY, MCPWM_GEN_ACTION_HIGH));
        mcpwm_generator_set_action_on_compare_event(escs[i].gen,
            MCPWM_GEN_COMPARE_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, escs[i].cmpr, MCPWM_GEN_ACTION_LOW));
    }

    // Enable and start timer - hardware now runs continuously!
    mcpwm_timer_enable(timer);
    mcpwm_timer_start_stop(timer, MCPWM_TIMER_START_NO_STOP);
}

void ESCController::setThrottle(uint8_t esc_index, uint32_t throttle) {
    // No bounds checking on esc_index - intentional hard failure on bad index
    // Throttle MUST be in valid range [0, 20000] - hard failure otherwise
    assert(throttle <= ESC_THROTTLE_RANGE && "Throttle value must be <= 20000");

    // Update pulse width and comparator value
    // Takes effect on next timer zero/peak (max 10ms latency at 100Hz update rate)
    escs[esc_index].pulse_ticks = throttleToTicks(throttle);
    mcpwm_comparator_set_compare_value(escs[esc_index].cmpr, escs[esc_index].pulse_ticks);
}

void ESCController::setAllThrottle(const uint32_t (&throttles)[NUM_ESCS]) {
    // Array size enforced at compile time by reference parameter
    // No bounds checking - intentional hard failure on bad index
    for (uint8_t i = 0; i < NUM_ESCS; i++) {
        setThrottle(i, throttles[i]);
    }
}

uint32_t ESCController::getThrottle(uint8_t esc_index) const {
    // No bounds checking - intentional hard failure on bad index
    // Convert pulse ticks back to throttle value
    return escs[esc_index].pulse_ticks - ESC_THROTTLE_MIN_TICKS;
}

uint32_t ESCController::throttleToTicks(uint32_t throttle) const {
    // Map throttle (0-20000) to pulse width (20000-40000 ticks)
    // 0.005% resolution at 20MHz timer frequency
    return ESC_THROTTLE_MIN_TICKS + throttle;
}
