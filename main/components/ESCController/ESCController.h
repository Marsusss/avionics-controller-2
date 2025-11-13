#ifndef ESC_CONTROLLER_H
#define ESC_CONTROLLER_H

#include <cstdint>

// Forward declarations for RMT types
typedef void* rmt_channel_handle_t;
typedef void* rmt_encoder_handle_t;

// Individual ESC representation
struct ESC {
    char name[4];                   // 3 chars + null terminator (e.g., "M1")
    uint8_t gpio_pin;               // GPIO pin number
    rmt_channel_handle_t channel;   // RMT channel handle
    rmt_encoder_handle_t encoder;   // Custom throttle encoder
    volatile uint16_t pulse_us;     // Current pulse width in microseconds (1000-2000)
};

class ESCController {
public:
    // Initialize all ESCs - starts infinite transmission at 50Hz
    void init();

    // Set throttle for a specific ESC (0-1000 = 0.0%-100.0%)
    // Updates take effect on NEXT transmission (within 20ms)
    // NOTE: No bounds checking - will crash on invalid index (intentional)
    void setThrottle(uint8_t esc_index, uint16_t throttle);

    // Set throttle for all ESCs using an array of values
    void setAllThrottle(const uint16_t throttles[]);

    // Get current throttle for an ESC
    // NOTE: No bounds checking - will crash on invalid index (intentional)
    uint16_t getThrottle(uint8_t esc_index) const;

private:
    // Convert throttle (0-1000) to pulse width in microseconds
    uint16_t throttleToPulseUs(uint16_t throttle) const;
};

#endif // ESC_CONTROLLER_H
