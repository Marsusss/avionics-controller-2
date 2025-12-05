#ifndef ULTRASOUND_SENSOR_CONTROLLER_H
#define ULTRASOUND_SENSOR_CONTROLLER_H

#include <cstdint>
#include "../../config.h"  // For NUM_ULTRASOUND_SENSORS and timing constants

// Forward declarations for MCPWM types
typedef void* mcpwm_timer_handle_t;
typedef void* mcpwm_oper_handle_t;
typedef void* mcpwm_gen_handle_t;
typedef void* mcpwm_cap_timer_handle_t;
typedef void* mcpwm_cap_channel_handle_t;

// Individual HC-SR04 ultrasound sensor representation
struct HC_SR04 {
    uint8_t trigger_pin;                  // GPIO pin for trigger output
    uint8_t echo_pin;                     // GPIO pin for echo input
    mcpwm_oper_handle_t trigger_oper;     // MCPWM operator for trigger
    mcpwm_gen_handle_t trigger_gen;       // MCPWM generator for trigger pulse
    mcpwm_cap_channel_handle_t cap_channel; // Capture channel for echo pin
    uint16_t trigger_to_rise_us;          // Time from trigger to echo rise (us)
    uint32_t last_distance_mm;            // Last measured distance in mm
    char position;                        // Position: F/B/O/U/R/L (0 if unused)
};

class UltrasoundSensorController {
public:
    // Initialize all sensors and configure MCPWM capture/trigger
    void init();

    // Get distance for a specific sensor in millimeters
    // Returns 0 if no valid measurement available
    // NOTE: No bounds checking - will crash on invalid index (intentional)
    uint32_t getDistance(uint8_t sensor_index) const;

    // Get position indicator for a sensor (F/B/O/U/R/L or 0)
    // NOTE: No bounds checking - will crash on invalid index (intentional)
    char getPosition(uint8_t sensor_index) const;

private:
    // Calculate distance from time-of-flight in microseconds
    // Returns distance in millimeters
    uint32_t timeToDistance(uint32_t time_of_flight_us) const;

    // Shared MCPWM timer for all trigger pulses (all trigger at same frequency)
    mcpwm_timer_handle_t trigger_timer;

    // Shared capture timer for all echo captures
    mcpwm_cap_timer_handle_t capture_timer;
};

#endif // ULTRASOUND_SENSOR_CONTROLLER_H
