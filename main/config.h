#ifndef CONFIG_H
#define CONFIG_H

#include <cstdint>

// LED Configuration
constexpr uint8_t LED_GPIO_PIN = 48;  // GPIO pin for LED (adjust for your board)
constexpr uint32_t LED_ON_TIME_MS = 1000;   // LED on duration in milliseconds
constexpr uint32_t LED_OFF_TIME_MS = 2000;  // LED off duration in milliseconds

// ESC Configuration
constexpr uint8_t NUM_ESCS = 4;  // Number of motors (max 8: M1-M8)
static_assert(NUM_ESCS <= 8, "Maximum 8 ESCs supported (M1-M8)");

// ESC GPIO Pin Assignments
constexpr uint8_t ESC_GPIO_PINS[NUM_ESCS] = {1, 2, 3, 4};  // GPIO pins for each motor

// ESC Timing Parameters
constexpr uint16_t ESC_THROTTLE_MIN_US = 1000;        // 0% throttle pulse width (1ms)
constexpr uint16_t ESC_THROTTLE_MAX_US = 2000;        // 100% throttle pulse width (2ms)
constexpr uint16_t ESC_PERIOD_US = 20000;             // 50Hz period (20ms)
constexpr uint32_t ESC_TIMER_RESOLUTION_HZ = 20000000; // 20MHz (0.05us per tick)

// ESC Derived Constants (computed at compile time)
constexpr uint16_t ESC_THROTTLE_RANGE_US = ESC_THROTTLE_MAX_US - ESC_THROTTLE_MIN_US;
constexpr uint16_t ESC_THROTTLE_MIN_TICKS = ESC_THROTTLE_MIN_US * (ESC_TIMER_RESOLUTION_HZ / 1000000);  // 20000 ticks
constexpr uint16_t ESC_THROTTLE_MAX_TICKS = ESC_THROTTLE_MAX_US * (ESC_TIMER_RESOLUTION_HZ / 1000000);  // 40000 ticks
constexpr uint32_t ESC_PERIOD_TICKS = ESC_PERIOD_US * (ESC_TIMER_RESOLUTION_HZ / 1000000);              // 400000 ticks
constexpr uint16_t ESC_THROTTLE_RANGE = ESC_THROTTLE_MAX_TICKS - ESC_THROTTLE_MIN_TICKS;                // 0-20000 (0.005% resolution)

#endif // CONFIG_H
