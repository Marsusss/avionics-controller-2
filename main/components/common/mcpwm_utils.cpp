#include "mcpwm_utils.h"

#ifdef TESTING_MODE
#include "../../../mocks/mock_mcpwm_utils.h"
#else
#include "driver/mcpwm_prelude.h"
#endif

mcpwm_timer_handle_t createSquareWavePWMGenerator(
    uint8_t group_id,
    uint32_t resolution_hz,
    uint32_t period_ticks,
    const PWMOutputConfig* outputs,
    uint8_t num_outputs,
    PWMOutputHandles* handles_out
) {
    // Create timer with specified period
    mcpwm_timer_handle_t timer;
    mcpwm_timer_config_t timer_config = {
        .group_id = group_id,
        .clk_src = MCPWM_TIMER_CLK_SRC_DEFAULT,
        .resolution_hz = resolution_hz,
        .count_mode = MCPWM_TIMER_COUNT_MODE_UP,
        .period_ticks = period_ticks,
        .flags = {}
    };
    mcpwm_new_timer(&timer_config, &timer);

    // Loop through outputs
    for (uint8_t i = 0; i < num_outputs; i++) {
        // Create operator for this output
        mcpwm_operator_config_t oper_config = {
            .group_id = group_id,
            .flags = {}
        };
        mcpwm_new_operator(&oper_config, &handles_out[i].oper);

        // Connect operator to timer
        mcpwm_operator_connect_timer(handles_out[i].oper, timer);

        // Create comparator for pulse width control
        mcpwm_comparator_config_t cmpr_config = {
            .flags = {
                .update_cmp_on_tez = true  // Update on timer zero
            }
        };
        mcpwm_new_comparator(handles_out[i].oper, &cmpr_config, &handles_out[i].cmpr);

        // Set initial pulse width
        mcpwm_comparator_set_compare_value(handles_out[i].cmpr, outputs[i].pulse_width_ticks);

        // Create generator for output pin
        mcpwm_generator_config_t gen_config = {
            .gen_gpio_num = outputs[i].gpio_pin,
            .flags = {}
        };
        mcpwm_new_generator(handles_out[i].oper, &gen_config, &handles_out[i].gen);

        // Set generator actions:
        // - Set HIGH on timer empty (start of period)
        // - Set LOW on compare match (pulse width reached)
        mcpwm_generator_set_action_on_timer_event(handles_out[i].gen,
            MCPWM_GEN_TIMER_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, MCPWM_TIMER_EVENT_EMPTY, MCPWM_GEN_ACTION_HIGH));
        mcpwm_generator_set_action_on_compare_event(handles_out[i].gen,
            MCPWM_GEN_COMPARE_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, handles_out[i].cmpr, MCPWM_GEN_ACTION_LOW));
    }

    // Enable and start timer - hardware runs continuously
    mcpwm_timer_enable(timer);
    mcpwm_timer_start_stop(timer, MCPWM_TIMER_START_NO_STOP);

    return timer;
}
