#ifndef ESC_CONTROLLER_H
#define ESC_CONTROLLER_H

#include <cstdint>
#include "../../config.h"  // For NUM_ESCS and ESC timing constants

// Forward declarations for RMT types
typedef void* rmt_channel_handle_t;
typedef void* rmt_encoder_handle_t;

// Individual ESC representation
struct ESC {
    char name[4];                   // 3 chars + null terminator (e.g., "M1")
    uint8_t gpio_pin;               // GPIO pin number
    rmt_channel_handle_t channel;   // RMT channel handle
    rmt_encoder_handle_t encoder;   // Copy encoder for transmission
    uint16_t pulse_us;              // Current pulse width in microseconds
                                    // No longer volatile - scheduler-driven, not ISR
};

class ESCController {
public:
    // Initialize all ESCs and configure RMT channels (scheduler-driven, no ISR)
    void init();

    // Set throttle for a specific ESC (0-1000 = 0.0%-100.0%)
    // Updates take effect on next scheduled transmission
    // NOTE: No bounds checking - will crash on invalid index (intentional)
    void setThrottle(uint8_t esc_index, uint16_t throttle);

    // Set throttle for all ESCs using an array of values
    // Array size MUST match NUM_ESCS (enforced at compile time)
    // NOTE: No bounds checking - will crash on invalid index (intentional)
    void setAllThrottle(const uint16_t (&throttles)[NUM_ESCS]);

    // Get current throttle for an ESC
    // NOTE: No bounds checking - will crash on invalid index (intentional)
    uint16_t getThrottle(uint8_t esc_index) const;

    // Scheduler interface: transmit current pulse values to all ESCs
    // Should be called by scheduler when time >= time_of_next_required_action_us
    // Updates time_of_next_required_action_us to next cycle
    void performScheduledAction();

    // Scheduler interface: get timestamp for next required action
    uint64_t getNextActionTime() const { return time_of_next_required_action_us; }

private:
    // Convert throttle (0-1000) to pulse width in microseconds
    uint16_t throttleToPulseUs(uint16_t throttle) const;

    // Timestamp (in microseconds) when next transmission should occur
    uint64_t time_of_next_required_action_us;
};

#endif // ESC_CONTROLLER_H
