#include "mcpwm_utils.h"

#ifdef TESTING_MODE
#include "../../../mocks/mock_mcpwm_utils.h"
#else
#include "driver/mcpwm_prelude.h"
#endif

SquareWaveHandles createSquareWave(const SquareWaveConfig& config) {
    SquareWaveHandles handles;

    // Create timer with specified period
    mcpwm_timer_config_t timer_config = {
        .group_id = config.group_id,
        .clk_src = MCPWM_TIMER_CLK_SRC_DEFAULT,
        .resolution_hz = config.resolution_hz,
        .count_mode = MCPWM_TIMER_COUNT_MODE_UP,
        .period_ticks = config.period_ticks,
        .flags = {}
    };
    mcpwm_new_timer(&timer_config, &handles.timer);

    // Create operator for this square wave
    mcpwm_operator_config_t oper_config = {
        .group_id = config.group_id,
        .flags = {}
    };
    mcpwm_new_operator(&oper_config, &handles.oper);

    // Connect operator to timer
    mcpwm_operator_connect_timer(handles.oper, handles.timer);

    // Create comparator for pulse width control
    mcpwm_cmpr_handle_t cmpr;
    mcpwm_comparator_config_t cmpr_config = {
        .flags = {}
    };
    mcpwm_new_comparator(handles.oper, &cmpr_config, &cmpr);

    // Set compare value for pulse width
    mcpwm_comparator_set_compare_value(cmpr, config.pulse_width_ticks);

    // Create generator for output pin
    mcpwm_generator_config_t gen_config = {
        .gen_gpio_num = config.gpio_pin,
        .flags = {}
    };
    mcpwm_new_generator(handles.oper, &gen_config, &handles.gen);

    // Set generator actions:
    // - Set HIGH on timer empty (start of period)
    // - Set LOW on compare match (pulse width reached)
    mcpwm_generator_set_action_on_timer_event(handles.gen,
        MCPWM_GEN_TIMER_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, MCPWM_TIMER_EVENT_EMPTY, MCPWM_GEN_ACTION_HIGH));
    mcpwm_generator_set_action_on_compare_event(handles.gen,
        MCPWM_GEN_COMPARE_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, cmpr, MCPWM_GEN_ACTION_LOW));

    // Enable and start timer - hardware runs continuously
    mcpwm_timer_enable(handles.timer);
    mcpwm_timer_start_stop(handles.timer, MCPWM_TIMER_START_NO_STOP);

    return handles;
}
