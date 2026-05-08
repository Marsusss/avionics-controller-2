# ESP32-S3 Drone Avionics Controller

## Collaboration Notes

The user doesn't always have a complete overview of this document. If the user adds redundant comments, references topics already covered, or asks to add something that already exists here — be helpful and point it out. Suggest what to do instead if you think something else would be better.

## Purpose

This project implements an ESP-IDF application for a dual-core ESP32-S3 microcontroller serving as an avionics controller for an autonomous quadcopter drone.

### Main Responsibilities

- **Motor Control**: Control motors through classic ESCs using MCPWM
- **Ultrasound Sensors**: Control and read HC-SR04 ultrasound sensors using MCPWM and MCPWM Capture
- **Gyroscope Reading**: Read gyroscope data for flight stabilization
- **Emergency Landing**: Implement emergency landing features using PID control
- **GPS Reading**: Read GPS data for positioning
- **Main Processor Communication**: Communicate with main processor via UART
- **Motor Instruction Execution**: Execute motor control instructions from main processor

## Project Structure

### Component-Based Architecture

The project follows the standard ESP-IDF component-based structure with enhanced testability for development without physical hardware.

```
project-root/
├── main/
│   ├── main.cpp
│   ├── config.h
│   └── components/
│       ├── ESCController/
│       ├── UltrasoundSensorController/
│       ├── GyroscopeReader/
│       ├── GPSReader/
│       └── Scheduler/
├── test/
│   └── (mirrors main/ structure)
├── mocks/
└── CMakeLists.txt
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

Tests compile as native C++ (no ESP-IDF needed) for fast iteration.

## Components

### ESCController
Controls ESC speeds using MCPWM peripheral. MCPWM chosen over RMT TX for motor control (purpose-built hardware, frees RMT for sensors, 12 outputs vs 4).

### UltrasoundSensorController
Controls HC-SR04 ultrasound sensors. Triggers generated via MCPWM, echo capture via MCPWM Capture. All sensors triggered simultaneously.

### GyroscopeReader
Reads gyroscope data for flight stabilization and orientation tracking.

### GPSReader
Reads GPS data for positioning and navigation.

### Scheduler
Manages task execution timing. Uses `time_of_next_required_action` from each component to determine next action or enter light sleep mode if gap is sufficiently large.

## Design Principles

### Performance First
Efficiency is the number one priority:

- **Fixed Size Arrays**: Prefer `std::array` over vectors when size is known at compile time. Zero overhead vs C arrays, but safer (carries size, works with algorithms, bounds-checked in debug). Use `.data()` when passing to C APIs.
- **Compact Data Types**: Prioritize smaller variable sizes where appropriate.
- **Maximize Parallelism**: Utilize dedicated hardware (RMT RX/TX, DMA, etc.) to maximize parallel execution.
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

Example configuration parameters:
- Number of motors/ESCs
- Sensor pin assignments
- Timing constants
- Buffer sizes
- UART communication parameters

## Communication

### UART Protocol
The ESP32-S3 communicates with the main processor via UART. Protocol details to be defined during implementation phase.

## Development Environment

### Prerequisites
- ESP-IDF (version TBD during setup)
- C++ compiler for native test compilation
- Git for version control
- clang-format-18, clang-tidy-18 (for code formatting and linting)

### Setup
1. Clone the repository
2. Install ESP-IDF following official documentation
3. Configure ESP-IDF environment variables
4. Install pre-commit hook: `git config core.hooksPath .githooks`
5. Build and flash to hardware: `idf.py build flash monitor`
6. Build and run tests: `cd test && ./build_and_run.sh`

### Code Quality Tools
- **clang-format**: Auto-formats C++ code. Config in `.clang-format`. Runs automatically via pre-commit hook on staged files.
- **clang-tidy**: Static analysis for bugs and modernization. Config in `.clang-tidy`. Run manually: `./check_tidy.sh`
- **EditorConfig**: `.editorconfig` provides consistent indentation/line endings across editors.
- **Pre-commit hook**: Install once with `git config core.hooksPath .githooks` — auto-formats all staged C++ files before each commit.

## Scripts

- `scripts/base/` — Human-maintained scripts. DO NOT modify.
- `scripts/claude/` — Your workspace. Write, improve, or delete scripts freely.
- `scripts/claude/known_issues.md` — Structured log of hardware/tooling problems and solutions. Read this when starting hardware work. Add entries when you solve new problems.
- When solving a recurring problem, check `scripts/claude/known_issues.md` first.
- If a fix isn't there, add it. If it recurs, write a script.
- Prefer your scripts over base when available. Fall back to base if yours fail.

## Hardware Testing

Before any hardware work, read these two files:
- `scripts/claude/known_issues.md` — what broke before and how to fix it
- `hardware/LEARNINGS.md` — what we've measured and observed about the physical system

Reference documentation:
- `hardware/sigrok.md` — sigrok-cli usage notes for our logic analyzers

## CI/CD Pipeline

GitHub Actions (Ubuntu 24.04) runs on every push/PR:
- **test**: Compiles and runs tests with sanitizers and strict warnings
- **format**: Checks all C++ files are clang-formatted (pinned to v18)
- **lint**: Runs clang-tidy static analysis on component source files

## PR Review

Read PR comments: `scripts/pr-comments.sh <PR_NUMBER>` (shows only new/unhandled comments).
- Show all (including handled): `scripts/pr-comments.sh <PR_NUMBER> all`
- List changed files: `scripts/pr-comments.sh <PR_NUMBER> files`
- Read one comment: `scripts/pr-comments.sh <PR_NUMBER> <COMMENT_ID>`
- Mark as handled: `scripts/pr-comments.sh <PR_NUMBER> ack <ID> [<ID>...]`
- Auth: uses `gh api` if available, else `GITHUB_TOKEN`, else unauthenticated (60 req/hr — will hit rate limits)

## Short-Term Plan

- [x] Refine CLAUDE.md
- [x] Build minimal ESP-IDF project with LED on/off
- [x] Build minimal custom test script and mock infrastructure
- [x] Build minimal CI pipeline with package installation
- [x] Implement ESCController
- [x] Test ESCController
- [x] Implement UltrasoundSensorController
- [ ] Test UltrasoundSensorController
- [ ] Implement GyroscopeReader
- [ ] Test GyroscopeReader
- [ ] Implement GPSReader
- [ ] Test GPSReader
- [ ] Implement Scheduler
- [ ] Test Scheduler
- [ ] Implement emergency landing features
- [ ] Integration testing
- [ ] Hardware validation

---

*This document serves as the foundation and guiding principles for the ESP32-S3 drone avionics controller project. It should be updated as the project evolves.*
