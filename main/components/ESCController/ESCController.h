#ifndef ESC_CONTROLLER_H
#define ESC_CONTROLLER_H

#include "../../config.h" // For NUM_ESCS and ESC timing constants
#include <array>
#include <cstdint>

// Forward declarations for MCPWM types
typedef void* mcpwm_timer_handle_t;
typedef void* mcpwm_oper_handle_t;
typedef void* mcpwm_cmpr_handle_t;
typedef void* mcpwm_gen_handle_t;

// Individual ESC representation
struct ESC {
    uint8_t gpio_pin; // GPIO pin number
    mcpwm_oper_handle_t oper; // MCPWM operator handle
    mcpwm_cmpr_handle_t cmpr; // MCPWM comparator handle (controls pulse width)
    mcpwm_gen_handle_t gen; // MCPWM generator handle (outputs PWM)
    uint16_t pulse_ticks; // Current pulse width in timer ticks (20000-40000)
};

class ESCController {
  public:
    // Initialize all ESCs and configure MCPWM (hardware runs continuously)
    void init();

    // Set throttle for a specific ESC (0-20000 = 0.000%-100.000%, 0.005% resolution)
    // Updates hardware on next timer zero (max 20ms latency at 50Hz)
    // NOTE: No bounds checking - will crash on invalid index (intentional)
    void setThrottle(uint8_t esc_index, uint16_t throttle);

    // Set throttle for all ESCs using an array of values
    // Array size MUST match NUM_ESCS (enforced at compile time)
    // NOTE: No bounds checking - will crash on invalid index (intentional)
    void setAllThrottle(const std::array<uint16_t, NUM_ESCS>& throttles);

    // Get current throttle for an ESC
    // NOTE: No bounds checking - will crash on invalid index (intentional)
    [[nodiscard]] uint16_t getThrottle(uint8_t esc_index) const;

  private:
    // Convert throttle (0-20000) to pulse width in timer ticks (20000-40000)
    [[nodiscard]] uint16_t throttleToTicks(uint16_t throttle) const;

    // Shared MCPWM timer for all ESCs (all run at same 50Hz frequency)
    mcpwm_timer_handle_t timer;
};

#endif // ESC_CONTROLLER_H
