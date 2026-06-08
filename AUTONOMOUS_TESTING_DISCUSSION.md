# Autonomous Hardware Testing - Discussion Topics

## Vision

Enable Claude Code to autonomously test ESP32-S3 firmware against real hardware,
using logic analyzers as its "eyes" and serial ports as its "hands". Physical
setup changes are costly (human time, rare availability), so Claude Code must
maximize what it can test on the current setup. When a setup change would unlock
significant value, Claude Code ranks and suggests it — but the default mode is
to creatively test everything possible with what's already wired.

---

## 1. Infrastructure & Tooling Setup

### 1.1 ESP-IDF CLI Toolchain
- **Owner: Human** — ESP-IDF installation, USB port mapping, udev rules
- Can we run `idf.py build && idf.py flash` from CLI without interaction?
- **Serial monitor**: `idf.py monitor` vs `minicom` vs `picocom` — comparison:

  | Tool | Setup | Token bloat | Debug info | Docs/community | Scriptability |
  |------|-------|-------------|------------|----------------|---------------|
  | `idf.py monitor` | Zero (bundled with ESP-IDF) | Higher — adds color codes, timestamps, header | ESP-IDF crash decoder (backtraces → source lines) | Excellent (official ESP-IDF docs) | Moderate — needs `idf.py` env, harder to timeout/kill cleanly |
  | `minicom` | `apt install minicom`, configure baud/port | Low — raw serial | None | Good (decades of use, many guides) | Moderate — config file or flags, capture-to-file built in |
  | `picocom` | `apt install picocom`, just flags | Lowest — minimal, raw | None | Decent (simpler tool, less docs) | Best — no config file, easy to pipe, clean kill with timeout |

  **Recommendation**: Start with `idf.py monitor` (zero setup, crash decoding useful during development). Switch to `picocom` for automated test capture if token bloat or scripting becomes a pain — it's a one-line change.

- **Experiment timeout**: Hard max of a few minutes to prevent stuck tests. Additionally, Claude Code should estimate expected experiment duration during design and set a tighter per-experiment timeout. If a test runs unexpectedly long, it can restructure (fewer samples, simpler scenario) rather than just waiting for the hard limit

### 1.2 sigrok-cli Setup
- Installation: from package manager (`apt install sigrok-cli`)
- **Owner: Human** — Driver identification (`fx2lafw` likely), device scanning (`sigrok-cli --scan`), simultaneous analyzer investigation
- Channel naming and mapping: which physical probe = which channel?
- **Sample rate**: Default 100kHz (safe for PWM/ultrasound). Per-experiment override when needed (e.g., SPI needs MHz range). Min ESC pulse is 1ms → 10kHz would suffice, but 100kHz gives good precision headroom
- **Output format**: CSV — simple to parse, good enough for our volumes. Switch only if it becomes an issue
- **Trigger configuration**: Refers to sigrok-cli's hardware trigger capability (e.g., start capture on rising edge of a channel). Useful to avoid capturing dead time before the signal of interest. Per-experiment decision
- **Capture mode**: Sample-count-based (e.g., `--samples 100000`) with a hard timeout. Statistically cleaner than duration-based — we know exactly how many samples we get. Claude Code calculates sample count from desired measurement cycles × samples-per-cycle

### 1.3 USB Device Management
- With 2 ESP32-S3s + 2 logic analyzers = 4+ USB devices
- Stable device identification (by serial number, USB path, or udev rules)
- Script to enumerate and identify all connected devices
- Potential USB bandwidth concerns with simultaneous use

### 1.4 USB Camera
- **Decision: Not including in initial setup.** The logic analyzer + serial monitor combination covers all signal verification needs. LED state can be inferred from GPIO captures. Adding a camera introduces USB bandwidth contention (already at 4+ devices), driver complexity, and image analysis overhead for marginal benefit. Can revisit if a concrete use case arises that signals alone can't cover.

---

## 2. Instruction Files Architecture

### 2.1 Files We Need to Create/Modify

