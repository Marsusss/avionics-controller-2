#ifndef ULTRASOUND_SENSOR_CONTROLLER_H
#define ULTRASOUND_SENSOR_CONTROLLER_H

#include <cstdint>
#include "../../config.h"

typedef void* TIM_HandleTypeDef_ptr;

struct HC_SR04 {
    uint8_t echo_pin;
    uint8_t channel_index;           // 0-3 mapping to TIM CH1-CH4
    uint16_t trigger_to_rise_us;     // Time from trigger to echo rise (us)
    uint32_t last_distance_mm;
    char position;                   // F/B/O/U/R/L (0 if unused)
};

class UltrasoundSensorController {
public:
    void init();
    void updateDistances();
    uint64_t getTimeOfNextRequiredAction() const;
    uint32_t getDistance(uint8_t sensor_index) const;
    char getPosition(uint8_t sensor_index) const;
    uint16_t getTriggerToRise(uint8_t sensor_index) const;

private:
    // CALIBRATION ONLY — busy-waits one trigger cycle then reads capture registers.
    // Do NOT use outside calibrateSensors(). Normal reads go through updateDistances()
    // which is called by the scheduler at the right time with no waiting.
    void calibrationWaitAndCapture(uint16_t* timestamps_out_us);
    void calibrateSensors();
    uint32_t timeUsToDistanceMm(uint32_t time_of_flight_us) const;

    TIM_HandleTypeDef_ptr trigger_timer;
    TIM_HandleTypeDef_ptr capture_timer;
    uint64_t next_action_time_us;
    uint64_t init_time_us;
};

#endif // ULTRASOUND_SENSOR_CONTROLLER_H
