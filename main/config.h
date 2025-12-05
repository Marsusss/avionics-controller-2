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

// Ultrasound Sensor Configuration (HC-SR04)
constexpr uint8_t NUM_ULTRASOUND_SENSORS = 4;  // Number of HC-SR04 sensors (max depends on available GPIOs)

// Ultrasound Sensor Pin Assignments
constexpr uint8_t ULTRASOUND_TRIGGER_PINS[NUM_ULTRASOUND_SENSORS] = {5, 6, 7, 8};  // GPIO pins for trigger
constexpr uint8_t ULTRASOUND_ECHO_PINS[NUM_ULTRASOUND_SENSORS] = {9, 10, 11, 12};  // GPIO pins for echo

// Ultrasound Sensor Positions (F=Front, B=Back, O=Over, U=Under, R=Right, L=Left, 0=unused)
constexpr char ULTRASOUND_POSITIONS[NUM_ULTRASOUND_SENSORS] = {'F', 'B', 'L', 'R'};

// Ultrasound Timing Parameters
constexpr uint16_t ULTRASOUND_TRIGGER_PULSE_US = 10;        // HC-SR04 requires 10us trigger pulse
constexpr uint16_t ULTRASOUND_PERIOD_US = 32000;            // 32ms between triggers (~31.25 Hz)
constexpr uint32_t ULTRASOUND_TIMER_RESOLUTION_HZ = 1000000; // 1MHz (1us per tick) for trigger timer
constexpr uint32_t ULTRASOUND_CAPTURE_RESOLUTION_HZ = 1000000; // 1MHz (1us per tick) for capture timer

// Ultrasound Sensor Calibration (trigger to echo rise time in microseconds)
// Set to 0 for auto-calibration at init (not yet implemented)
constexpr uint16_t ULTRASOUND_TRIGGER_TO_RISE_US[NUM_ULTRASOUND_SENSORS] = {400, 400, 400, 400};

// Speed of Sound (temperature dependent, adjust as needed)
// At 20°C: 343 m/s = 343000 mm/s = 343 mm per 1000 us = 0.343 mm/us
// For integer arithmetic without floating point: 343 mm travel per 1000 us
constexpr uint32_t SPEED_OF_SOUND_MM_PER_1000US = 343;

// Ultrasound Derived Constants (computed at compile time)
constexpr uint16_t ULTRASOUND_TRIGGER_PULSE_TICKS = ULTRASOUND_TRIGGER_PULSE_US * (ULTRASOUND_TIMER_RESOLUTION_HZ / 1000000);
constexpr uint32_t ULTRASOUND_PERIOD_TICKS = ULTRASOUND_PERIOD_US * (ULTRASOUND_TIMER_RESOLUTION_HZ / 1000000);

#endif // CONFIG_H
