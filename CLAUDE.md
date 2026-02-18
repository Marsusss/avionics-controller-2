# STM32F405 Drone Avionics Controller

## Purpose

This project implements a bare-metal application for an STM32F405 microcontroller serving as an avionics controller for an autonomous quadcopter drone. Initially developed on ESP32-S3 (archived on `master` branch), migrated to STM32 for better peripheral documentation coverage, European autonomy, and upgrade path to STM32N6.

### Main Responsibilities

- **Motor Control**: Control motors through classic ESCs using TIM3 PWM (4 channels)
- **Ultrasound Sensors**: Control and read HC-SR04 ultrasound sensors using TIM4 PWM (trigger) and TIM2 Input Capture (echo), synchronized via master/slave timer reset
- **Gyroscope Reading**: Read gyroscope data for flight stabilization
- **Emergency Landing**: Implement emergency landing features using PID control
- **GPS Reading**: Read GPS data for positioning
- **Main Processor Communication**: Communicate with main processor via UART
- **Motor Instruction Execution**: Execute motor control instructions from main processor

## Project Structure

### Component-Based Architecture

```
project-root/
├── main/
│   ├── main.cpp
│   ├── config.h
│   ├── led_blink.h / .cpp
│   └── components/
│       ├── ESCController/
│       │   ├── ESCController.h
│       │   └── ESCController.cpp
│       ├── UltrasoundSensorController/
│       │   ├── UltrasoundSensorController.h
│       │   └── UltrasoundSensorController.cpp
│       ├── Scheduler/
│       │   ├── Scheduler.h
│       │   └── Scheduler.cpp
│       └── common/
│           ├── timer_utils.h
│           └── timer_utils.cpp
├── test/
│   ├── test_framework.h
│   ├── CMakeLists.txt
│   ├── build_and_run.sh
│   ├── test_led_blink.cpp
│   ├── test_esc_controller.cpp
│   ├── test_ultrasound_sensor_controller.cpp
│   └── test_scheduler.cpp
├── mocks/
│   ├── mock_events.h / .cpp
│   ├── mock_timer.h / .cpp
│   ├── mock_time.h / .cpp
│   ├── mock_gpio.h / .cpp
│   ├── mock_freertos.h / .cpp
│   └── mock_scheduler_time.h / .cpp
├── CMakeLists.txt
└── .github/workflows/test.yml
```

### Test Structure

- **Test Coverage**: Every function (or nearly every function) should have corresponding tests
- **Mirror Structure**: Test folder structure mirrors the main project structure
- **Simple Framework**: Lightweight macros in `test/test_framework.h` (TEST, ASSERT_EQ, ASSERT_CONTAINS, etc.)
- **Board Independence**: All board-dependent functions are mocked
- **Mock Logging**: Mocks write to `vector<MockEvent>` with:
  - Function name and timestamps (start/end/delta)
  - Input/output as JSON strings (built from string pairs)
  - Example: `mockEventsLog("func", {{"key", "value"}}, "{}")`
- **Compact Style**: Prefer concise, data-driven tests over repetitive code
  - Remove redundant tests when coverage overlaps
  - Use loops and arrays instead of repetition
  - Avoid unnecessary code explosion while maintaining comprehensive coverage

Tests compile as native C++ (no STM32 HAL needed) for fast iteration.

## Hardware: STM32F405 Timer Architecture

### Timer Allocation

| Timer | Type | Channels | Function |
|-------|------|----------|----------|
| TIM3 | 16-bit GP | CH1-CH4 | ESC PWM output (50Hz) |
| TIM2 | 32-bit GP | CH1-CH4 | Ultrasound echo input capture |
| TIM4 | 16-bit GP | CH1 | Ultrasound trigger PWM (32ms period) |
| TIM5 | 32-bit GP | CH1-CH4 | Scheduler timebase (free-running 1MHz counter) |
| TIM6/TIM7 | Basic | none | Available |
| TIM1/TIM8 | Advanced | 4+compl | Spare (future gyro, direct motor drive) |

### Timer Synchronization

TIM4 (trigger) is configured as master with TRGO on update event. TIM2 (capture) is configured as slave in reset mode on ITR3. This means TIM2's counter resets to 0 every time TIM4 fires a trigger pulse. Captured echo values are therefore directly "time since trigger" without software correction.

### All timer operations are pure hardware — no interrupts, no CPU involvement after init. The scheduler polls capture registers when it's time to read.

### Clock Configuration

- APB1 timer clock: 84MHz (168MHz SYSCLK / 2, doubled when APB prescaler != 1)
- All timers prescaled to 1MHz (prescaler = 83), giving 1us per tick
- This simplifies math: at 1MHz, ticks == microseconds

## Components

### ESCController
Controls ESC speeds using TIM3 PWM. 4 channels share one timer at 50Hz. Pulse width 1000-2000 ticks (1ms-2ms) at 1MHz. Throttle range: 0-1000 (0.1% resolution).

