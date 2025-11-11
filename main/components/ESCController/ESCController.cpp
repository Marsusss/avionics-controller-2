#include "ESCController.h"
#include "../../config.h"

#ifdef TESTING_MODE
#include "../../../mocks/mock_rmt.h"
#else
#include "driver/rmt_tx.h"
#endif

// ESC array - compile-time fixed size
static ESC escs[NUM_ESCS] = {
    {"M1", 1, 0, 0},   // Motor 1: GPIO 1, RMT channel 0
    {"M2", 2, 1, 0},   // Motor 2: GPIO 2, RMT channel 1
    {"M3", 3, 2, 0},   // Motor 3: GPIO 3, RMT channel 2
    {"M4", 4, 3, 0}    // Motor 4: GPIO 4, RMT channel 3
};

void ESCController::init() {
    for (uint8_t i = 0; i < NUM_ESCS; i++) {
        // Configure RMT TX channel for this ESC
        rmt_tx_channel_config_t config = {
            escs[i].gpio_pin,
            escs[i].rmt_channel,
            1000000  // 1 MHz resolution (1us per tick)
        };
        rmt_config_tx_channel(&config);

        // Set initial throttle to 0
        escs[i].throttle = 0;
        setThrottle(i, 0);
    }
}

void ESCController::setThrottle(uint8_t esc_index, uint16_t throttle) {
    if (esc_index >= NUM_ESCS) return;
    if (throttle > 1000) throttle = 1000;

    escs[esc_index].throttle = throttle;
    uint16_t pulse_us = throttleToPulseUs(throttle);

    rmt_transmit_pulse(escs[esc_index].rmt_channel, pulse_us);
}

void ESCController::setAllThrottle(uint16_t throttle) {
    for (uint8_t i = 0; i < NUM_ESCS; i++) {
        setThrottle(i, throttle);
    }
}

uint16_t ESCController::getThrottle(uint8_t esc_index) const {
    if (esc_index >= NUM_ESCS) return 0;
    return escs[esc_index].throttle;
}

uint16_t ESCController::throttleToPulseUs(uint16_t throttle) const {
    // 0 = 1000us (1ms), 1000 = 2000us (2ms)
    return 1000 + throttle;
}