| File | Purpose | When Updated |
|------|---------|--------------|
| `CLAUDE.md` | Add hardware testing instructions, device paths, available setups | After each setup change |
| `hardware/PRIORITIES.md` | Ranked uncertainty list (criticality × uncertainty) | Continuously by Claude Code |
| `hardware/BREADBOARD_WISHLIST.md` | Desired physical setups with justification | Continuously by Claude Code |
| `hardware/CURRENT_SETUP.md` | What is actually wired right now | After human makes changes |
| `hardware/LEARNINGS.md` | Accumulated knowledge from hardware tests | After each test session |
| `.claude/skills/flash/SKILL.md` | Skill: build + flash firmware to specific ESP32 | Once, refined over time |
| `.claude/skills/capture/SKILL.md` | Skill: run logic analyzer capture | Once, refined over time |
| `.claude/skills/hw-test/SKILL.md` | Skill: full test cycle (flash + capture + analyze) | Once, refined over time |
| `.claude/skills/hw-loop/SKILL.md` | Skill: autonomous test loop | Once, refined over time |
| `hardware/scripts/` | Shell scripts for device interaction | As needed |

### 2.2 CLAUDE.md Additions Needed
- Device path mapping (which USB = which device)
- Available hardware inventory
- Current breadboard setup description
- How to flash, capture, analyze
- Safety constraints (max current, no motors, etc.)
- When to escalate to human vs. proceed autonomously

### 2.3 Skill Files Design
- `/flash` — Build and flash a specific firmware to a specific ESP32-S3
- `/capture` — Run sigrok-cli with specific parameters, return parsed data
- `/hw-test` — Orchestrate: flash test firmware → capture signals → analyze results
- `/hw-loop` — Continuous loop: pick highest priority uncertainty → test it → update priorities

**Status: Deferred.** These are suggestions, not settled designs. Build the manual workflow first (Phase 1-2), then extract skills from what actually works.

### 2.4 Potential Agent Files
- **Status: YAGNI.** A dedicated hardware testing agent could keep context separate, but adds complexity we don't need yet. Revisit only if hardware testing context demonstrably crowds out firmware development context.

---

## 3. The Priority/Uncertainty Tracking System

**Live document: `hardware/PRIORITIES.md`** — Claude Code reads and updates this during testing.

Only genuine uncertainties belong here — things we don't know and want to investigate. Known requirements (like the HC-SR04 voltage divider) go in `hardware/SETUP_REQUIREMENTS.md`.

### 3.1 What Goes In the Priority List
Each entry needs:
- **ID**: Unique identifier for cross-referencing
- **Description**: What we're uncertain about
- **Criticality**: How bad is it if this is wrong? (1-5)
- **Uncertainty**: How confident are we it works? (1-5, 5 = no idea)
- **Priority Score**: Criticality × Uncertainty (filled in manually)
- **Status**: untested / partially-verified / verified / failed
- **Notes**: Context, how to test, evidence links

### 3.2 Initial table populated
See `hardware/PRIORITIES.md` for the live table. Initial population done from code review — 22 entries across 7 categories. Top priorities (score ≥ 20): GYRO-001 (SPI communication), ESC-001 (timer frequency), ESC-002 (pulse range), GYRO-002 (SPI clock), US-001 (trigger-capture sync).

Known requirements (like HC-SR04 voltage divider) separated into `hardware/SETUP_REQUIREMENTS.md`.

### 3.3 Format
**Decision: Markdown table.** Human-readable, Claude can parse it, no tooling needed. Priority score filled in manually (criticality × uncertainty).

---

## 4. Breadboard Wishlist System

**Live document: `hardware/BREADBOARD_WISHLIST.md`**

### 4.1 Design Principles
- **Setup changes are expensive** — human time is the scarcest resource
- Maximize testable items per setup (minimize rewiring)
- Claude Code's default: test everything possible with current setup first
- Only suggest a new setup when the value score justifies the human cost
- Leave room for expansion without full rewiring

### 4.2 Setups
**Live document: `hardware/BREADBOARD_WISHLIST.md`** — 4 setups designed, prioritised by value score:

| Setup | Value | Effort | Key Priorities Covered |
|-------|:-----:|--------|----------------------|
| A: ESC PWM + Trigger | 80 | ~10 min | ESC-001, ESC-003, US-002, MCPWM-001/002, GPIO-001 |
| B: Ultrasound Echo | 72 | ~20 min | US-001, US-004, US-003, US-005, GPIO-002 |
| C: SPI Gyroscope | 61 | ~15 min | GYRO-001, GYRO-002, GYRO-003 |
| D: Integration | 16 | ~5 min | SYS-001 |

