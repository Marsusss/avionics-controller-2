# Hardware Testing Priorities

Ranked list of hardware uncertainties. Criticality (1-5) × Uncertainty (1-5) = Priority Score. Higher score = test first.

Updated by Claude Code as tests are run and uncertainties are resolved.

## Status Values

- **untested**: no capture taken yet
- **partially-verified**: some sub-check passes, others remain or are stuck (notes list which)
- **verified**: meets accuracy and jitter criteria (see discussion doc § 5.3)
- **failed**: measured, did not meet criteria, root cause understood — fix is a known code/config change (notes describe it)
- **stuck**: tried, no concrete next action, needs human input or new information (notes describe what was tried and what would unblock)

Failed vs stuck distinguisher: *do I have a concrete next action?* Yes → failed. No → stuck. See discussion doc § 5.4 for examples.

---

## Motor Control (ESC)

| ID | Description | Crit | Uncert | Score | Status | Notes |
|----|-------------|:----:|:------:|:-----:|--------|-------|
| ESC-001 | MCPWM timer actually runs at 20MHz | 5 | 4 | 20 | untested | All PWM timing derived from this. If wrong, ESC frequency and duty cycles all wrong. Measure with logic analyzer |
| ESC-002 | ESCs accept 1000-2000µs pulse range | 5 | 4 | 20 | untested | Standard RC protocol, but our specific ESCs not verified. Some use 1100-1900µs or need init sequences |
| ESC-003 | 50Hz PWM output on all 4 channels simultaneously | 4 | 3 | 12 | untested | Single timer drives 4 comparators. Should work per MCPWM design, but untested |
| ESC-004 | ESC throttle resolution — minimum detectable step | 2 | 3 | 6 | untested | We offer 0.005% resolution (20000 steps). ESCs likely only distinguish ~1%. Not critical, just overprovisioned |

## Ultrasound Sensors (HC-SR04)

| ID | Description | Crit | Uncert | Score | Status | Notes |
|----|-------------|:----:|:------:|:-----:|--------|-------|
| US-001 | Trigger-to-capture timer synchronization works | 5 | 4 | 20 | untested | Capture timer syncs to trigger timer EMPTY event. If sync fails, all distance measurements are wrong |
| US-002 | Trigger pulse width is exactly 10µs | 4 | 3 | 12 | untested | HC-SR04 datasheet says 10µs. Our MCPWM generates this. Verify actual pulse width with logic analyzer |
| US-003 | Capture timer prescale achieves 16MHz | 4 | 3 | 12 | untested | Divides 80MHz APB by 5. Compile-time assert checks divisibility, but actual frequency not measured |
| US-004 | Auto-calibration converges on real sensors | 4 | 4 | 16 | untested | 10 samples, 10% variance threshold. Untested on real hardware — threshold might be too tight or too loose |
| US-005 | No noise filtering — raw readings usable? | 3 | 4 | 12 | untested | HC-SR04 can have bad readings from reflections or electrical noise. No moving average or outlier rejection |
| US-006 | Speed of sound 343 m/s is adequate | 3 | 3 | 9 | untested | Fixed at 20°C. At 30°C it's 356 m/s (3.8% error). At 2m altitude that's 76mm error |
| US-007 | 32ms measurement period is fast enough | 3 | 2 | 6 | untested | ~31Hz update rate. Fine for emergency landing. For aggressive flight, might not be |

## GPIO & Pin Configuration

| ID | Description | Crit | Uncert | Score | Status | Notes |
|----|-------------|:----:|:------:|:-----:|--------|-------|
| GPIO-001 | ESC pins (1,2,6,7) support MCPWM output | 4 | 3 | 12 | untested | Need to verify against ESP32-S3 datasheet for our module variant |
| GPIO-002 | Echo pins (9,10,11,12) support MCPWM capture | 4 | 3 | 12 | untested | Must support MCPWM capture input function |
| GPIO-003 | LED on GPIO 48 works on our board variant | 1 | 2 | 2 | untested | Low priority. GPIO 48 is addressable RGB on some S3 boards |

## MCPWM Resource Allocation

| ID | Description | Crit | Uncert | Score | Status | Notes |
|----|-------------|:----:|:------:|:-----:|--------|-------|
| MCPWM-001 | Group 0 supports 2 timers + capture simultaneously | 5 | 3 | 15 | untested | ESC timer 0 + ultrasound timer 1 + capture in same group. S3 has 3 timers per group, should fit |
| MCPWM-002 | No cross-channel jitter between ESC outputs | 3 | 4 | 12 | untested | All 4 ESCs share one timer but have separate comparators. Measure jitter with logic analyzer |

## Gyroscope (LSM9DS1) — Not Yet Implemented

| ID | Description | Crit | Uncert | Score | Status | Notes |
|----|-------------|:----:|:------:|:-----:|--------|-------|
| GYRO-001 | LSM9DS1 responds on SPI at chosen pins | 5 | 5 | 25 | untested | Pins not yet assigned. WHO_AM_I register read is the first test |
| GYRO-002 | SPI clock speed achievable and stable | 4 | 5 | 20 | untested | LSM9DS1 supports up to 10MHz SPI. Need to choose speed and verify |
| GYRO-003 | Gyroscope data rate sufficient for stabilization | 4 | 4 | 16 | untested | LSM9DS1 supports up to 952Hz ODR. Need to determine minimum for flight stability |

## GPS — Not Yet Implemented

| ID | Description | Crit | Uncert | Score | Status | Notes |
|----|-------------|:----:|:------:|:-----:|--------|-------|
| GPS-001 | GPS module communicates via UART at chosen baud | 3 | 5 | 15 | untested | Module and baud rate not yet chosen |

## System-Level

| ID | Description | Crit | Uncert | Score | Status | Notes |
|----|-------------|:----:|:------:|:-----:|--------|-------|
| SYS-001 | Power stability with multiple peripherals active | 4 | 4 | 16 | untested | ESC PWM + ultrasound + SPI gyroscope all running. USB power may sag |
