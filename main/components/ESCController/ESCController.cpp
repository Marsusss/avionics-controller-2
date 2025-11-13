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
    {"M1", 1, nullptr, nullptr, 1000},   // Motor 1: GPIO 1, initial 0% throttle
    {"M2", 2, nullptr, nullptr, 1000},   // Motor 2: GPIO 2, initial 0% throttle
    {"M3", 3, nullptr, nullptr, 1000},   // Motor 3: GPIO 3, initial 0% throttle
    {"M4", 4, nullptr, nullptr, 1000}    // Motor 4: GPIO 4, initial 0% throttle
};

#ifndef TESTING_MODE
// Custom encoder that reads from volatile variable
// This is called by RMT ISR every 20ms to generate fresh pulse data
typedef struct {
    rmt_encoder_t base;                   // Base encoder (required)
    volatile uint16_t *pulse_width_ptr;   // Pointer to pulse width variable
} throttle_encoder_t;

// Encoder callback - called by ISR each transmission cycle
static size_t IRAM_ATTR encode_throttle(rmt_encoder_t *encoder,
                                        rmt_channel_handle_t channel,
                                        const void *primary_data,
                                        size_t data_size,
                                        rmt_encode_state_t *state) {
    throttle_encoder_t *throttle_enc = __containerof(encoder, throttle_encoder_t, base);

    // Read CURRENT pulse width from volatile variable (happens in ISR!)
    // This is where the "magic" happens - fresh value every 20ms
    uint16_t pulse_us = *throttle_enc->pulse_width_ptr;

    // Create RMT symbol: HIGH for pulse_us, LOW for remainder of 20ms
    rmt_symbol_word_t symbol = {
        .duration0 = pulse_us,           // High duration (1000-2000us)
        .level0 = 1,                     // High level
        .duration1 = 20000 - pulse_us,   // Low duration (rest of 20ms period)
        .level1 = 0                      // Low level
    };

    // Write symbol to RMT hardware FIFO
    rmt_encode_copy_bytes(encoder, channel, &symbol, sizeof(symbol));

    // Tell RMT to call us again for next cycle (infinite loop!)
    *state = RMT_ENCODING_RESET;

    return sizeof(symbol);
}

// Reset callback (required but simple)
static esp_err_t encoder_reset(rmt_encoder_t *encoder) {
    return ESP_OK;
}

// Delete callback (required for cleanup)
static esp_err_t encoder_del(rmt_encoder_t *encoder) {
    throttle_encoder_t *throttle_enc = __containerof(encoder, throttle_encoder_t, base);
    free(throttle_enc);
    return ESP_OK;
}

// Factory function to create throttle encoder
static esp_err_t create_throttle_encoder(volatile uint16_t *pulse_ptr,
                                         rmt_encoder_handle_t *ret_encoder) {
    throttle_encoder_t *encoder = (throttle_encoder_t*)calloc(1, sizeof(throttle_encoder_t));
    if (!encoder) return ESP_ERR_NO_MEM;

    encoder->base.encode = encode_throttle;
    encoder->base.del = encoder_del;
    encoder->base.reset = encoder_reset;
    encoder->pulse_width_ptr = pulse_ptr;

    *ret_encoder = &encoder->base;
    return ESP_OK;
}
#endif

void ESCController::init() {
    for (uint8_t i = 0; i < NUM_ESCS; i++) {
        // Configure RMT TX channel for this ESC
        rmt_tx_channel_config_t tx_config = {
            .gpio_num = static_cast<gpio_num_t>(escs[i].gpio_pin),
            .clk_src = RMT_CLK_SRC_DEFAULT,
            .resolution_hz = 1000000,        // 1 MHz resolution (1us per tick)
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

        // Create custom encoder that reads from pulse_us variable
        create_throttle_encoder(&escs[i].pulse_us, &escs[i].encoder);

        // Start infinite transmission - this runs FOREVER at 50Hz!
        // ISR will call our encoder every 20ms to get fresh pulse width
        rmt_transmit_config_t transmit_config = {
            .loop_count = -1,               // -1 = infinite loop
            .flags = {
                .eot_level = 0,
                .queue_nonblocking = 0
            }
        };

        // This call starts transmission - no need to call again!
        // Updates happen by changing escs[i].pulse_us
        rmt_transmit(escs[i].channel, escs[i].encoder, nullptr, 0, &transmit_config);
    }
}

void ESCController::setThrottle(uint8_t esc_index, uint16_t throttle) {
    // No bounds checking - intentional hard failure on bad index
    if (throttle > 1000) throttle = 1000;

    // Just update the volatile variable!
    // Next ISR call (within 20ms) will use this new value
    // No rmt_transmit() needed - already running infinitely
    escs[esc_index].pulse_us = throttleToPulseUs(throttle);
}

void ESCController::setAllThrottle(const uint16_t throttles[]) {
    for (uint8_t i = 0; i < NUM_ESCS; i++) {
        setThrottle(i, throttles[i]);
    }
}

uint16_t ESCController::getThrottle(uint8_t esc_index) const {
    // No bounds checking - intentional hard failure on bad index
    // Convert pulse width back to throttle value
    return escs[esc_index].pulse_us - 1000;
}

uint16_t ESCController::throttleToPulseUs(uint16_t throttle) const {
    // 50Hz ESCs: 0% = 1000us (1ms), 100% = 2000us (2ms)
    return 1000 + throttle;
}
