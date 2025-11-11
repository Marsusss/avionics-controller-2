#ifndef MOCK_RMT_H
#define MOCK_RMT_H

#include <cstdint>

// Mock RMT TX channel configuration
struct rmt_tx_channel_config_t {
    uint8_t gpio_pin;
    uint8_t channel;
    uint32_t resolution_hz;
};

// Configure RMT TX channel
void rmt_config_tx_channel(const rmt_tx_channel_config_t *config);

// Transmit a pulse on an RMT channel
void rmt_transmit_pulse(uint8_t channel, uint16_t pulse_width_us);

#endif // MOCK_RMT_H
