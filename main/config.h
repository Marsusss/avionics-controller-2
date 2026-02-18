#ifndef CONFIG_H
#define CONFIG_H

#include <cstdint>

// LED Configuration
constexpr uint8_t LED_GPIO_PIN = 13;  // GPIO pin for LED (STM32F405 onboard or user LED)
constexpr uint32_t LED_ON_TIME_MS = 1000;
constexpr uint32_t LED_OFF_TIME_MS = 2000;

// STM32F405 Timer Allocation
// TIM3 (16-bit, 4ch) -> ESC PWM output (50Hz, channels 1-4)
// TIM2 (32-bit, 4ch) -> Ultrasound echo input capture (channels 1-4)
// TIM4 (16-bit, 4ch) -> Ultrasound trigger PWM output (channel 1)
// TIM5 (32-bit, 4ch) -> Scheduler timebase (free-running 1MHz counter)
// TIM6/TIM7 (basic)  -> Available
// TIM1/TIM8 (adv)    -> Spare

// Timer clock: APB1 timers run at 84MHz on STM32F405 (168MHz / 2, but timer
// clock is doubled when APB prescaler != 1, so effectively 84MHz).
// We prescale to get a convenient tick rate.
//
// RESOLUTION NOTE: All timers are prescaled to 1MHz for simplicity (ticks == microseconds).
// This trades resolution for readability:
//   - ESC: 1000 throttle steps (0.1% resolution) vs 20000 at 20MHz (0.005%)
//   - Capture: 1us precision (~0.17mm) vs 0.05us at 20MHz (~0.009mm)
// Both are well within hardware tolerances (ESCs resolve ~1000 steps, HC-SR04 accuracy +-3mm).
// To increase resolution: change prescaler to (TIMER_CLOCK_HZ / 20000000) - 1 = 3 for 20MHz,
// then multiply all tick constants by 20 and set ULTRASOUND_CAPTURE_TICKS_PER_US = 20.
constexpr uint32_t TIMER_CLOCK_HZ = 84000000;  // APB1 timer clock after PLL

// ESC Configuration
constexpr uint8_t NUM_ESCS = 4;
static_assert(NUM_ESCS <= 4, "Maximum 4 ESCs per timer (TIM3 has 4 channels)");

// ESC Timer: TIM3, prescaled to 1MHz (1us per tick)
// At 1MHz: period=20000 ticks (20ms=50Hz), min pulse=1000 ticks (1ms), max=2000 ticks (2ms)
constexpr uint32_t ESC_TIMER_PRESCALER = (TIMER_CLOCK_HZ / 1000000) - 1;  // 83 -> 1MHz tick
constexpr uint16_t ESC_PERIOD_TICKS = 20000;      // 20ms at 1MHz = 50Hz
constexpr uint16_t ESC_THROTTLE_MIN_TICKS = 1000;  // 1ms pulse = 0% throttle
constexpr uint16_t ESC_THROTTLE_MAX_TICKS = 2000;  // 2ms pulse = 100% throttle
constexpr uint16_t ESC_THROTTLE_RANGE = ESC_THROTTLE_MAX_TICKS - ESC_THROTTLE_MIN_TICKS;  // 1000 steps

// ESC GPIO Pin Assignments (TIM3 CH1-CH4 on STM32F405)
// TIM3_CH1=PA6, TIM3_CH2=PA7, TIM3_CH3=PB0, TIM3_CH4=PB1
constexpr uint8_t ESC_GPIO_PINS[NUM_ESCS] = {6, 7, 16, 17};  // PA6, PA7, PB0(=16), PB1(=17)

// Ultrasound Sensor Configuration (HC-SR04)
constexpr uint8_t NUM_ULTRASOUND_SENSORS = 4;

// Ultrasound Trigger Timer: TIM4 CH1, prescaled to 1MHz
// Period=32000 ticks (32ms), trigger pulse=10 ticks (10us)
constexpr uint32_t ULTRASOUND_TRIGGER_PRESCALER = (TIMER_CLOCK_HZ / 1000000) - 1;  // 83 -> 1MHz
constexpr uint16_t ULTRASOUND_PERIOD_TICKS = 32000;  // 32ms at 1MHz
constexpr uint16_t ULTRASOUND_TRIGGER_PULSE_WIDTH_TICKS = 10;  // 10us

// Ultrasound Capture Timer: TIM2 (32-bit), prescaled to 1MHz
// Synchronized to trigger timer via master/slave (resets on trigger)
// Capture value directly in microseconds at 1MHz tick rate
constexpr uint32_t ULTRASOUND_CAPTURE_PRESCALER = (TIMER_CLOCK_HZ / 1000000) - 1;  // 83 -> 1MHz
constexpr uint32_t ULTRASOUND_CAPTURE_TICKS_PER_US = 1;  // 1MHz = 1 tick per us

// Ultrasound Sensor Pin Assignments
// Trigger: TIM4_CH1 = PB6
constexpr uint8_t ULTRASOUND_TRIGGER_PIN = 22;  // PB6 (port B, pin 6 -> 16+6=22)
// Echo: TIM2_CH1=PA0, TIM2_CH2=PA1, TIM2_CH3=PA2, TIM2_CH4=PA3
constexpr uint8_t ULTRASOUND_ECHO_PINS[NUM_ULTRASOUND_SENSORS] = {0, 1, 2, 3};  // PA0-PA3

// Ultrasound Sensor Positions (F=Front, B=Back, O=Over, U=Under, R=Right, L=Left, 0=unused)
constexpr char ULTRASOUND_POSITIONS[NUM_ULTRASOUND_SENSORS] = {'F', 'B', 'L', 'R'};

// Ultrasound Timing Parameters (in microseconds, since tick=1us at 1MHz)
constexpr uint16_t ULTRASOUND_TRIGGER_PULSE_WIDTH_US = 10;
constexpr uint32_t ULTRASOUND_PERIOD_US = 32000;
constexpr uint16_t ULTRASOUND_READ_OFFSET_US = 2000;

// Ultrasound Sensor Calibration
constexpr bool ULTRASOUND_AUTO_CALIBRATE = true;
constexpr uint16_t ULTRASOUND_TRIGGER_TO_RISE_US[NUM_ULTRASOUND_SENSORS] = {400, 400, 400, 400};

// Auto-calibration parameters
constexpr uint8_t ULTRASOUND_CALIBRATION_SAMPLES = 10;
constexpr uint8_t ULTRASOUND_CALIBRATION_MAX_RANGE_PERCENT = 10;

// Speed of Sound (temperature dependent)
// At 20C: 343 m/s
constexpr uint32_t SPEED_OF_SOUND_M_PER_S = 343;

// Scheduler Timebase: TIM5, 32-bit, free-running at 1MHz
// At 1MHz: ticks == microseconds; 32-bit counter wraps every ~71 minutes
constexpr uint32_t SCHEDULER_TIM_PRESCALER = (TIMER_CLOCK_HZ / 1000000) - 1;  // 83 -> 1MHz
constexpr uint32_t SCHEDULER_TIM_PERIOD    = 0xFFFFFFFF;  // full 32-bit range

// Empirical CPU time placeholders for scheduler entries.
// Replace with real measurements from timing scripts once hardware is available.
// See CLAUDE.md: "Timing Scripts" under Design Principles.
constexpr uint32_t SCHEDULER_DEFAULT_ACTION_CPU_US  = 100;
constexpr uint32_t SCHEDULER_DEFAULT_COMPUTE_CPU_US = 500;

#endif // CONFIG_H