Setups build on each other: A is the foundation, B extends A, C can extend A or B, D combines all.

---

## 5. The Autonomous Testing Loop

### 5.1 Loop Structure
```
while (priorities_exist):
    1. Read PRIORITIES.md — find highest-priority testable item
    2. Read CURRENT_SETUP.md — check if current setup can test it
    3. If not testable with current setup:
       a. Update BREADBOARD_WISHLIST.md with needed setup
       b. Think creatively — can a partial test still reduce uncertainty?
       c. Move to next priority that IS testable
       d. Only as last resort: suggest setup change (with value justification)
    4. Write/select test firmware for this priority item
    5. Build firmware (idf.py build)
    6. Flash to ESP32-S3 (idf.py flash)
    7. Configure logic analyzer capture
    8. Run test (may involve serial commands to trigger behavior)
    9. Capture logic analyzer data
    10. Parse and analyze captured data
    11. Compare against expected values
    12. Update PRIORITIES.md with results
    13. Update LEARNINGS.md with new insights
    14. Decide: retest, move to next priority, or escalate
```

### 5.2 Test Firmware Strategy

**Decision: Deferred until first actual test.** Write the first test firmware as we need it for the first Setup A capture, then see whether a dedicated `test_firmware/` directory or test modes in main firmware feels cleaner. Picking before we know is locking in before we have data. Initial lean is dedicated minimal firmwares (one file per concern, easier to reason about), but won't commit to a structure until the second one exists and a pattern is visible.

### 5.3 Test Pass Criteria

Each test measures a specific quantity (frequency, pulse width, voltage, clock rate). A capture produces N samples of that quantity. Two separate pass criteria apply:

**Accuracy** — does the measured value match what it should be?
- Rule: `|mean(samples) - target| < accuracy_tolerance`
- `target` is always external — datasheet, `config.h` theoretical calculation, or downstream system requirement. Never derived from the measurement itself.
- Default `accuracy_tolerance`: ±1% for digital timing (PWM, SPI clock); datasheet number when available; if neither, flagged in the test plan for human approval before first run.

**Jitter / stability** — is the measurement consistent across samples in the same capture?
- Rule: `std(samples) < jitter_tolerance` (or `std/mean < relative_jitter_tolerance` for periodic signals)
- Usually no datasheet number. First capture establishes the floor; tolerance is set above it (e.g., `2 × baseline_std`). Future captures pass if jitter doesn't increase materially.

"Learn from first capture" applies to **jitter only**, never to accuracy. `LEARNINGS.md` records both the target and the measured value (accuracy + jitter) for each test, so future captures compare against the same baseline.

### 5.4 Escalation & Status

Claude Code escalates to the human only when the physical world contradicts the model. Software puzzles and test failures stay in the priority list — Claude does not interrupt the human for them.

**Escalate immediately** (stop and ask):
- No signal where a wire is supposed to exist (channel flat, but PRIORITIES expects activity)
- Voltage out of expected range on any measured pin
- USB device disappeared mid-session (analyzer or ESP32 dropped off the bus)
- Anything that could damage hardware if continued

**Mark stuck and continue** (no human interruption):
- Test ran but result is uninterpretable
- Test ran, result wrong, root cause unclear after reasonable investigation
- No need to count iterations — recognize when no concrete next action exists, then move on

When marking stuck, the PRIORITIES.md entry gets:
- `status: stuck`
- Notes detailing what was tried, what was observed, what's uncertain, and what would unblock (known-good sensor swap? human inspection of wiring? more knowledge about the device?)

Then Claude moves to the next testable priority. Human reviews stuck items during check-ins.

**Failed vs stuck — concrete examples:**

- **Failed**: ESC-001 (PWM at 50Hz). Captured 100 PWM periods, mean frequency 40Hz, std negligible. Investigated: the prescaler in `ESCController::setup()` divides by 100, not 80. Status: `failed` with diagnostic. Fix is a code change. Re-test after fix.
- **Stuck**: US-001 (trigger-to-capture sync). Trigger pulse visible on analyzer, but firmware never logs a capture event. Tried 3 target distances, re-seated the ground wire, verified pin assignment. No capture event ever observed. Don't know if it's misconfigured sync, broken sensor, or echo-pin damage. Status: `stuck`. Unblockers listed: known-good sensor swap, human wiring inspection.

