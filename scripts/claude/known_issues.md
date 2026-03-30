# Known Issues & Notes

Structured log of problems, solutions, and tooling notes discovered during hardware testing sessions. Future sessions should read this at startup to avoid re-debugging.

---

## sigrok-cli

### [SIGROK-001] Software triggers only on fx2lafw (cheap Saleae clones)
- **Note**: FX2 chip uses GPIF for automated GPIO-to-USB transfers. No trigger logic in the data path. All trigger matching happens on the host after USB transfer
- **Implication**: Milliseconds of latency between trigger condition and capture start. Acceptable for PWM/UART/SPI — the device streams continuously, so data is captured regardless. Just need enough pre-trigger buffer
- **Workaround**: Use `--config capture_ratio=<0-100>` to keep a percentage of samples from before the trigger point. E.g., `capture_ratio=25` keeps 25% pre-trigger

### [SIGROK-002] `--wait-trigger` flag is essential
- **Symptom**: Capture includes all data from start, not just from trigger point
- **Cause**: Without `-w`/`--wait-trigger`, sigrok outputs all samples including pre-trigger data
- **Fix**: Always use `--wait-trigger` when using triggers

### [SIGROK-003] Edge character changed between sigrok versions
- **Symptom**: Trigger silently does nothing
- **Cause**: Older sigrok uses `c` for "any change/edge", newer versions use `e`
- **Fix**: Try the other character. Check `sigrok-cli --driver fx2lafw --show` to confirm supported trigger types

### [SIGROK-004] Always run `--show` first on a new device
- **Command**: `sigrok-cli --driver fx2lafw --show`
- **Why**: Lists exactly which trigger types, sample rates, and channel counts your specific device supports. Avoids silent failures from unsupported features

### [SIGROK-005] Sequence triggers available
- **Note**: Beyond single characters (`r`, `f`, `1`, `0`), you can specify sequences like `010` meaning the channel must go low-high-low before the trigger fires
- **Example**: `--triggers 0=010` waits for a complete pulse on channel 0

### [SIGROK-006] Multi-channel triggers are AND-only
- **Note**: When specifying multiple channels in `--triggers`, all conditions are AND'd together. No OR logic between channels
- **Example**: `--triggers 0=1,1=r` fires only when channel 0 is high AND channel 1 has a rising edge
- **Implication**: Cannot trigger on "channel 0 high OR channel 1 rising" — would need two separate captures

### [SIGROK-007] Config syntax gotcha
- **Symptom**: Config silently ignored or error
- **Fix**: No spaces around `=` in `--config` values. Use `--config samplerate=1m` not `--config samplerate = 1m`

### [SIGROK-008] Trigger vs config confusion
- **Symptom**: Trigger conditions have no effect
- **Cause**: Trigger conditions placed in `--config` instead of `-t`/`--triggers`
- **Fix**: Triggers go in `-t`/`--triggers`, not `--config`

### [SIGROK-009] fx2lafw max sample rates
- **8 channels**: 24 MHz max
- **16 channels**: 12 MHz max

### [SIGROK-010] Protocol decoder channel mapping is manual
- **Note**: sigrok-cli does not auto-match channel names to decoder inputs. Must explicitly map them
- **Example**: `-P uart:rx=0:tx=1`, `-P spi:clk=D0:mosi=D1:miso=D2:cs=D3`
