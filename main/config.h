#ifndef CONFIG_H
#define CONFIG_H

#include <array>
#include <cstdint>

// LED Configuration
constexpr uint8_t LED_GPIO_PIN = 48; // GPIO pin for LED (adjust for your board)
constexpr uint32_t LED_ON_TIME_MS = 1000; // LED on duration in milliseconds
constexpr uint32_t LED_OFF_TIME_MS = 2000; // LED off duration in milliseconds

// MCPWM Group Allocation (ESP32-S3 has 2 groups, 3 timers each = 6 total)
constexpr uint8_t MCPWM_GROUP_0 = 0; // ESC (timer 0) + Ultrasound (timer 1)
constexpr uint8_t MCPWM_GROUP_1 = 1; // Available for future use

// ESC Configuration
constexpr uint8_t NUM_ESCS = 4; // Number of motors (max 8: M1-M8)
static_assert(NUM_ESCS <= 8, "Maximum 8 ESCs supported (M1-M8)");

// ESC MCPWM Allocation
constexpr uint8_t ESC_MCPWM_GROUP = MCPWM_GROUP_0;

// ESC GPIO Pin Assignments
constexpr std::array<uint8_t, NUM_ESCS> ESC_GPIO_PINS = {1, 2, 6, 7}; // GPIO pins for each motor

// ESC Timing Parameters
constexpr uint16_t ESC_THROTTLE_MIN_US = 1000; // 0% throttle pulse width (1ms)
constexpr uint16_t ESC_THROTTLE_MAX_US = 2000; // 100% throttle pulse width (2ms)
constexpr uint16_t ESC_PERIOD_US = 20000; // 50Hz period (20ms)
constexpr uint32_t ESC_TIMER_RESOLUTION_HZ = 20000000; // 20MHz (0.05us per tick)

// ESC Derived Constants (computed at compile time)
constexpr uint16_t ESC_THROTTLE_RANGE_US = ESC_THROTTLE_MAX_US - ESC_THROTTLE_MIN_US;
constexpr uint16_t ESC_THROTTLE_MIN_TICKS =
    ESC_THROTTLE_MIN_US * (ESC_TIMER_RESOLUTION_HZ / 1000000); // 20000 ticks
constexpr uint16_t ESC_THROTTLE_MAX_TICKS =
    ESC_THROTTLE_MAX_US * (ESC_TIMER_RESOLUTION_HZ / 1000000); // 40000 ticks
constexpr uint32_t ESC_PERIOD_TICKS = ESC_PERIOD_US * (ESC_TIMER_RESOLUTION_HZ / 1000000); // 400000 ticks
constexpr uint16_t ESC_THROTTLE_RANGE =
    ESC_THROTTLE_MAX_TICKS - ESC_THROTTLE_MIN_TICKS; // 0-20000 (0.005% resolution)

// Ultrasound Sensor Configuration (HC-SR04)
constexpr uint8_t NUM_ULTRASOUND_SENSORS = 4; // Number of HC-SR04 sensors (max depends on available GPIOs)

// Ultrasound MCPWM Allocation
constexpr uint8_t ULTRASOUND_MCPWM_GROUP = MCPWM_GROUP_0;

// Ultrasound Sensor Pin Assignments
constexpr uint8_t ULTRASOUND_TRIGGER_PIN = 5; // Single trigger pin for all sensors
constexpr std::array<uint8_t, NUM_ULTRASOUND_SENSORS> ULTRASOUND_ECHO_PINS = {9, 10, 11,
                                                                              12}; // GPIO pins for echo

// Ultrasound Sensor Positions
// WARNING: sensorPositionToChar relies on enum order — update chars[] if reordered
enum class SensorPosition : uint8_t { Front, Back, Over, Under, Right, Left, Unused };

constexpr char sensorPositionToChar(SensorPosition pos) {
    constexpr char chars[] = {'F', 'B', 'O', 'U', 'R', 'L', '0'};
    return chars[static_cast<uint8_t>(pos)];
}

constexpr std::array<SensorPosition, NUM_ULTRASOUND_SENSORS> ULTRASOUND_POSITIONS = {
    SensorPosition::Front, SensorPosition::Back, SensorPosition::Left, SensorPosition::Right};

// Ultrasound Timing Parameters
constexpr uint16_t ULTRASOUND_TRIGGER_PULSE_WIDTH_US = 10; // HC-SR04 requires 10us trigger pulse
constexpr uint16_t ULTRASOUND_PERIOD_US = 32000; // 32ms between triggers (~31.25 Hz)
constexpr uint16_t ULTRASOUND_READ_OFFSET_US = 2000; // Read distances 2ms before next trigger
constexpr uint32_t ULTRASOUND_TIMER_RESOLUTION_HZ = 20000000; // 20MHz (0.05us per tick)
// Capture timer at 16MHz (power-of-2 MHz) enables bit-shift division (>> 4) instead of
// integer division (/ 20) when converting ticks to microseconds in the hot path.
// 16MHz is the largest power-of-2 frequency achievable from the 80MHz APB clock (divider=5).
// Resolution cost is negligible: 62.5ns vs 50ns per tick (~0.01mm at 343 m/s).
constexpr uint32_t ULTRASOUND_CAPTURE_RESOLUTION_HZ = 16000000; // 16MHz (0.0625us per tick)

// Ultrasound Sensor Calibration (trigger to echo rise time in microseconds)
// Accounts for cable length and sensor-specific delays
constexpr bool ULTRASOUND_AUTO_CALIBRATE = true; // Auto-calibrate all sensors at init
constexpr std::array<uint16_t, NUM_ULTRASOUND_SENSORS> ULTRASOUND_TRIGGER_TO_RISE_US = {
    400, 400, 400, 400}; // Used if auto-calibrate disabled

// Auto-calibration parameters
constexpr uint8_t ULTRASOUND_CALIBRATION_SAMPLES = 10; // Number of samples to collect per sensor
constexpr uint8_t ULTRASOUND_CALIBRATION_MAX_RANGE_PERCENT =
    10; // Max range (max-min) allowed as % of average

// Speed of Sound (temperature dependent, adjust as needed)
// At 20°C: 343 m/s
constexpr uint32_t SPEED_OF_SOUND_M_PER_S = 343;

// ESP32-S3 APB clock frequency (capture timer source clock)
constexpr uint32_t APB_CLK_FREQ_HZ = 80000000;

// Ultrasound Derived Constants (computed at compile time)
constexpr uint16_t ULTRASOUND_TRIGGER_PULSE_WIDTH_TICKS =
    ULTRASOUND_TRIGGER_PULSE_WIDTH_US * (ULTRASOUND_TIMER_RESOLUTION_HZ / 1000000);
constexpr uint32_t ULTRASOUND_PERIOD_TICKS =
    ULTRASOUND_PERIOD_US * (ULTRASOUND_TIMER_RESOLUTION_HZ / 1000000);
constexpr uint8_t ULTRASOUND_CAPTURE_PRESCALE = APB_CLK_FREQ_HZ / ULTRASOUND_CAPTURE_RESOLUTION_HZ;
static_assert(APB_CLK_FREQ_HZ % ULTRASOUND_CAPTURE_RESOLUTION_HZ == 0,
              "Capture resolution must divide APB clock evenly");

#endif // CONFIG_H
