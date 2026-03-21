#include "mcpwm_utils.h"
#include <cstdint>

#ifdef TESTING_MODE
#include "../../../mocks/mock_mcpwm.h"
#include "../../../mocks/mock_mcpwm_cap.h"
#include "../../../mocks/mock_mcpwm_sync.h"
#else
#include "driver/mcpwm_cap.h"
#include "driver/mcpwm_prelude.h"
#include "driver/mcpwm_sync.h"
#endif

mcpwm_timer_handle_t createSquareWavePWMGenerator(uint8_t group_id, uint32_t resolution_hz,
                                                  uint32_t period_ticks, const PWMOutputConfig* outputs,
                                                  uint8_t num_outputs, PWMOutputHandles* handles_out) {
    // Create timer with specified period
    mcpwm_timer_handle_t timer;
    mcpwm_timer_config_t timer_config = {.group_id = group_id,
                                         .clk_src = MCPWM_TIMER_CLK_SRC_DEFAULT,
                                         .resolution_hz = resolution_hz,
                                         .count_mode = MCPWM_TIMER_COUNT_MODE_UP,
                                         .period_ticks = period_ticks,
                                         .flags = {}};
    mcpwm_new_timer(&timer_config, &timer);

    // Loop through outputs
    for (uint8_t i = 0; i < num_outputs; i++) {
        // Create operator for this output
        mcpwm_operator_config_t oper_config = {.group_id = group_id, .flags = {}};
        mcpwm_new_operator(&oper_config, &handles_out[i].oper);

        // Connect operator to timer
        mcpwm_operator_connect_timer(handles_out[i].oper, timer);

        // Create comparator for pulse width control
        mcpwm_comparator_config_t cmpr_config = {.flags = {
                                                     .update_cmp_on_tez = true // Update on timer zero
                                                 }};
        mcpwm_new_comparator(handles_out[i].oper, &cmpr_config, &handles_out[i].cmpr);

        // Set initial pulse width
        mcpwm_comparator_set_compare_value(handles_out[i].cmpr, outputs[i].pulse_width_ticks);

        // Create generator for output pin
        mcpwm_generator_config_t gen_config = {.gen_gpio_num = outputs[i].gpio_pin, .flags = {}};
        mcpwm_new_generator(handles_out[i].oper, &gen_config, &handles_out[i].gen);

        // Set generator actions:
        // - Set HIGH on timer empty (start of period)
        // - Set LOW on compare match (pulse width reached)
        mcpwm_generator_set_action_on_timer_event(
            handles_out[i].gen, MCPWM_GEN_TIMER_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP,
                                                             MCPWM_TIMER_EVENT_EMPTY, MCPWM_GEN_ACTION_HIGH));
        mcpwm_generator_set_action_on_compare_event(
            handles_out[i].gen, MCPWM_GEN_COMPARE_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, handles_out[i].cmpr,
                                                               MCPWM_GEN_ACTION_LOW));
    }

    // Enable and start timer - hardware runs continuously
    mcpwm_timer_enable(timer);
    mcpwm_timer_start_stop(timer, MCPWM_TIMER_START_NO_STOP);

    return timer;
}

void createCaptureChannels(mcpwm_cap_timer_handle_t capture_timer, const uint8_t* gpio_pins,
                           uint8_t num_channels, uint8_t capture_prescale, bool capture_rising_edge,
                           bool capture_falling_edge, mcpwm_cap_channel_handle_t* channels_out) {
    for (uint8_t i = 0; i < num_channels; i++) {
        mcpwm_capture_channel_config_t cap_ch_config = {.gpio_num = gpio_pins[i],
                                                        .prescale = capture_prescale,
                                                        .flags = {.neg_edge = capture_falling_edge,
                                                                  .pos_edge = capture_rising_edge,
                                                                  .pull_up = false,
                                                                  .pull_down = false,
                                                                  .invert_cap_signal = false,
                                                                  .io_loop_back = false,
                                                                  .keep_io_conf_at_exit = false}};
        mcpwm_new_capture_channel(capture_timer, &cap_ch_config, &channels_out[i]);
        mcpwm_capture_channel_enable(channels_out[i]);
    }
}

void syncCaptureTimerToTrigger(mcpwm_timer_handle_t trigger_timer, mcpwm_cap_timer_handle_t capture_timer,
                               mcpwm_sync_handle_t* sync_source_out) {
    // Create sync source from trigger timer
    mcpwm_timer_sync_src_config_t sync_config = {.timer_event = MCPWM_TIMER_EVENT_EMPTY, .flags = {}};
    mcpwm_new_timer_sync_src(trigger_timer, &sync_config, sync_source_out);

    // Synchronize capture timer to trigger timer
    mcpwm_capture_timer_sync_phase_config_t cap_sync_config = {
        .sync_src = *sync_source_out, .count_value = 0, .direction = MCPWM_TIMER_DIRECTION_UP};
    mcpwm_capture_timer_set_phase_on_sync(capture_timer, &cap_sync_config);
}

void createSynchronizedTriggerAndCapture(uint8_t group_id, uint32_t resolution_hz, uint32_t period_ticks,
                                         uint8_t trigger_pin, uint32_t trigger_pulse_width_ticks,
                                         const uint8_t* capture_pins, uint8_t num_capture_channels,
                                         uint8_t capture_prescale, bool capture_rising_edge,
                                         bool capture_falling_edge, SynchronizedCaptureHandles* handles_out,
                                         mcpwm_cap_channel_handle_t* capture_channels_out) {
    // Create capture timer
    mcpwm_capture_timer_config_t cap_timer_config = {
        .group_id = group_id, .clk_src = MCPWM_CAPTURE_CLK_SRC_DEFAULT, .flags = {}};
    mcpwm_new_capture_timer(&cap_timer_config, &handles_out->capture_timer);

    // Create trigger pulse generator
    const PWMOutputConfig trigger_output = {trigger_pin, trigger_pulse_width_ticks};
    PWMOutputHandles trigger_handles;
    handles_out->trigger_timer = createSquareWavePWMGenerator(group_id, resolution_hz, period_ticks,
                                                              &trigger_output, 1, &trigger_handles);
    handles_out->trigger_oper = trigger_handles.oper;
    handles_out->trigger_gen = trigger_handles.gen;

    // Sync capture timer to trigger timer
    syncCaptureTimerToTrigger(handles_out->trigger_timer, handles_out->capture_timer,
                              &handles_out->sync_source);

    // Create capture channels
    createCaptureChannels(handles_out->capture_timer, capture_pins, num_capture_channels, capture_prescale,
                          capture_rising_edge, capture_falling_edge, capture_channels_out);

    // Enable and start capture timer
    mcpwm_capture_timer_enable(handles_out->capture_timer);
    mcpwm_capture_timer_start(handles_out->capture_timer);
}
