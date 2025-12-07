#ifndef MCPWM_UTILS_H
#define MCPWM_UTILS_H

#include <cstdint>

// Forward declarations for MCPWM types
typedef void* mcpwm_timer_handle_t;
typedef void* mcpwm_oper_handle_t;
typedef void* mcpwm_gen_handle_t;

// Parameters for creating a periodic square wave using MCPWM
struct SquareWaveConfig {
    uint8_t group_id;           // MCPWM group (0 or 1)
    uint32_t resolution_hz;     // Timer resolution (e.g., 20MHz)
    uint32_t period_ticks;      // Period in timer ticks
    uint32_t pulse_width_ticks; // Pulse high duration in timer ticks
    uint8_t gpio_pin;           // Output GPIO pin
};

// Output handles from square wave creation
struct SquareWaveHandles {
    mcpwm_timer_handle_t timer;
    mcpwm_oper_handle_t oper;
    mcpwm_gen_handle_t gen;
};

// Create a periodic square wave output using MCPWM
// - Creates timer, operator, comparator, and generator
// - Configures actions: HIGH on timer empty, LOW on compare match
// - Starts timer running continuously
// Returns handles for later use/modification
SquareWaveHandles createSquareWave(const SquareWaveConfig& config);

#endif // MCPWM_UTILS_H
