#include "ESCController.h"
#include "../../config.h"

#ifdef TESTING_MODE
#include "../../../mocks/mock_rmt.h"
#else
#include "driver/rmt_tx.h"
#include "driver/rmt_encoder.h"
#endif

// ESC array - compile-time fixed size
static ESC escs[NUM_ESCS] = {
    {"M1", 1, 0, nullptr},   // Motor 1: GPIO 1
    {"M2", 2, 0, nullptr},   // Motor 2: GPIO 2
    {"M3", 3, 0, nullptr},   // Motor 3: GPIO 3
    {"M4", 4, 0, nullptr}    // Motor 4: GPIO 4
};

void ESCController::init() {
    for (uint8_t i = 0; i < NUM_ESCS; i++) {
        // Configure RMT TX channel for this ESC
        rmt_tx_channel_config_t tx_config = {
            .gpio_num = static_cast<gpio_num_t>(escs[i].gpio_pin),
            .clk_src = RMT_CLK_SRC_DEFAULT,
            .resolution_hz = 1000000,        // 1 MHz resolution (1us per tick)
            .mem_block_symbols = 64,         // Memory block size
            .trans_queue_depth = 4,          // Transaction queue depth
            .flags = {
                .invert_out = 0,
                .with_dma = 0,
                .io_loop_back = 0,
                .io_od_mode = 0
            }
        };
        rmt_new_tx_channel(&tx_config, &escs[i].channel);
        rmt_enable(escs[i].channel);

        // Set initial throttle to 0
        escs[i].throttle = 0;
        setThrottle(i, 0);
    }
}

void ESCController::setThrottle(uint8_t esc_index, uint16_t throttle) {
    // No bounds checking - intentional hard failure on bad index
    if (throttle > 1000) throttle = 1000;

    escs[esc_index].throttle = throttle;
    uint16_t pulse_us = throttleToPulseUs(throttle);

    rmt_transmit_pulse(escs[esc_index].channel, pulse_us);
}

void ESCController::setAllThrottle(const uint16_t throttles[]) {
    for (uint8_t i = 0; i < NUM_ESCS; i++) {
        setThrottle(i, throttles[i]);
    }
}

uint16_t ESCController::getThrottle(uint8_t esc_index) const {
    // No bounds checking - intentional hard failure on bad index
    return escs[esc_index].throttle;
}

uint16_t ESCController::throttleToPulseUs(uint16_t throttle) const {
    // 50Hz ESCs: 0% = 1000us (1ms), 100% = 2000us (2ms)
    return 1000 + throttle;
}
