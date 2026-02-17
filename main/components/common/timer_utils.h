#ifndef TIMER_UTILS_H
#define TIMER_UTILS_H

#include <cstdint>

typedef void* TIM_HandleTypeDef_ptr;

struct PWMChannelConfig {
    uint8_t gpio_pin;
    uint32_t initial_pulse_ticks;
};

struct PWMTimerHandle {
    TIM_HandleTypeDef_ptr timer;
};

struct SynchronizedCaptureHandle {
    TIM_HandleTypeDef_ptr trigger_timer;
    TIM_HandleTypeDef_ptr capture_timer;
};

// Initialize a timer for PWM output on multiple channels
PWMTimerHandle initPWMTimer(
    uint32_t prescaler,
    uint16_t period_ticks,
    const PWMChannelConfig* channels,
    uint8_t num_channels
);

// Set the compare value (pulse width) for a specific channel (0-3)
void setPWMCompare(TIM_HandleTypeDef_ptr timer, uint8_t channel_index, uint32_t pulse_ticks);

// Read the last captured value from an input capture channel (0-3)
uint32_t readCaptureValue(TIM_HandleTypeDef_ptr timer, uint8_t channel_index);

// Initialize synchronized trigger (PWM) and capture (IC) system
// GPIO alternate function config for pins is handled separately
SynchronizedCaptureHandle initSynchronizedTriggerAndCapture(
    uint32_t trigger_prescaler,
    uint16_t trigger_period_ticks,
    uint16_t trigger_pulse_width_ticks,
    uint32_t capture_prescaler,
    uint8_t num_capture_channels,
    bool capture_falling_edge
);

// Reconfigure capture channels to a different edge polarity
void configureCaptureEdge(TIM_HandleTypeDef_ptr capture_timer, uint8_t num_channels, bool falling_edge);

// Stop capture channels, then reconfigure to specified edge and restart
void restoreCaptureEdge(TIM_HandleTypeDef_ptr capture_timer, uint8_t num_channels, bool falling_edge);

#endif // TIMER_UTILS_H