Distinguishing question: *do I have a concrete next action?* If yes (code fix, config tweak) → `failed`. If no → `stuck`.

**Overlap rules** (since the user flagged the ambiguity):
- `untested + stuck`: doesn't apply — if you haven't tried, it's `untested`. `stuck` implies an attempt was made.
- `partially-verified + stuck`: keep `partially-verified` when some sub-check genuinely passes. Notes call out which sub-checks are stuck.
- `failed + stuck`: when "no concrete next action" applies, `stuck` wins. `failed` is reserved for "I know the bug and the fix".

---

## 6. sigrok-cli Deep Dive

### 6.1 Key Capabilities for Our Use Case
- **Protocol decoding**: Can decode SPI, I2C, UART directly
- **Edge counting**: Measure frequency from edge-to-edge timing
- **Pulse width measurement**: Critical for PWM verification
- **Multi-channel correlation**: See timing relationships between signals
- **CSV export**: Machine-readable output for Claude Code analysis

### 6.2 Example Commands We'll Need
```bash
# Basic capture: 8 channels, 1MHz sample rate, 1 second
sigrok-cli -d fx2lafw -c samplerate=1M --samples 1000000 -O csv

# Capture with trigger on channel D0 rising edge
sigrok-cli -d fx2lafw -c samplerate=1M --triggers D0=r --samples 1000000 -O csv

# Capture and decode UART
sigrok-cli -d fx2lafw -c samplerate=1M --samples 1000000 \
  -P uart:baudrate=115200:rx=D0

# Capture and decode SPI
sigrok-cli -d fx2lafw -c samplerate=8M --samples 8000000 \
  -P spi:clk=D0:mosi=D1:miso=D2:cs=D3
```

### 6.3 Sample Rate Considerations
- ESC PWM at 50Hz: even 10kHz sample rate is overkill (200 samples/cycle)
- Ultrasound trigger: 10µs pulse needs ≥200kHz (2 samples minimum)
- SPI at MHz speeds: needs full 24MHz or close to it
- Higher sample rate = more data = longer analysis time
- Choose sample rate per test, not globally

### 6.4 Analysis Scripts
- Parse CSV output: timestamp + channel states
- Detect edges (transitions 0→1, 1→0)
- Measure periods between edges
- Calculate frequency and duty cycle
- Could be Python scripts or even inline bash + awk
- Or Claude Code could analyze raw CSV directly

---

## 7. Two-ESP32 Strategy

### 7.1 Why Two ESP32-S3s?
- **ESP32 #1**: Device Under Test (DUT) — runs the firmware being tested
- **ESP32 #2**: Test Controller — could generate stimulus signals
- Example: ESP32 #2 simulates HC-SR04 echo responses with known timing
- Example: ESP32 #2 acts as UART peer for communication testing
- Example: ESP32 #2 generates SPI responses pretending to be LSM9DS1

### 7.2 ESP32-as-Signal-Generator
- More precise timing than logic analyzer can provide
- Can simulate sensor responses with known values
- Allows testing without actual sensors connected
- Creates a fully software-controlled test environment

### 7.3 Discussion Points
- Is this worth the complexity?
- When is a real sensor better than a simulated one?
- How to flash and coordinate two ESP32s simultaneously?
- USB port management becomes more critical

---

## 8. Safety Considerations

### 8.1 Electrical Safety
- No actual motors connected (ESC outputs go to logic analyzer only)
- Current limiting: logic analyzer inputs are high-impedance
- Voltage levels: ESP32-S3 is 3.3V, HC-SR04 echo is 5V — NEED LEVEL SHIFTER?
- Short circuit prevention: careful wiring, no loose wires
- USB power limits: each ESP32 draws ~300mA from USB

### 8.2 HC-SR04 Voltage Mismatch — CRITICAL
- HC-SR04 operates at 5V
- ESP32-S3 GPIO is 3.3V (NOT 5V tolerant)
- Echo pin returns 5V signal — will damage ESP32 without protection
- Solutions: voltage divider (2 resistors), level shifter, or 3.3V HC-SR04 variant
- THIS NEEDS DISCUSSION BEFORE ANY ULTRASOUND TESTING

