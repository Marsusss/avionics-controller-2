#include "ESCController.h"
#include "../../config.h"
#include <cassert>

#ifdef TESTING_MODE
#include "../../../mocks/mock_rmt.h"
#else
#include "driver/rmt_tx.h"
#include "driver/rmt_encoder.h"
#include "esp_timer.h"  // For esp_timer_get_time()
#endif

// ESC array - compile-time fixed size, initialized in init()
static ESC escs[NUM_ESCS];

void ESCController::init() {
    for (uint8_t i = 0; i < NUM_ESCS; i++) {
        // Initialize ESC data (name, GPIO, initial throttle)
        // Motor names: M1, M2, ..., M8 (supports up to 8 motors)
        escs[i].name[0] = 'M';
        escs[i].name[1] = '1' + i;  // '1' + 0 = '1', '1' + 1 = '2', etc.
        escs[i].name[2] = '\0';
        escs[i].gpio_pin = ESC_GPIO_PINS[i];
        escs[i].pulse_us = ESC_THROTTLE_MIN_US;
        escs[i].channel = nullptr;
        escs[i].encoder = nullptr;

        // Configure RMT TX channel for this ESC
        rmt_tx_channel_config_t tx_config = {
            .gpio_num = static_cast<gpio_num_t>(escs[i].gpio_pin),
            .clk_src = RMT_CLK_SRC_DEFAULT,
            .resolution_hz = ESC_RMT_RESOLUTION_HZ,
            .mem_block_symbols = 64,         // Memory block size (plenty for 1 symbol)
            .trans_queue_depth = 4,          // Transaction queue depth
            .flags = {
                .invert_out = 0,
                .with_dma = 0,              // No DMA needed for tiny data
                .io_loop_back = 0,
                .io_od_mode = 0
            }
        };
        rmt_new_tx_channel(&tx_config, &escs[i].channel);
        rmt_enable(escs[i].channel);

        // Create copy encoder (standard ESP-IDF encoder that copies payload bytes to RMT FIFO)
        rmt_copy_encoder_config_t copy_encoder_config = {};
        rmt_new_copy_encoder(&copy_encoder_config, &escs[i].encoder);
    }

    // Initialize scheduler timing - trigger immediately on first call
    time_of_next_required_action_us = 0;
}

void ESCController::performScheduledAction() {
    // Transmit current pulse values to all ESCs
    for (uint8_t i = 0; i < NUM_ESCS; i++) {
        // Build RMT symbol: HIGH for pulse_us, LOW for remainder of period
        rmt_symbol_word_t symbol = {
            .duration0 = escs[i].pulse_us,                  // High duration (1000-2000us)
            .level0 = 1,                                    // High level
            .duration1 = ESC_PERIOD_US - escs[i].pulse_us,  // Low duration (rest of 20ms)
            .level1 = 0                                     // Low level
        };

        // Transmit symbol once (no loop, scheduler will call us again)
        rmt_transmit_config_t transmit_config = {
            .loop_count = 0,                // 0 = transmit once (not infinite)
            .flags = {
                .eot_level = 0,
                .queue_nonblocking = 0
            }
        };

        // Copy encoder will copy symbol bytes to RMT hardware FIFO
        rmt_transmit(escs[i].channel, escs[i].encoder, &symbol, sizeof(symbol), &transmit_config);
    }

    // Update scheduler timing - add one full cycle period
    time_of_next_required_action_us += ESC_PERIOD_US;
}

void ESCController::setThrottle(uint8_t esc_index, uint16_t throttle) {
    // No bounds checking on esc_index - intentional hard failure on bad index
    // Throttle MUST be in valid range [0, 1000] - hard failure otherwise
    assert(throttle <= 1000 && "Throttle value must be <= 1000");

    // Just update the pulse width variable
    // Next scheduled transmission will use this new value
    escs[esc_index].pulse_us = throttleToPulseUs(throttle);
}

void ESCController::setAllThrottle(const uint16_t (&throttles)[NUM_ESCS]) {
    // Array size enforced at compile time by reference parameter
    // No bounds checking - intentional hard failure on bad index
    for (uint8_t i = 0; i < NUM_ESCS; i++) {
        setThrottle(i, throttles[i]);
    }
}

uint16_t ESCController::getThrottle(uint8_t esc_index) const {
    // No bounds checking - intentional hard failure on bad index
    // Convert pulse width back to throttle value
    return escs[esc_index].pulse_us - ESC_THROTTLE_MIN_US;
}

uint16_t ESCController::throttleToPulseUs(uint16_t throttle) const {
    // Map throttle (0-1000) to pulse width (ESC_THROTTLE_MIN_US to ESC_THROTTLE_MAX_US)
    // Uses parameterized values and compile-time derived constant
    return ESC_THROTTLE_MIN_US + throttle;
}
