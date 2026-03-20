#include "ESCController.h"
#include "../../config.h"
#include "../common/mcpwm_utils.h"
#include <array>
#include <cassert>
#include <cstdint>

#ifdef TESTING_MODE
#include "../../../mocks/mock_mcpwm_utils.h"
#else
#include "driver/mcpwm_cmpr.h"
#endif

// ESC array - compile-time fixed size, initialized in init()
static std::array<ESC, NUM_ESCS> escs;

void ESCController::init() {
    // Build output configuration array for createPWMGenerator
    std::array<PWMOutputConfig, NUM_ESCS> outputs;
    std::array<PWMOutputHandles, NUM_ESCS> output_handles;

    for (uint8_t i = 0; i < NUM_ESCS; i++) {
        outputs[i].gpio_pin = ESC_GPIO_PINS[i];
        outputs[i].pulse_width_ticks = ESC_THROTTLE_MIN_TICKS; // 0% throttle
        escs[i].pulse_ticks = ESC_THROTTLE_MIN_TICKS;
    }

    // Create square wave PWM generator for all ESCs using shared utility
    timer = createSquareWavePWMGenerator(ESC_MCPWM_GROUP, ESC_TIMER_RESOLUTION_HZ, ESC_PERIOD_TICKS,
                                         outputs.data(), NUM_ESCS, output_handles.data());

    // Store comparator handles (only handle needed at runtime for setThrottle)
    for (uint8_t i = 0; i < NUM_ESCS; i++) {
        escs[i].cmpr = output_handles[i].cmpr;
    }
}

void ESCController::setThrottle(uint8_t esc_index, uint16_t throttle) {
    // No bounds checking on esc_index - intentional hard failure on bad index
    // Throttle MUST be in valid range [0, 20000] - hard failure otherwise
    assert(throttle <= ESC_THROTTLE_RANGE && "Throttle value must be <= 20000");

    // Update pulse width and comparator value
    // Takes effect on next timer zero (max 20ms latency at 50Hz update rate)
    const uint16_t new_ticks = throttleToTicks(throttle);
    if (new_ticks == escs[esc_index].pulse_ticks) {
        return;
    }
    escs[esc_index].pulse_ticks = new_ticks;
    mcpwm_comparator_set_compare_value(escs[esc_index].cmpr, new_ticks);
}

void ESCController::setAllThrottle(const std::array<uint16_t, NUM_ESCS>& throttles) {
    // Array size enforced at compile time by reference parameter
    // No bounds checking - intentional hard failure on bad index
    for (uint8_t i = 0; i < NUM_ESCS; i++) {
        setThrottle(i, throttles[i]);
    }
}

uint16_t ESCController::getThrottle(uint8_t esc_index) const {
    // No bounds checking - intentional hard failure on bad index
    // Convert pulse ticks back to throttle value
    return escs[esc_index].pulse_ticks - ESC_THROTTLE_MIN_TICKS;
}

uint16_t ESCController::throttleToTicks(uint16_t throttle) const {
    // Map throttle (0-20000) to pulse width (20000-40000 ticks)
    // 0.005% resolution at 20MHz timer frequency
    return ESC_THROTTLE_MIN_TICKS + throttle;
}