### 8.3 Software Safety
- Claude Code should never flash firmware that could damage hardware
- All test firmwares should have watchdog timers
- Serial output should confirm test state
- Logic analyzer captures should be validated before analysis

---

## 9. Learnings & Knowledge Accumulation

### 9.1 Two Distinct Knowledge Files

Hardware testing generates two fundamentally different kinds of knowledge. They have different purposes, different growth patterns, and different consumers within a session. We keep them in separate files.

#### `hardware/LEARNINGS.md` — System knowledge (constructive)

Factual observations about the physical system. Measurements, characteristics, behaviors discovered through testing. This file only grows — verified measurements don't become irrelevant.

**Read when**: planning an experiment, choosing expected values, setting tolerances.

**Example entries:**
- "ESC PWM measured at 49.97Hz (expected 50Hz) — within 0.06%, acceptable"
- "HC-SR04 trigger-to-echo minimum latency is 450µs, not the 400µs assumed in config"
- "MCPWM channels 0-3 show 2µs cross-channel jitter when all active simultaneously"
- "LSM9DS1 WHO_AM_I register returns 0x68 as expected, SPI working at 4MHz"
- "GPIO 12 has weak pullup — signal doesn't go fully low without external pulldown"

**Categories:**
1. Timing: actual vs expected characteristics
2. Signal integrity: noise, ringing, cross-talk
3. Device-specific: pin behaviors, power draw, quirks
4. Calibration: measured values that feed back into config.h

#### `scripts/claude/known_issues.md` — Process failures (defensive)

Problems that broke a workflow and their fixes. Things Claude hit, debugged, and resolved. Should shrink over time as problems get encoded into scripts or permanently fixed.

**Read when**: something breaks, before retrying a failed operation.

**Example entries:**
- "ESP32 not responding after flash" → USB port reset needed → `scripts/claude/reset_usb.sh`
- "sigrok capture returns 0 bytes" → wrong device when two analyzers connected → specify serial number
- "idf.py monitor hangs on exit" → needs Ctrl+] which Claude can't send → use `timeout` wrapper

#### Why separate, not merged

- **Different consumers**: LEARNINGS informs experiment planning; known_issues is a troubleshooting index
- **Different lifecycles**: LEARNINGS only grows; known_issues should shrink as fixes become scripts
- **Different locations**: LEARNINGS lives with hardware state (`hardware/`); known_issues lives with the scripts it references (`scripts/claude/`)
- **Merged = noisy**: "USB reset needed" next to "PWM is 49.97Hz" doesn't help anyone

**CLAUDE.md and skills must ensure both are read at the right time.** CLAUDE.md should instruct: "Before hardware work, read `scripts/claude/known_issues.md` and `hardware/LEARNINGS.md`." Skills that involve hardware should include these reads in their preamble.

### 9.2 How Knowledge Feeds Back
- LEARNINGS updates priority scores (more/less uncertain after testing)
- LEARNINGS informs tolerance thresholds and expected values
- LEARNINGS feeds back into config.h when measured values differ from assumptions
- known_issues drives script creation in `scripts/claude/`
- Both inform breadboard wishlist (better setup designs)
- Stable knowledge gets promoted to CLAUDE.md (permanent project context)

### 9.3 Initial Learnings/Instructions to Add (Prioritized)

**High Priority — Add Before First Hardware Test:**
1. Device path mapping and identification procedure
2. sigrok-cli exact command syntax for our analyzers
3. Flash procedure with exact commands and expected output
4. Serial monitor capture procedure
5. Safety constraints (voltage levels, current limits)

**Medium Priority — Add After First Successful Test:**
6. Signal analysis procedures (how to interpret captures)
7. Tolerance thresholds for pass/fail decisions
8. Test firmware templates and patterns
9. Error recovery procedures (reset ESP32, reconnect USB)

**Lower Priority — Add As System Matures:**
10. Multi-component test coordination procedures
11. Statistical analysis thresholds (how many samples needed)
12. Performance benchmarking procedures
13. Regression test library management

---

## 10. Concrete Next Steps — Discussion Sequence

These are the topics we should discuss in order, each building on the previous:

### Phase 0: Environment Discovery
- [ ] What OS is the development computer running?
- [ ] Is ESP-IDF already installed? Version?
- [ ] Are the ESP32-S3s already recognized by the OS?
- [ ] Can we run `sigrok-cli --scan` and see the logic analyzers?
- [ ] What text editor / IDE is being used alongside Claude Code?

