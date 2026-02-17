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
│       └── common/
│           ├── timer_utils.h
│           └── timer_utils.cpp
├── test/
│   ├── test_framework.h
│   ├── CMakeLists.txt
│   ├── build_and_run.sh
│   ├── test_led_blink.cpp
│   ├── test_esc_controller.cpp
│   └── test_ultrasound_sensor_controller.cpp
├── mocks/
│   ├── mock_events.h / .cpp
│   ├── mock_timer.h / .cpp
│   ├── mock_time.h / .cpp
│   ├── mock_gpio.h / .cpp
│   └── mock_freertos.h / .cpp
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
| TIM6/TIM7 | Basic | none | Available for scheduler / timebase |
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

## Hardware Validation Tests

Mock-based tests verify logic correctness but cannot verify that HAL calls produce the correct peripheral register effects. This section tracks hardware configurations that need on-board validation, what to test, and how each test clarifies a specific uncertainty.

### HV-1: ESC PWM Output (TIM3)

**Uncertainty**: Are the TIM3 channels actually producing 50Hz PWM on the correct pins with correct pulse widths?

**What could be wrong**:
- GPIO alternate function mapping not configured (our code doesn't do GPIO AF init yet — it will be needed)
- TIM3 clock source or prescaler wrong, giving incorrect frequency
- PWM polarity inverted (high when should be low)
- ARR off-by-one (we set `period - 1`; STM32 counts 0 to ARR inclusive, so this should be correct, but verify)

**Test setup**: Connect oscilloscope or logic analyzer to PA6 (TIM3_CH1).
1. After init with 0% throttle: expect 50Hz signal with 1.0ms HIGH pulse
2. Set 50% throttle (500): expect 50Hz signal with 1.5ms HIGH pulse
3. Set 100% throttle (1000): expect 50Hz signal with 2.0ms HIGH pulse
4. Verify all 4 channels (PA6, PA7, PB0, PB1) produce independent pulse widths

**What this clarifies**: Confirms prescaler calculation, ARR value, CCR-to-pulse mapping, GPIO AF routing, and PWM polarity.

### HV-2: Ultrasound Trigger Pulse (TIM4)

**Uncertainty**: Is TIM4 CH1 producing the correct 10us trigger pulse at 32ms intervals?

**What could be wrong**:
- Prescaler or period incorrect
- Pulse too short/long for HC-SR04 (needs >= 10us)
- GPIO AF not routed to PB6

**Test setup**: Connect oscilloscope to PB6 (TIM4_CH1).
1. Verify 32ms period (31.25Hz)
2. Verify 10us HIGH pulse width
3. Verify continuous operation (no gaps, no jitter beyond clock tolerance)

**What this clarifies**: Confirms trigger timer configuration is correct for HC-SR04.

### HV-3: Timer Synchronization (TIM4 Master -> TIM2 Slave Reset)

**Uncertainty**: Does TIM2's counter actually reset to 0 when TIM4 fires its update event? This is the most critical configuration — if sync doesn't work, all distance measurements will be wrong.

**What could be wrong**:
- ITR3 is the wrong internal trigger for TIM4->TIM2 (the ITR mapping is fixed in silicon; RM0090 Table 67 shows TIM4 connects to TIM2 via ITR3 — but verify)
- Slave reset mode not triggering (TRGO source misconfigured)
- TIM2 counter drifting relative to TIM4 (sync not working at all)

**Test setup**: Requires reading TIM2->CNT via debugger or UART printf at known times.
1. Read TIM2->CNT immediately after a trigger pulse (within ~100us). Should be a small value (< 200 ticks at 1MHz).
2. Read TIM2->CNT ~16ms after a trigger (halfway through 32ms period). Should be ~16000.
3. Read TIM2->CNT just before next trigger (~31ms). Should be ~31000.
4. After next trigger: should reset back near 0.

**Alternative**: Connect a scope to both the trigger pin (PB6) and use a debugger breakpoint on a `readCaptureValue` call. The captured value should correspond to the time between trigger rising edge and the echo falling edge.

**What this clarifies**: Confirms master/slave sync is operational. Without this, capture values would accumulate across trigger cycles and be meaningless.

### HV-4: Input Capture Edge Detection (TIM2)

**Uncertainty**: Are TIM2 channels correctly capturing on the falling edge of the echo signal?

**What could be wrong**:
- ICPolarity set wrong (capturing rising instead of falling)
- ICSelection wrong (indirect channel instead of direct)
- GPIO AF not routed for PA0-PA3
- Capture register not latching (timer not started, or channel not enabled)

**Test setup**: Use a signal generator or manual pulse on PA0 (TIM2_CH1).
1. Send a clean falling edge after a trigger pulse. Read TIM2->CCR1 via debugger.
2. The captured value should match the time (in us) between the trigger and the falling edge.
3. Repeat with different delays: 1ms (expect ~1000), 5ms (expect ~5000), 20ms (expect ~20000).

**What this clarifies**: Confirms input capture is working, edge polarity is correct, and captured values are in the expected range.

### HV-5: Calibration Edge Switching

**Uncertainty**: Does `configureCaptureEdge()` correctly switch between rising and falling edge detection?

**Test setup**: With an HC-SR04 connected:
1. Run calibration. It should measure trigger-to-rise times (~400us typical).
2. After calibration, normal operation should measure trigger-to-fall (larger values).
3. Compare: calibrated trigger_to_rise should be << normal capture values.

**What this clarifies**: Confirms that runtime edge polarity reconfiguration works and that calibration is producing valid offset values.

### HV-6: Full End-to-End Distance Measurement

**Test setup**: Place an HC-SR04 sensor at a known distance from a flat wall.
1. At 100mm: expect ~100mm reported distance (tolerance +-5mm)
2. At 500mm: expect ~500mm (tolerance +-10mm)
3. At 2000mm: expect ~2000mm (tolerance +-30mm)
4. Verify all 4 sensor channels independently

**What this clarifies**: Confirms the complete chain: trigger -> echo -> capture -> sync -> distance calculation.

## Emulation (Renode)

Renode (Antmicro's open-source hardware emulator) supports STM32F405 at the CPU and basic peripheral level, but **cannot currently test our timer-dependent functionality**:

- **Input capture mode**: Explicitly not supported in Renode's `STM32_Timer.cs` model
- **Timer TRGO master/slave sync**: Register fields are stubbed but not functional (Renode issues #606, #618 — open since 2024, no maintainer interest in merging community fixes)
- **PWM output to GPIO**: Timer channel-to-pin routing is not wired in the platform description

All three gaps align exactly with the three hardware features we depend on most. Community forks exist with partial TRGO support but are not merged to mainline.

**Where Renode could help later**: UART protocol testing, GPS parsing, gyroscope SPI/I2C data processing, scheduler logic — anything not dependent on advanced timer features. Revisit when the ARM cross-compilation toolchain is set up.

**For timer/capture validation**: Use oscilloscope + logic analyzer per the hardware validation tests above. This is faster and more reliable than emulation for timing-critical peripheral behavior.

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
- [ ] Implement Scheduler
- [ ] Test Scheduler
- [ ] Implement emergency landing features
- [ ] Set up STM32 firmware build (toolchain, HAL submodule, startup files)
- [ ] Integration testing
- [ ] Hardware validation

---

*This document serves as the foundation and guiding principles for the STM32F405 drone avionics controller project. It should be updated as the project evolves.*
