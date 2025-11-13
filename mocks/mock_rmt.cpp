#include "mock_rmt.h"
#include "mock_events.h"
#include <string>

// Counter for creating unique handles
static int handle_counter = 0;

int rmt_new_tx_channel(const rmt_tx_channel_config_t *config, rmt_channel_handle_t *ret_chan) {
    // Create a unique channel handle
    *ret_chan = reinterpret_cast<void*>(static_cast<intptr_t>(++handle_counter));

    mockEventsLog("rmt_new_tx_channel", {
        {"gpio_num", std::to_string(config->gpio_num)},
        {"clk_src", std::to_string(config->clk_src)},
        {"resolution_hz", std::to_string(config->resolution_hz)},
        {"mem_block_symbols", std::to_string(config->mem_block_symbols)},
        {"trans_queue_depth", std::to_string(config->trans_queue_depth)},
        {"invert_out", std::to_string(config->flags.invert_out)},
        {"with_dma", std::to_string(config->flags.with_dma)}
    }, R"({"return": 0})");

    return ESP_OK;
}

int rmt_enable(rmt_channel_handle_t channel) {
    mockEventsLog("rmt_enable", {
        {"channel", std::to_string(reinterpret_cast<intptr_t>(channel))}
    }, R"({"return": 0})");

    return ESP_OK;
}

int create_throttle_encoder(volatile uint16_t *pulse_ptr, rmt_encoder_handle_t *ret_encoder) {
    // Create a unique encoder handle (simplified - just store the pointer value)
    *ret_encoder = reinterpret_cast<void*>(static_cast<intptr_t>(++handle_counter));

    mockEventsLog("create_throttle_encoder", {
        {"pulse_ptr", std::to_string(reinterpret_cast<intptr_t>(pulse_ptr))},
        {"encoder_handle", std::to_string(reinterpret_cast<intptr_t>(*ret_encoder))}
    }, R"({"return": 0})");

    return ESP_OK;
}

int rmt_transmit(rmt_channel_handle_t channel, rmt_encoder_handle_t encoder,
                 const void *payload, size_t payload_size, const rmt_transmit_config_t *config) {
    mockEventsLog("rmt_transmit", {
        {"channel", std::to_string(reinterpret_cast<intptr_t>(channel))},
        {"encoder", std::to_string(reinterpret_cast<intptr_t>(encoder))},
        {"loop_count", std::to_string(config->loop_count)},
        {"eot_level", std::to_string(config->flags.eot_level)}
    }, R"({"return": 0})");

    return ESP_OK;
}