### Phase 1: Basic Connectivity (Get One Signal)
- [ ] Identify USB devices (`lsusb`, `ls /dev/ttyUSB*`)
- [ ] Install sigrok-cli if needed
- [ ] Connect one logic analyzer, verify `sigrok-cli --scan`
- [ ] Connect one ESP32-S3, verify flash works
- [ ] Wire ONE GPIO pin to ONE logic analyzer channel
- [ ] Flash simple GPIO toggle firmware
- [ ] Capture and verify we see the toggling signal
- [ ] **This is the "hello world" of the entire system**

### Phase 2: PWM Verification
- [ ] Flash ESC controller firmware (or PWM test firmware)
- [ ] Capture PWM output on logic analyzer
- [ ] Verify frequency (50Hz) and duty cycle
- [ ] Test multiple throttle values
- [ ] Write analysis script

### Phase 3: Ultrasound Testing
- [ ] Discuss HC-SR04 voltage level issue (5V vs 3.3V)
- [ ] Design voltage divider circuit
- [ ] Wire HC-SR04 + voltage divider
- [ ] Logic analyzer on trigger + echo pins
- [ ] Flash ultrasound test firmware
- [ ] Capture and verify trigger pulse width (10µs)
- [ ] Verify echo capture timing

### Phase 4: SPI / Gyroscope
- [ ] Wire LSM9DS1 to ESP32-S3 (SPI)
- [ ] Logic analyzer on SPI bus
- [ ] Flash WHO_AM_I register read firmware
- [ ] Capture and decode SPI transaction
- [ ] Verify register value matches datasheet

### Phase 5: Full Autonomous Loop
- [ ] All instruction files written and validated
- [ ] All skill files tested and working
- [ ] Priority system populated with real items
- [ ] Current setup documented
- [ ] Claude Code can run full test cycle without human intervention
- [ ] Escalation paths tested

---

## 11. Open Questions for Discussion

### Technical
1. Do we write test firmwares in a separate directory or as build targets in the main project?
2. Should logic analyzer captures be committed to git or stored ephemerally?
3. How do we handle ESP32 resets between tests (software reset via serial, or hardware)?
4. What sample rate is actually reliable on these logic analyzers at 8 channels?
5. Can sigrok-cli protocol decoders output machine-parseable format?

### Process
6. How much autonomy should Claude Code have? (flash without asking? Only analyze?)
7. Should there be a "dry run" mode that plans but doesn't execute?
8. How to handle long-running captures (>10 seconds)?
9. Should we maintain a test result history/database?
10. How to coordinate when human is making physical changes?

### Architecture
11. Should hardware test infrastructure live in this repo or a separate one?
12. How to keep hardware test code from cluttering the main firmware codebase?
13. Should there be a `hardware/` top-level directory for all of this?
14. How to version-control breadboard setups? (photos? ASCII art? both?)

---

## 12. Risk Assessment

| Risk | Impact | Likelihood | Mitigation |
|------|--------|------------|------------|
| 5V HC-SR04 echo damages ESP32 GPIO | High | High (if unwired) | Voltage divider mandatory |
| Wrong USB device flashed/captured | Medium | Medium | Stable device naming via udev |
| Logic analyzer sample rate too low | Low | Low | Choose per-test, verify first |
| sigrok-cli incompatible with analyzer | High | Low | Test in Phase 1 |
| ESP32 enters bad state, needs manual reset | Medium | Medium | Watchdog timer in all firmware |
| USB bandwidth issues with 5 devices | Medium | Low | Separate USB buses if possible |
| Claude Code misinterprets signal data | Medium | Medium | Cross-validate with known signals |
| Test firmware has bugs masking real issues | High | Medium | Keep test FW minimal and reviewed |

---

## 13. Autonomous Tooling Infrastructure

### 13.1 Problem

Long autonomous sessions surface recurring problems — USB reconnection quirks, flash timing issues, sigrok edge cases, serial monitor hangs. Each time Claude Code solves one, the fix lives only in that session's context. Next session, same problem, same debugging. This is especially costly in hardware testing where a single retry loop can burn minutes of wall-clock time.

