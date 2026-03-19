#ifndef ULTRASOUND_SENSOR_CONTROLLER_H
#define ULTRASOUND_SENSOR_CONTROLLER_H

#include "../../config.h" // For NUM_ULTRASOUND_SENSORS and timing constants
#include <cstdint>

// Forward declarations for MCPWM types
typedef void* mcpwm_timer_handle_t;
typedef void* mcpwm_oper_handle_t;
typedef void* mcpwm_gen_handle_t;
typedef void* mcpwm_cap_timer_handle_t;
typedef void* mcpwm_cap_channel_handle_t;
typedef void* mcpwm_sync_handle_t;

// Individual HC-SR04 ultrasound sensor representation
struct HC_SR04 {
    uint8_t echo_pin; // GPIO pin for echo input
    mcpwm_cap_channel_handle_t cap_channel; // Capture channel for echo pin
    uint16_t trigger_to_rise_us; // Time from trigger to echo rise (us)
    uint32_t last_distance_mm; // Last measured distance in mm
    char position; // Position: F/B/O/U/R/L (0 if unused)
};

class UltrasoundSensorController {
  public:
    // NOTE: Public getters have no bounds checking - intentional hard failure on bad index

    void init();
    void updateDistances();
    [[nodiscard]] uint64_t getTimeOfNextRequiredAction() const;
    [[nodiscard]] uint32_t getDistance(uint8_t sensor_index) const;
    [[nodiscard]] char getPosition(uint8_t sensor_index) const;
    [[nodiscard]] uint16_t getTriggerToRise(uint8_t sensor_index) const;

  private:
    void captureEdgeTimestamps(mcpwm_cap_channel_handle_t* channels, uint8_t num_channels,
                               uint16_t* timestamps_out_us);
    void calibrateSensors();
    [[nodiscard]] uint32_t timeUsToDistanceMm(uint32_t time_of_flight_us) const;

    mcpwm_timer_handle_t trigger_timer;
    mcpwm_oper_handle_t trigger_oper;
    mcpwm_gen_handle_t trigger_gen;
    mcpwm_cap_timer_handle_t capture_timer;
    mcpwm_sync_handle_t sync_source;
    uint64_t next_action_time_us;
    uint64_t init_time_us;
};

#endif // ULTRASOUND_SENSOR_CONTROLLER_H
