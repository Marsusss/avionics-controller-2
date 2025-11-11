#include "mock_rmt.h"
#include "mock_events.h"
#include <string>

void rmt_config_tx_channel(const rmt_tx_channel_config_t *config) {
    mockEventsLog("rmt_config_tx_channel", {
        {"gpio_pin", std::to_string(config->gpio_pin)},
        {"channel", std::to_string(config->channel)},
        {"resolution_hz", std::to_string(config->resolution_hz)}
    }, R"({"return": 0})");
}

void rmt_transmit_pulse(uint8_t channel, uint16_t pulse_width_us) {
    mockEventsLog("rmt_transmit_pulse", {
        {"channel", std::to_string(channel)},
        {"pulse_width_us", std::to_string(pulse_width_us)}
    }, "");
}
