#ifndef ESC_CONTROLLER_H
#define ESC_CONTROLLER_H

#include <cstdint>
#include "../../config.h"

typedef void* TIM_HandleTypeDef_ptr;

struct ESC {
    uint8_t gpio_pin;
    uint8_t channel_index;  // 0-3 mapping to TIM CH1-CH4
    uint16_t pulse_ticks;   // Current pulse width in ticks (1000-2000 at 1MHz)
};

class ESCController {
public:
    void init();

    // Set throttle for a specific ESC (0 to ESC_THROTTLE_RANGE)
    // NOTE: No bounds checking - intentional hard failure on bad index
    void setThrottle(uint8_t esc_index, uint16_t throttle);

    // Array size enforced at compile time
    void setAllThrottle(const uint16_t (&throttles)[NUM_ESCS]);

    uint16_t getThrottle(uint8_t esc_index) const;

private:
    uint16_t throttleToTicks(uint16_t throttle) const;
    TIM_HandleTypeDef_ptr timer;
};

#endif // ESC_CONTROLLER_H
