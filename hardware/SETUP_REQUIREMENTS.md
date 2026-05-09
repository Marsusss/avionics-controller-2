# Hardware Setup Requirements

Known requirements for physical breadboard setups. These are not uncertainties — they are things we know must be done correctly for the system to work safely.

---

## Voltage Level Protection

### HC-SR04 Echo → ESP32-S3 (MANDATORY)
- HC-SR04 echo pin outputs **5V** signal
- ESP32-S3 GPIO is **3.3V** and is **NOT 5V tolerant**
- Connecting directly **will damage the ESP32**
- **Solution**: Voltage divider on each echo line (2 resistors per sensor)
  - 1kΩ in series + 2kΩ to ground gives ~3.3V from 5V
  - Or use a dedicated level shifter module
- Applies to echo pins: GPIO 9, 10, 11, 12 (per current config.h)
- Trigger pin (GPIO 5) is output from ESP32 at 3.3V — HC-SR04 accepts 3.3V trigger, no protection needed

## ESP32-S3 Pin Restrictions

### Strapping Pins — Do Not Use
These pins control boot mode during reset. External loads can cause wrong boot mode.
- **GPIO 0**: Boot mode select
- **GPIO 3**: JTAG signal select
- **GPIO 45**: VDD_SPI voltage select
- **GPIO 46**: Boot mode / ROM log select

### Reserved Pins — Do Not Use
- **GPIO 19, 20**: USB-JTAG (disabling removes USB debug)
- **GPIO 26-32**: SPI flash
- **GPIO 33-37**: Octal flash/PSRAM (on R8/R8V variants)

### Current Pin Allocation (from config.h)

| Pin | Function | Notes |
|-----|----------|-------|
| 1 | ESC motor 1 | MCPWM output |
| 2 | ESC motor 2 | MCPWM output |
| 6 | ESC motor 3 | MCPWM output |
| 7 | ESC motor 4 | MCPWM output |
| 5 | Ultrasound trigger | MCPWM output (shared, all sensors) |
| 9 | Ultrasound echo 1 (Front) | MCPWM capture input — needs 5V→3.3V divider |
| 10 | Ultrasound echo 2 (Back) | MCPWM capture input — needs 5V→3.3V divider |
| 11 | Ultrasound echo 3 (Left) | MCPWM capture input — needs 5V→3.3V divider |
| 12 | Ultrasound echo 4 (Right) | MCPWM capture input — needs 5V→3.3V divider |
| 48 | LED | Status indicator |
| TBD | LSM9DS1 SPI (MOSI, MISO, SCK, CS) | Not yet assigned |
| TBD | GPS UART (TX, RX) | Not yet assigned |

## Power

- ESP32-S3 draws ~300mA from USB
- HC-SR04 draws ~15mA each (×4 = 60mA)
- LSM9DS1 draws ~5mA
- Total well within USB 500mA limit, but watch for voltage sag under load

## Logic Analyzer Connections

- Logic analyzer inputs are high-impedance — safe to connect in parallel with any signal
- Connect analyzer ground to ESP32 ground (shared reference)
- Keep probe wires short to minimize noise at higher sample rates
