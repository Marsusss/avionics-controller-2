#include "mock_rmt.h"
#include "mock_events.h"
#include <string>

// Counter for creating unique channel handles
static int channel_counter = 0;

int rmt_new_tx_channel(const rmt_tx_channel_config_t *config, rmt_channel_handle_t *ret_chan) {
    // Create a unique channel handle
    *ret_chan = reinterpret_cast<void*>(++channel_counter);

    mockEventsLog("rmt_new_tx_channel", {
        {"gpio_num", std::to_string(config->gpio_num)},
        {"clk_src", std::to_string(config->clk_src)},
        {"resolution_hz", std::to_string(config->resolution_hz)},
        {"mem_block_symbols", std::to_string(config->mem_block_symbols)},
        {"trans_queue_depth", std::to_string(config->trans_queue_depth)},
        {"invert_out", std::to_string(config->flags.invert_out)},
        {"with_dma", std::to_string(config->flags.with_dma)}
    }, R"({"return": 0})");

    return 0;  // ESP_OK
}

int rmt_enable(rmt_channel_handle_t channel) {
    mockEventsLog("rmt_enable", {
        {"channel", std::to_string(reinterpret_cast<intptr_t>(channel))}
    }, R"({"return": 0})");

    return 0;  // ESP_OK
}

void rmt_transmit_pulse(rmt_channel_handle_t channel, uint16_t pulse_width_us) {
    mockEventsLog("rmt_transmit_pulse", {
        {"channel", std::to_string(reinterpret_cast<intptr_t>(channel))},
        {"pulse_width_us", std::to_string(pulse_width_us)}
    }, "");
}
