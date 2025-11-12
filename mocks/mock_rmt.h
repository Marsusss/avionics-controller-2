#ifndef MOCK_RMT_H
#define MOCK_RMT_H

#include <cstdint>

// Mock ESP-IDF types
typedef int gpio_num_t;
typedef void* rmt_channel_handle_t;

enum {
    RMT_CLK_SRC_DEFAULT = 0
};

// Mock RMT TX channel configuration flags
struct rmt_tx_channel_config_flags_t {
    uint32_t invert_out : 1;
    uint32_t with_dma : 1;
    uint32_t io_loop_back : 1;
    uint32_t io_od_mode : 1;
};

// Mock RMT TX channel configuration
struct rmt_tx_channel_config_t {
    gpio_num_t gpio_num;
    uint32_t clk_src;
    uint32_t resolution_hz;
    size_t mem_block_symbols;
    size_t trans_queue_depth;
    rmt_tx_channel_config_flags_t flags;
};

// Create a new RMT TX channel
int rmt_new_tx_channel(const rmt_tx_channel_config_t *config, rmt_channel_handle_t *ret_chan);

// Enable an RMT channel
int rmt_enable(rmt_channel_handle_t channel);

// Transmit a pulse on an RMT channel
void rmt_transmit_pulse(rmt_channel_handle_t channel, uint16_t pulse_width_us);

#endif // MOCK_RMT_H
