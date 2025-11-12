#ifndef ESC_CONTROLLER_H
#define ESC_CONTROLLER_H

#include <cstdint>

// Forward declaration for RMT channel handle
typedef void* rmt_channel_handle_t;

// Individual ESC representation
struct ESC {
    char name[4];                  // 3 chars + null terminator (e.g., "M1")
    uint8_t gpio_pin;              // GPIO pin number
    uint16_t throttle;             // Current throttle: 0-1000 (0.0% to 100.0%)
    rmt_channel_handle_t channel;  // RMT channel handle
};

class ESCController {
public:
    // Initialize all ESCs and configure RMT channels
    void init();

    // Set throttle for a specific ESC (0-1000 = 0.0%-100.0%)
    // NOTE: No bounds checking - will crash on invalid index (intentional)
    void setThrottle(uint8_t esc_index, uint16_t throttle);

    // Set throttle for all ESCs using an array of values
    void setAllThrottle(const uint16_t throttles[]);

    // Get current throttle for an ESC
    // NOTE: No bounds checking - will crash on invalid index (intentional)
    uint16_t getThrottle(uint8_t esc_index) const;

private:
    // Convert throttle (0-1000) to RMT pulse duration in microseconds
    uint16_t throttleToPulseUs(uint16_t throttle) const;
};

#endif // ESC_CONTROLLER_H
