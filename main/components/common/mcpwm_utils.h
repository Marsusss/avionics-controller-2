#ifndef MCPWM_UTILS_H
#define MCPWM_UTILS_H

#include <cstdint>

// Forward declarations for MCPWM types
typedef void* mcpwm_timer_handle_t;
typedef void* mcpwm_oper_handle_t;
typedef void* mcpwm_cmpr_handle_t;
typedef void* mcpwm_gen_handle_t;

// Single PWM output configuration
struct PWMOutputConfig {
    uint8_t gpio_pin;           // GPIO pin (0 = end of array marker)
    uint32_t pulse_width_ticks; // Initial pulse width in timer ticks
};

// Handles returned for each PWM output (for later pulse width updates)
struct PWMOutputHandles {
    mcpwm_oper_handle_t oper;
    mcpwm_cmpr_handle_t cmpr;
    mcpwm_gen_handle_t gen;
};

// Create PWM timer and outputs
// - Creates timer with specified period
// - Loops through outputs array until gpio_pin == 0
// - For each output: creates operator, comparator, generator
// - Starts timer running continuously
// - Returns timer handle, fills handles_out array with output handles
mcpwm_timer_handle_t createPWMGenerator(
    uint8_t group_id,
    uint32_t resolution_hz,
    uint32_t period_ticks,
    const PWMOutputConfig* outputs,  // Array terminated by gpio_pin == 0
    PWMOutputHandles* handles_out    // Caller-provided array for output handles
);

#endif // MCPWM_UTILS_H
