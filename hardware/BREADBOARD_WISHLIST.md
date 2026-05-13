# Breadboard Setup Wishlist

Prioritised list of physical setups for hardware testing. Each setup is ranked by the total priority score of uncertainties it can verify. Higher value = set up first.

Setup changes are expensive (human time). Claude Code tests everything possible on the current setup before suggesting a change. When suggesting, justify with the value score.

---

## Setup A: ESC PWM + Ultrasound Trigger Verification

**Value score: 80** (ESC-001:20 + ESC-003:12 + MCPWM-002:12 + GPIO-001:12 + US-002:12 + MCPWM-001:12)

**Why first:** Highest value-to-effort ratio. No sensors, no voltage dividers — just ESP32 outputs measured by logic analyzer. Verifies the entire MCPWM subsystem in one go. Existing firmware (ESCController + UltrasoundSensorController) can be used directly.

### Components
- 1× ESP32-S3 on breadboard
- 1× Logic analyzer
- Breadboard wires

### Wiring

| Analyzer Ch | ESP32 Pin | Signal | Purpose |
|:-----------:|:---------:|--------|---------|
| D0 | GPIO 1 | ESC motor 1 | PWM output |
| D1 | GPIO 2 | ESC motor 2 | PWM output |
| D2 | GPIO 6 | ESC motor 3 | PWM output |
| D3 | GPIO 7 | ESC motor 4 | PWM output |
| D4 | GPIO 5 | Ultrasound trigger | 10µs pulse, 32ms period |
| GND | GND | Ground | Shared reference |

5 of 8 channels used. 3 spare for debug signals.

### What Claude Code Can Test
1. **ESC-001**: Measure PWM frequency — expect 50Hz (20ms period). Derived from 20MHz timer
2. **ESC-003**: All 4 channels outputting simultaneously with correct relative timing
3. **MCPWM-002**: Measure jitter between channels — expect <1µs
4. **GPIO-001**: Confirm pins 1, 2, 6, 7 produce output (proves MCPWM output capability)
5. **US-002**: Measure ultrasound trigger pulse width — expect exactly 10µs
6. **MCPWM-001**: Both ESC timer and ultrasound timer running in Group 0 simultaneously
7. **ESC duty cycle sweep**: Flash firmware with different throttle values, verify pulse widths (1000-2000µs)

### What It Cannot Test
- ESC-002 (needs actual ESC connected)
- Anything ultrasound echo related (needs HC-SR04 + voltage divider)
- Gyroscope (needs LSM9DS1)

### Estimated Setup Time
~10 minutes. Just wires from ESP32 pins to analyzer probes.

---

## Setup B: Ultrasound Echo (Extends Setup A)

**Value score: 72** (US-001:20 + US-004:16 + US-003:12 + US-005:12 + GPIO-002:12)

**Why second:** Adds HC-SR04 sensor to verify the full trigger-echo cycle. Requires voltage divider on echo pin (see `hardware/SETUP_REQUIREMENTS.md`). Keeps all Setup A wiring in place.

### Additional Components
- 1× HC-SR04 sensor
- 2× resistors for voltage divider (1kΩ + 2kΩ)
- Additional breadboard wires

### Wiring Changes (additions to Setup A)

| Analyzer Ch | Connection | Signal | Purpose |
|:-----------:|------------|--------|---------|
| D5 | Voltage divider output (HC-SR04 echo) | Echo response | Capture timing |

HC-SR04 wiring:
- VCC → 5V (from ESP32 USB power or separate supply)
- GND → GND (shared)
- TRIG → GPIO 5 (shared with analyzer D4)
- ECHO → 1kΩ resistor → junction → GPIO 9. Junction also has 2kΩ to GND

Logic analyzer D5 taps the junction (post-divider, 3.3V signal).

### What Claude Code Can Test (in addition to Setup A)
1. **US-001**: Trigger-to-capture sync — measure time from trigger rising edge to echo rising edge. Compare with firmware's capture value
2. **US-004**: Run auto-calibration, check if 10 samples converge within 10% variance
3. **US-003**: Measure actual capture timer resolution from echo pulse timing
4. **US-005**: Capture multiple readings at fixed distance, measure noise/spread
5. **GPIO-002**: Confirm GPIO 9 receives MCPWM capture input
6. **US-006**: Place sensor at known distance, compare measured vs expected

### What It Cannot Test
- Full 4-sensor setup (only 1 echo pin wired)
- Gyroscope
- System-level multi-peripheral stability (only ESC + 1 ultrasound)

### Estimated Setup Time
~20 minutes. Voltage divider is the main work.

---

## Setup C: SPI Gyroscope (Extends Setup A or B)

**Value score: 61** (GYRO-001:25 + GYRO-002:20 + GYRO-003:16)

**Why third:** Highest single-item priority (GYRO-001 = 25), but requires GyroscopeReader to be implemented first. Uses second logic analyzer for SPI bus.

### Additional Components
- 1× LSM9DS1 breakout board
- Additional breadboard wires

### Wiring (uses Logic Analyzer #2)

| Analyzer #2 Ch | ESP32 Pin | Signal | Purpose |
|:--------------:|:---------:|--------|---------|
| D0 | TBD | SCK | SPI clock |
| D1 | TBD | MOSI | Master out |
| D2 | TBD | MISO | Master in |
| D3 | TBD | CS | Chip select |
| GND | GND | Ground | Shared reference |

LSM9DS1 wiring:
- VCC → 3.3V
- GND → GND
- SCK, MOSI, MISO, CS → ESP32 SPI pins (TBD in config.h)

4 of 8 channels used on analyzer #2. 4 spare.

### What Claude Code Can Test
1. **GYRO-001**: Read WHO_AM_I register (expect 0x68). Proves SPI communication works
2. **GYRO-002**: Decode SPI clock from logic analyzer, verify actual frequency
3. **GYRO-003**: Read gyroscope data at max ODR, verify update rate
4. SPI protocol correctness via sigrok protocol decoder

### Prerequisites
- GyroscopeReader component must be implemented (or minimal SPI test firmware)
- SPI pins must be assigned in config.h

### Estimated Setup Time
~15 minutes.

---

## Setup D: Multi-Peripheral Integration (Combines A + B + C)

**Value score: 16** (SYS-001:16)

**Why last:** Only adds system-level stability verification. All individual components should be verified first. Requires all prior setups to remain wired.

### What Claude Code Can Test
1. **SYS-001**: Run ESC PWM + ultrasound + SPI gyro simultaneously, monitor for voltage sag or timing degradation
2. **MCPWM-001**: Full resource allocation stress test
3. Regression on all prior tests under concurrent load

### Estimated Setup Time
~5 minutes if Setups A+B+C are already wired. Just power up everything simultaneously.

---

## Summary

| Setup | Value | Effort | Dependencies | Can Build On |
|-------|:-----:|--------|--------------|--------------|
| A: ESC PWM + Trigger | 80 | ~10 min | None | — |
| B: Ultrasound Echo | 72 | ~20 min | Voltage divider, extends A | A |
| C: SPI Gyroscope | 61 | ~15 min | GyroscopeReader impl, extends A or B | A or B |
| D: Integration | 16 | ~5 min | All above | A + B + C |
