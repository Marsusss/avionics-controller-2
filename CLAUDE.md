# ESP32-S3 Drone Avionics Controller

## Purpose

This project implements an ESP-IDF application for a dual-core ESP32-S3 microcontroller serving as an avionics controller for an autonomous quadcopter drone.

### Main Responsibilities

- **Motor Control**: Control motors through classic ESCs using RMT TX
- **Ultrasound Sensors**: Control and read ultrasound sensors using RMT RX and RMT TX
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
│       ├── SensorController/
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
- **No Framework**: Tests are pure compiled C++ scripts
- **Board Independence**: All board-dependent functions are mocked
- **Mock Logging**: Most/all mocks write to a shared `vector<MockEvent>` containing:
  - Function identifier
  - Timing information
  - Input values
  - Output values

This approach enables detailed testing and development without physical hardware.

## Components

### ESCController
Responsible for setting ESC speeds using RMT TX peripheral.

### SensorController
Controls ultrasound sensors. All sensors triggered simultaneously through RMT TX, readings captured through RMT RX.

### GyroscopeReader
Reads gyroscope data for flight stabilization and orientation tracking.

### GPSReader
Reads GPS data for positioning and navigation.

### Scheduler
Manages task execution timing. Uses `time_of_next_required_action` from each component to determine next action or enter light sleep mode if gap is sufficiently large.

## Design Principles

### Performance First
Efficiency is the number one priority:

- **Fixed Size Arrays**: Prefer fixed-size arrays over vectors when practical. Size often determined at compile time.
- **Compact Data Types**: Prioritize smaller variable sizes where appropriate.
- **Maximize Parallelism**: Utilize dedicated hardware (RMT RX/TX, DMA, etc.) to maximize parallel execution.
- **SPI over I2C**: Prefer SPI over I2C for higher throughput when both are available.
- **Integer Arithmetic**: Prefer integer arithmetic over floating-point when feasible.

### Code Quality

- **Compile-Time Constants**: Prioritize compile-time constants over preprocessor macros
- **Iterative Complexity**: Start with simple solutions, gradually develop more complex solutions through iterations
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

### Setup
1. Clone the repository
2. Install ESP-IDF following official documentation
3. Configure ESP-IDF environment variables
4. Build and flash to hardware: `idf.py build flash monitor`
5. Build and run tests: (command TBD during test infrastructure setup)

### Development Without Hardware
The mock system allows full development and testing without physical hardware. The mock event logging system provides verification of timing, sequencing, and parameter correctness.

## CI/CD Pipeline

GitHub Actions pipeline automatically:
- Compiles the project
- Runs all tests
- Reports test results

## Short-Term Plan

- [x] Refine CLAUDE.md
- [ ] Build minimal ESP-IDF project with LED on/off
- [ ] Build minimal custom test script and mock infrastructure
- [ ] Build minimal CI pipeline with package installation
- [ ] Implement ESCController
- [ ] Test ESCController
- [ ] Implement SensorController
- [ ] Test SensorController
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
