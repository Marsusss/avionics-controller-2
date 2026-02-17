#include "ESCController.h"
#include "../common/timer_utils.h"
#include "../../config.h"
#include <cassert>

static ESC escs[NUM_ESCS];

void ESCController::init() {
    PWMChannelConfig channels[NUM_ESCS];
    for (uint8_t i = 0; i < NUM_ESCS; i++) {
        channels[i].gpio_pin = ESC_GPIO_PINS[i];
        channels[i].initial_pulse_ticks = ESC_THROTTLE_MIN_TICKS;
        escs[i].gpio_pin = ESC_GPIO_PINS[i];
        escs[i].channel_index = i;
        escs[i].pulse_ticks = ESC_THROTTLE_MIN_TICKS;
    }

    PWMTimerHandle handle = initPWMTimer(
        ESC_TIMER_PRESCALER,
        ESC_PERIOD_TICKS,
        channels,
        NUM_ESCS
    );
    timer = handle.timer;
}

void ESCController::setThrottle(uint8_t esc_index, uint16_t throttle) {
    assert(throttle <= ESC_THROTTLE_RANGE && "Throttle value must be <= ESC_THROTTLE_RANGE");
    escs[esc_index].pulse_ticks = throttleToTicks(throttle);
    setPWMCompare(timer, escs[esc_index].channel_index, escs[esc_index].pulse_ticks);
}

void ESCController::setAllThrottle(const uint16_t (&throttles)[NUM_ESCS]) {
    for (uint8_t i = 0; i < NUM_ESCS; i++) {
        setThrottle(i, throttles[i]);
    }
}

uint16_t ESCController::getThrottle(uint8_t esc_index) const {
    return escs[esc_index].pulse_ticks - ESC_THROTTLE_MIN_TICKS;
}

uint16_t ESCController::throttleToTicks(uint16_t throttle) const {
    return ESC_THROTTLE_MIN_TICKS + throttle;
}
