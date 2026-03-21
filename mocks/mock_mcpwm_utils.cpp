#include "mock_mcpwm_utils.h"
#include "mock_events.h"
#include "mock_utils.h"
#include <sstream>

mcpwm_timer_handle_t createSquareWavePWMGenerator(uint8_t group_id, uint32_t resolution_hz,
                                                  uint32_t period_ticks, const PWMOutputConfig* outputs,
                                                  uint8_t num_outputs, PWMOutputHandles* handles_out) {
    std::ostringstream input;
    input << "{\"group_id\": " << static_cast<int>(group_id) << ", \"resolution_hz\": " << resolution_hz
          << ", \"period_ticks\": " << period_ticks << ", \"num_outputs\": " << static_cast<int>(num_outputs)
          << ", \"outputs\": [";

    for (uint8_t i = 0; i < num_outputs; i++) {
        if (i > 0)
            input << ", ";
        input << "{\"gpio_pin\": " << static_cast<int>(outputs[i].gpio_pin)
              << ", \"pulse_width_ticks\": " << outputs[i].pulse_width_ticks << "}";
    }
    input << "]}";

    mcpwm_timer_handle_t timer = createMockHandle();

    for (uint8_t i = 0; i < num_outputs; i++) {
        handles_out[i].oper = createMockHandle();
        handles_out[i].cmpr = createMockHandle();
        handles_out[i].gen = createMockHandle();
    }

    std::ostringstream output;
    output << "{\"timer\": " << (intptr_t)timer << "}";

    mockEventsLog("createSquareWavePWMGenerator", input.str(), output.str());
    return timer;
}

void createCaptureChannels(mcpwm_cap_timer_handle_t capture_timer, const uint8_t* gpio_pins,
                           uint8_t num_channels, uint8_t capture_prescale, bool capture_rising_edge,
                           bool capture_falling_edge, mcpwm_cap_channel_handle_t* channels_out) {
    std::ostringstream input;
    input << "{\"capture_timer\": " << (intptr_t)capture_timer
          << ", \"num_channels\": " << static_cast<int>(num_channels)
          << ", \"capture_prescale\": " << static_cast<int>(capture_prescale)
          << ", \"capture_rising_edge\": " << (capture_rising_edge ? "true" : "false")
          << ", \"capture_falling_edge\": " << (capture_falling_edge ? "true" : "false")
          << ", \"gpio_pins\": [";

    for (uint8_t i = 0; i < num_channels; i++) {
        if (i > 0)
            input << ", ";
        input << static_cast<int>(gpio_pins[i]);
    }
    input << "]}";

    for (uint8_t i = 0; i < num_channels; i++) {
        channels_out[i] = createMockHandle();
    }

    mockEventsLog("createCaptureChannels", input.str());
}

void syncCaptureTimerToTrigger(mcpwm_timer_handle_t trigger_timer, mcpwm_cap_timer_handle_t capture_timer,
                               mcpwm_sync_handle_t* sync_source_out) {
    std::ostringstream input;
    input << "{\"trigger_timer\": " << (intptr_t)trigger_timer
          << ", \"capture_timer\": " << (intptr_t)capture_timer << "}";

    *sync_source_out = createMockHandle();

    std::ostringstream output;
    output << "{\"sync_source\": " << (intptr_t)*sync_source_out << "}";

    mockEventsLog("syncCaptureTimerToTrigger", input.str(), output.str());
}

void createSynchronizedTriggerAndCapture(uint8_t group_id, uint32_t resolution_hz, uint32_t period_ticks,
                                         uint8_t trigger_pin, uint32_t trigger_pulse_width_ticks,
                                         const uint8_t* capture_pins, uint8_t num_capture_channels,
                                         uint8_t capture_prescale, bool capture_rising_edge,
                                         bool capture_falling_edge, SynchronizedCaptureHandles* handles_out,
                                         mcpwm_cap_channel_handle_t* capture_channels_out) {
    std::ostringstream input;
    input << "{\"group_id\": " << static_cast<int>(group_id) << ", \"resolution_hz\": " << resolution_hz
          << ", \"period_ticks\": " << period_ticks << ", \"trigger_pin\": " << static_cast<int>(trigger_pin)
          << ", \"trigger_pulse_width_ticks\": " << trigger_pulse_width_ticks
          << ", \"num_capture_channels\": " << static_cast<int>(num_capture_channels)
          << ", \"capture_prescale\": " << static_cast<int>(capture_prescale)
          << ", \"capture_rising_edge\": " << (capture_rising_edge ? "true" : "false")
          << ", \"capture_falling_edge\": " << (capture_falling_edge ? "true" : "false")
          << ", \"capture_pins\": [";

    for (uint8_t i = 0; i < num_capture_channels; i++) {
        if (i > 0)
            input << ", ";
        input << static_cast<int>(capture_pins[i]);
    }
    input << "]}";

    handles_out->trigger_timer = createMockHandle();
    handles_out->trigger_oper = createMockHandle();
    handles_out->trigger_gen = createMockHandle();
    handles_out->capture_timer = createMockHandle();
    handles_out->sync_source = createMockHandle();

    for (uint8_t i = 0; i < num_capture_channels; i++) {
        capture_channels_out[i] = createMockHandle();
    }

    mockEventsLog("createSynchronizedTriggerAndCapture", input.str());
}

int mcpwm_comparator_set_compare_value(mcpwm_cmpr_handle_t cmpr, uint32_t cmp_value) {
    std::ostringstream input;
    input << "{\"cmpr\": " << (intptr_t)cmpr << ", \"cmp_value\": " << cmp_value << "}";

    mockEventsLog("mcpwm_comparator_set_compare_value", input.str());
    return ESP_OK;
}
