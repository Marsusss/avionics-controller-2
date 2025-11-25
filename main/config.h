#ifndef CONFIG_H
#define CONFIG_H

#include <cstdint>

// LED Configuration
constexpr uint8_t LED_GPIO_PIN = 48;  // GPIO pin for LED (adjust for your board)
constexpr uint32_t LED_ON_TIME_MS = 1000;   // LED on duration in milliseconds
constexpr uint32_t LED_OFF_TIME_MS = 2000;  // LED off duration in milliseconds

// ESC Configuration
constexpr uint8_t NUM_ESCS = 4;  // Quadcopter has 4 motors

// ESC GPIO Pin Assignments
constexpr uint8_t ESC_GPIO_PINS[NUM_ESCS] = {1, 2, 3, 4};  // Motor 1-4 GPIO pins

// ESC Timing Parameters
constexpr uint16_t ESC_THROTTLE_MIN_US = 1000;     // 0% throttle pulse width
constexpr uint16_t ESC_THROTTLE_MAX_US = 2000;     // 100% throttle pulse width
constexpr uint16_t ESC_PERIOD_US = 20000;          // 50Hz period (20ms)
constexpr uint32_t ESC_RMT_RESOLUTION_HZ = 1000000; // 1MHz tick resolution (1us per tick)

// ESC Derived Constants (computed at compile time)
constexpr uint16_t ESC_THROTTLE_RANGE_US = ESC_THROTTLE_MAX_US - ESC_THROTTLE_MIN_US;

#endif // CONFIG_H
