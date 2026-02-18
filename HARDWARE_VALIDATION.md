# Hardware Validation Tests

Mock-based tests verify logic correctness but cannot verify that HAL calls produce the correct peripheral register effects. This document tracks hardware configurations that need on-board validation, what to test, and how each test clarifies a specific uncertainty.

Update this document whenever hardware-dependent changes introduce new uncertainties that cannot be verified through mocks alone.

## HV-1: ESC PWM Output (TIM3)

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

## HV-2: Ultrasound Trigger Pulse (TIM4)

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

## HV-3: Timer Synchronization (TIM4 Master -> TIM2 Slave Reset)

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

## HV-4: Input Capture Edge Detection (TIM2)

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

## HV-5: Calibration Edge Switching

**Uncertainty**: Does `configureCaptureEdge()` correctly switch between rising and falling edge detection?

**Test setup**: With an HC-SR04 connected:
1. Run calibration. It should measure trigger-to-rise times (~400us typical).
2. After calibration, normal operation should measure trigger-to-fall (larger values).
3. Compare: calibrated trigger_to_rise should be << normal capture values.

**What this clarifies**: Confirms that runtime edge polarity reconfiguration works and that calibration is producing valid offset values.

## HV-6: Full End-to-End Distance Measurement

**Test setup**: Place an HC-SR04 sensor at a known distance from a flat wall.
1. At 100mm: expect ~100mm reported distance (tolerance +-5mm)
2. At 500mm: expect ~500mm (tolerance +-10mm)
3. At 2000mm: expect ~2000mm (tolerance +-30mm)
4. Verify all 4 sensor channels independently

**What this clarifies**: Confirms the complete chain: trigger -> echo -> capture -> sync -> distance calculation.

## HV-7: Scheduler Timebase (TIM5)

**Uncertainty**: Does TIM5 free-run at exactly 1MHz after `Scheduler::init()`?

**What could be wrong**:
- `__HAL_RCC_TIM5_CLK_ENABLE()` must be called before writing TIM5 registers; if omitted or called too late the prescaler write is silently ignored
- `TIM_EGR_UG` (update generation) re-loads PSC/ARR from shadow registers; if omitted, the first counter period uses the reset values (prescaler=0) and runs at 84MHz until the first overflow
- TIM5 is on APB1; if APB1 prescaler is 1 (not our config, but double-check CubeMX output) the timer clock is 84MHz not 168MHz, making prescaler=83 give ~500kHz instead of 1MHz

**Test setup**: Read TIM5->CNT via UART or debugger at two points separated by a known real-time delay.
1. Record `t0 = TIM5->CNT`, busy-wait exactly 1ms (using SysTick or DWT), record `t1 = TIM5->CNT`.
2. Expect `t1 - t0 ≈ 1000` (±5).
3. Let the counter run for ~71 seconds and verify it wraps through 0 cleanly (no 16-bit truncation).

**What this clarifies**: Confirms prescaler is applied correctly and the 32-bit counter is ticking at 1MHz with full range.

## Emulation (Renode)

Renode (Antmicro's open-source hardware emulator) supports STM32F405 at the CPU and basic peripheral level, but **cannot currently test our timer-dependent functionality**:

- **Input capture mode**: Explicitly not supported in Renode's `STM32_Timer.cs` model
- **Timer TRGO master/slave sync**: Register fields are stubbed but not functional (Renode issues #606, #618 — open since 2024, no maintainer interest in merging community fixes)
- **PWM output to GPIO**: Timer channel-to-pin routing is not wired in the platform description

All three gaps align exactly with the three hardware features we depend on most. Community forks exist with partial TRGO support but are not merged to mainline.

**Where Renode could help later**: UART protocol testing, GPS parsing, gyroscope SPI/I2C data processing, scheduler logic — anything not dependent on advanced timer features. Revisit when the ARM cross-compilation toolchain is set up.

**For timer/capture validation**: Use oscilloscope + logic analyzer per the hardware validation tests above. This is faster and more reliable than emulation for timing-critical peripheral behavior.
