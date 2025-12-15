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
typedef void* mcpwm_sync_handle_t;

// Individual HC-SR04 ultrasound sensor representation
struct HC_SR04 {
    uint8_t echo_pin;                       // GPIO pin for echo input
    mcpwm_cap_channel_handle_t cap_channel; // Capture channel for echo pin
    uint16_t trigger_to_rise_us;            // Time from trigger to echo rise (us)
    uint32_t last_distance_mm;              // Last measured distance in mm
    char position;                          // Position: F/B/O/U/R/L (0 if unused)
};

class UltrasoundSensorController {
public:
    // Initialize all sensors and configure MCPWM capture/trigger (hardware runs continuously)
    void init();

    // Poll all capture channels and update distance measurements
    // Call this when scheduler determines sufficient time has elapsed for echoes to return
    // Typically call ~30ms after trigger pulse
    void updateDistances();

    // Get the absolute time (in microseconds) when this component needs service
    // Returns time when distances should be read (before next trigger cycle)
    uint64_t getTimeOfNextRequiredAction() const;

    // Get distance for a specific sensor in millimeters
    // Returns 0 if no valid measurement available
    // NOTE: No bounds checking - will crash on invalid index (intentional)
    uint32_t getDistance(uint8_t sensor_index) const;

    // Get position indicator for a sensor (F/B/O/U/R/L or 0)
    // NOTE: No bounds checking - will crash on invalid index (intentional)
    char getPosition(uint8_t sensor_index) const;

    // Get calibrated trigger-to-rise time for a sensor in microseconds
    // NOTE: No bounds checking - will crash on invalid index (intentional)
    uint16_t getTriggerToRise(uint8_t sensor_index) const;

private:
    // Capture edge timestamps from multiple channels over one trigger period
    // Waits for one full trigger cycle, then polls all channels
    // Returns number of successful captures
    uint8_t captureEdgeTimestamps(
        mcpwm_cap_channel_handle_t* channels,
        uint8_t num_channels,
        uint16_t* timestamps_out_us  // Output: timestamps in microseconds
    );

    // Auto-calibrate trigger-to-rise time for all sensors in parallel
    // Asserts if range is too high for any sensor (calibration failed)
    void calibrateSensors();

    // Calculate distance from time-of-flight in microseconds
    // Returns distance in millimeters
    uint32_t timeToDistance(uint32_t time_of_flight_us) const;

    // Shared MCPWM timer for trigger pulses (group 0, timer 1)
    mcpwm_timer_handle_t trigger_timer;

    // Shared MCPWM operator and generator for single trigger output
    mcpwm_oper_handle_t trigger_oper;
    mcpwm_gen_handle_t trigger_gen;

    // Shared capture timer for all echo captures
    mcpwm_cap_timer_handle_t capture_timer;

    // Sync source to synchronize capture timer to trigger timer
    mcpwm_sync_handle_t sync_source;

    // Next scheduled action time (in microseconds, incremented each cycle)
    uint64_t next_action_time_us;

    // Absolute time when component was initialized (for sanity checks)
    uint64_t init_time_us;
};

#endif // ULTRASOUND_SENSOR_CONTROLLER_H
