# sigrok-cli Notes

Evolving reference for sigrok-cli usage in this project. Not exhaustive — captures what we've learned so far to avoid re-discovering it.

## Our Hardware

- **Analyzer**: fx2lafw-based (cheap Saleae clone, CY7C68013A chip)
- **Max sample rate**: 24 MHz (8 channels), 12 MHz (16 channels)
- **Triggers**: Software only — FX2 chip streams continuously, trigger matching happens on host after USB transfer

## Triggers

Trigger characters per channel:

| Char | Meaning |
|------|---------|
| `0` | Low level |
| `1` | High level |
| `r` | Rising edge |
| `f` | Falling edge |
| `e` | Any edge (older versions use `c`) |

- Multi-channel triggers are AND-only: `--triggers 0=1,1=r` means both must be true
- Sequence triggers: `--triggers 0=010` means channel must go low-high-low
- Always use `--wait-trigger` or pre-trigger data is included in output
- Pre-trigger buffer: `--config capture_ratio=25` keeps 25% of samples from before trigger

Check what your device actually supports:
```bash
sigrok-cli --driver fx2lafw --show
```

## Software Trigger Implications

Since fx2lafw has no hardware trigger logic, the device streams all data over USB and the host matches afterward. This means:
- Milliseconds of latency between condition and "trigger" — but data is captured regardless since the device was already streaming
- Fine for PWM/UART/SPI captures where you just need a window of activity
- For glitch catching, use generous sample counts and capture_ratio

## Common Gotchas

- **No spaces in config**: `--config samplerate=1m` not `--config samplerate = 1m`
- **Triggers go in `-t`**, not `--config`
- **Protocol decoder channels are manual**: `-P uart:rx=0:tx=1`, `-P spi:clk=D0:mosi=D1:miso=D2:cs=D3`
- **Edge char changed between versions**: if `e` doesn't work, try `c` (or vice versa)

## Example Commands

```bash
# Basic capture
sigrok-cli -d fx2lafw -c samplerate=1M --samples 1000000 -O csv

# With trigger and pre-trigger buffer
sigrok-cli -d fx2lafw -c samplerate=1M,capture_ratio=25 \
  --triggers 0=r --wait-trigger --samples 1000000 -o capture.sr

# Decode UART
sigrok-cli -d fx2lafw -c samplerate=1M --samples 1000000 \
  -P uart:baudrate=115200:rx=D0

# Decode SPI
sigrok-cli -d fx2lafw -c samplerate=8M --samples 8000000 \
  -P spi:clk=D0:mosi=D1:miso=D2:cs=D3
```

## Not Yet Verified

Everything above is from research, not hands-on experience. First real usage will be Phase 1 (basic connectivity). Expect corrections.
