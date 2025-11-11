#ifndef CONFIG_H
#define CONFIG_H

#include <cstdint>

// LED Configuration
constexpr uint8_t LED_GPIO_PIN = 48;  // GPIO pin for LED (adjust for your board)
constexpr uint32_t LED_ON_TIME_MS = 1000;   // LED on duration in milliseconds
constexpr uint32_t LED_OFF_TIME_MS = 2000;  // LED off duration in milliseconds

// ESC Configuration
constexpr uint8_t NUM_ESCS = 4;  // Quadcopter has 4 motors

#endif // CONFIG_H
