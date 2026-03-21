#ifndef MCPWM_UTILS_H
#define MCPWM_UTILS_H

#include <cstdint>

// Forward declarations for MCPWM types
typedef void* mcpwm_timer_handle_t;
typedef void* mcpwm_oper_handle_t;
typedef void* mcpwm_cmpr_handle_t;
typedef void* mcpwm_gen_handle_t;
typedef void* mcpwm_cap_timer_handle_t;
typedef void* mcpwm_cap_channel_handle_t;
typedef void* mcpwm_sync_handle_t;

// Single PWM output configuration
struct PWMOutputConfig {
    uint8_t gpio_pin;
    uint32_t pulse_width_ticks;
};

// Handles returned for each PWM output
struct PWMOutputHandles {
    mcpwm_oper_handle_t oper;
    mcpwm_cmpr_handle_t cmpr;
    mcpwm_gen_handle_t gen;
};

// Handles for synchronized trigger and capture system
struct SynchronizedCaptureHandles {
    mcpwm_timer_handle_t trigger_timer;
    mcpwm_oper_handle_t trigger_oper;
    mcpwm_gen_handle_t trigger_gen;
    mcpwm_cap_timer_handle_t capture_timer;
    mcpwm_sync_handle_t sync_source;
};

mcpwm_timer_handle_t createSquareWavePWMGenerator(uint8_t group_id, uint32_t resolution_hz,
                                                  uint32_t period_ticks, const PWMOutputConfig* outputs,
                                                  uint8_t num_outputs, PWMOutputHandles* handles_out);

void createCaptureChannels(mcpwm_cap_timer_handle_t capture_timer, const uint8_t* gpio_pins,
                           uint8_t num_channels, uint8_t capture_prescale, bool capture_rising_edge,
                           bool capture_falling_edge, mcpwm_cap_channel_handle_t* channels_out);

void syncCaptureTimerToTrigger(mcpwm_timer_handle_t trigger_timer, mcpwm_cap_timer_handle_t capture_timer,
                               mcpwm_sync_handle_t* sync_source_out);

void createSynchronizedTriggerAndCapture(uint8_t group_id, uint32_t resolution_hz, uint32_t period_ticks,
                                         uint8_t trigger_pin, uint32_t trigger_pulse_width_ticks,
                                         const uint8_t* capture_pins, uint8_t num_capture_channels,
                                         uint8_t capture_prescale, bool capture_rising_edge,
                                         bool capture_falling_edge, SynchronizedCaptureHandles* handles_out,
                                         mcpwm_cap_channel_handle_t* capture_channels_out);

#endif // MCPWM_UTILS_H