### UltrasoundSensorController
Controls HC-SR04 ultrasound sensors. TIM4 generates 10us trigger pulses at 32ms intervals. TIM2 captures falling edges on 4 channels. Timer sync ensures capture values represent time-since-trigger directly. Auto-calibration measures trigger-to-rise delay per sensor.

### common/timer_utils
Shared utility layer wrapping STM32 HAL timer functions. Provides:
- `initPWMTimer()` — configure multi-channel PWM output
- `setPWMCompare()` / `readCaptureValue()` — runtime register access
- `initSynchronizedTriggerAndCapture()` — full trigger+capture+sync setup
- `configureCaptureEdge()` / `restoreCaptureEdge()` — edge polarity switching for calibration

## Design Principles

### Timing Scripts

All `expected_cpu_us` values in `ScheduledAction` and `ScheduledComputation` structs are empirical. A timing script must be written for every function registered with the scheduler — and for any future computation — to measure real execution time on hardware. Until measured, use `SCHEDULER_DEFAULT_ACTION_CPU_US` and `SCHEDULER_DEFAULT_COMPUTE_CPU_US` from `config.h` as conservative placeholders.

### Performance First
Efficiency is the number one priority:

- **Fixed Size Arrays**: Prefer fixed-size arrays over vectors when practical. Size often determined at compile time.
- **Compact Data Types**: Prioritize smaller variable sizes where appropriate.
- **Hardware-Driven, No Interrupts**: All timer operations (PWM output, input capture) are pure hardware. CPU polls results on schedule. No ISRs for peripheral I/O.
- **SPI over I2C**: Prefer SPI over I2C for higher throughput when both are available.
- **Integer Arithmetic**: Prefer integer arithmetic over floating-point when feasible.

### Code Quality

- **Compile-Time Constants**: Prioritize compile-time constants over preprocessor macros
- **Iterative Complexity**: Start with simple solutions, gradually develop more complex solutions through iterations
- **Hard Failures Over Silent Errors**: Prefer crashes over silent failures. If something is wrong, we want to know immediately. No bounds checking on array access - let it crash and reveal the bug.
- **Appropriate Error Handling**: Use error handling where needed, but default error mechanisms suffice when custom handling isn't required

### Coding Style

- **Classes**: PascalCase (e.g., `ESCController`)
- **Functions**: camelCase (e.g., `setMotorSpeed`)
- **Variables**: snake_case (e.g., `motor_speed`)
- **Philosophy**: Prefer simplicity and clarity

## Configuration

Project configuration is managed through compile-time constants defined in `config.h`. This provides type safety and compiler optimization opportunities while remaining simple to manage.

Key configuration:
- Timer prescalers derived from 84MHz APB1 clock
- ESC: TIM3, 4 channels, 50Hz, 1000-2000 tick pulse range
- Ultrasound: TIM4 trigger (32ms period, 10us pulse), TIM2 capture (32-bit, falling edge)
- GPIO pin assignments mapped to timer alternate functions

## Communication

### UART Protocol
The STM32F405 communicates with the main processor via UART. Protocol details to be defined during implementation phase.

## Development Environment

### Prerequisites
- C++ compiler for native test compilation (g++)
- CMake 3.16+
- Git for version control
- arm-none-eabi-gcc for firmware builds (TODO: not yet configured)
- STM32CubeF4 HAL drivers (TODO: add as git submodule)

### Setup
1. Clone the repository (with `--recursive` once submodules are added)
2. Build and run tests: `cd test && ./build_and_run.sh`
3. Firmware build: TODO (requires toolchain + HAL + startup files)

## CI/CD Pipeline

GitHub Actions (Ubuntu 24.04) runs on every push/PR:
- Installs build tools (cmake, g++)
- Compiles and runs tests
- Reports results in workflow logs

## Hardware Validation

When making changes that configure hardware peripherals (timers, GPIO, DMA, etc.), mock-based tests cannot verify that the HAL calls produce correct register effects. Whenever such changes introduce uncertainties, document them in `HARDWARE_VALIDATION.md` with:
- The specific uncertainty (what might be wrong)
- A test setup describing how to verify on real hardware
- What the test result would clarify

This keeps the validation backlog up to date as the project evolves.

## Short-Term Plan

- [x] Refine CLAUDE.md
- [x] Build minimal project with LED on/off
- [x] Build minimal custom test script and mock infrastructure
- [x] Build minimal CI pipeline with package installation
- [x] Implement ESCController
- [x] Test ESCController
- [x] Implement UltrasoundSensorController
- [x] Migrate from ESP32-S3 MCPWM to STM32 HAL TIM
- [ ] Test UltrasoundSensorController
- [ ] Implement GyroscopeReader
- [ ] Test GyroscopeReader
- [ ] Implement GPSReader
- [ ] Test GPSReader
- [x] Implement Scheduler
- [x] Test Scheduler
- [ ] Implement emergency landing features
- [ ] Set up STM32 firmware build (toolchain, HAL submodule, startup files)
- [ ] Integration testing
- [ ] Hardware validation

---

*This document serves as the foundation and guiding principles for the STM32F405 drone avionics controller project. It should be updated as the project evolves.*