### 13.2 Two-Folder Script Architecture

Split scripts into two directories with a clear ownership boundary:

```
scripts/
├── base/              # Human-maintained. Claude NEVER edits.
│   ├── build_and_flash.sh
│   ├── monitor.sh
│   └── ...
├── claude/            # Claude-maintained. Created, improved, deleted freely.
│   ├── known_issues.md
│   └── (scripts appear organically as problems recur)
└── README.md          # Explains the split and rules
```

**Rules:**
- `scripts/base/` is read-only for Claude. These are the known-good fallbacks. Human reviews and promotes scripts from `claude/` → `base/` when they've proven stable.
- `scripts/claude/` is Claude's workspace. When a problem is solved and might recur, Claude writes a script here. No permission needed, no review gate.
- When both folders have a script for the same task, Claude prefers `scripts/claude/` but falls back to `scripts/base/` if the improved version fails.

**Why this works:**
- Safety net: worst case, `base/` always works
- Zero-friction learning: Claude can write scripts without a review cycle blocking progress
- Gradual promotion: battle-tested `claude/` scripts get promoted to `base/` during human check-ins
- Clean separation: human can `ls scripts/claude/` to see what Claude has been dealing with

### 13.3 Known Issues Log

A structured file at `scripts/claude/known_issues.md` where Claude logs problems and their solutions. Format needs to stay parseable but compact — the log is context that future sessions read at startup, so it can't grow unboundedly.

**Entry structure:**
```markdown
### [SHORT-ID] One-line description
- **Symptom**: What went wrong
- **Cause**: Why it happened
- **Fix**: What resolved it
- **Script**: `scripts/claude/fix_xyz.sh` (if one was written)
- **Occurrences**: 1
```

**Lifecycle rules (to prevent explosion — details TBD):**
- New problems get logged with `Occurrences: 1`
- If a problem recurs, increment the count
- When `Occurrences` hits a threshold (2? 3?), Claude should encode the fix into a reusable script if one doesn't already exist
- Periodically, entries that haven't recurred in N sessions and have no script get archived or pruned
- Human can mark entries as `resolved-permanently` (e.g., after a hardware fix) to remove them from active context

The exact lifecycle rules — thresholds, archive criteria, format — need further discussion to find the right balance between completeness and context-window cost. The goal is: small enough to read every session, detailed enough to avoid re-debugging.

### 13.4 Future Option: Auto-Dispatch Agent

Not implementing now, but the architecture supports it later. If the known issues log shows clear patterns (same category of problem recurring, multiple entries with scripts), a dedicated agent could:
1. Read and categorize the log
2. Identify clusters of related issues
3. Merge individual fix scripts into robust composite scripts
4. Test the composite scripts
5. Propose promotion to `scripts/base/`

This only makes sense once the log has enough volume to show patterns — premature before we've run several hardware testing sessions. The two-folder split and the log are the prerequisites; the agent is an optimization on top.

### 13.5 CLAUDE.md Additions

Add to the Development Environment or a new Scripting section in CLAUDE.md:
```
## Scripts

- `scripts/base/` — Human-maintained scripts. DO NOT modify.
- `scripts/claude/` — Your workspace. Write, improve, or delete scripts freely.
- When solving a recurring problem, check `scripts/claude/known_issues.md` first.
- If a fix isn't there, add it. If it recurs, write a script.
- Prefer your scripts over base when available. Fall back to base if yours fail.
```

### 13.6 Open Questions

- [ ] What's the right threshold for "encode into a script"? 2 occurrences? 3?
- [ ] How do we define "session" for occurrence counting? (per Claude Code invocation? per day?)
- [ ] Should the known issues log have a max size / max entries cap?
- [ ] Archive format: separate file (`known_issues_archive.md`)? Or just delete stale entries?
- [ ] Should `scripts/claude/` be `.gitignore`d or committed? (Committing preserves learnings across machines; ignoring keeps the repo clean)
- [ ] How should scripts/claude/ interact with the skill files from Section 2.3? (Skills are the *what to do*, scripts are the *how to do it* — skills could call scripts)

---

*This document should be discussed topic-by-topic. Each resolved discussion
should result in concrete files, scripts, or instructions being created.
The goal is to minimize the number of discussion rounds needed before
Claude Code can run its first autonomous hardware test.*
