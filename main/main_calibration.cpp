// Calibration utility for HC-SR04 ultrasound sensors
// Flash this to ESP32-S3 to measure and display trigger-to-rise delays
// Results can be copied to config.h ULTRASOUND_TRIGGER_TO_RISE_US
//
// HOW TO USE:
// 1. Set ULTRASOUND_AUTO_CALIBRATE = true in config.h
// 2. Rename main/main.cpp to main/main_normal.cpp (temporary)
// 3. Rename main/main_calibration.cpp to main/main.cpp
// 4. Build and flash: idf.py build flash monitor
// 5. Observe calibration output on serial console
// 6. Copy printed values to config.h, set ULTRASOUND_AUTO_CALIBRATE = false
// 7. Restore filenames (main.cpp ↔ main_calibration.cpp)
// 8. Rebuild and flash normal program
//
// EXPECTED OUTPUT:
// - Per-sensor: avg, min, max, range percentage
// - Final: ready-to-copy config.h line
// - Continuous: distance readings for verification

#define CALIBRATION_VERBOSE  // Enable verbose calibration output

#include "components/UltrasoundSensorController/UltrasoundSensorController.h"
#include "config.h"

#ifndef TESTING_MODE
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#endif

static const char* TAG = "CALIBRATION";

extern "C" void app_main() {
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "HC-SR04 Ultrasound Sensor Calibration");
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "");
    ESP_LOGI(TAG, "Number of sensors: %d", NUM_ULTRASOUND_SENSORS);
    ESP_LOGI(TAG, "Samples per sensor: %d", ULTRASOUND_CALIBRATION_SAMPLES);
    ESP_LOGI(TAG, "Max variance allowed: %d%%", ULTRASOUND_CALIBRATION_MAX_VARIANCE_PERCENT);
    ESP_LOGI(TAG, "");

    // Initialize controller (will auto-calibrate all sensors with value 0)
    UltrasoundSensorController controller;

    ESP_LOGI(TAG, "Starting calibration...");
    ESP_LOGI(TAG, "");

    controller.init();

    ESP_LOGI(TAG, "");
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "Calibration Complete!");
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "");
    ESP_LOGI(TAG, "Copy these values to config.h:");
    ESP_LOGI(TAG, "");

    // Print results in format ready for config.h
    printf("constexpr uint16_t ULTRASOUND_TRIGGER_TO_RISE_US[NUM_ULTRASOUND_SENSORS] = {");
    for (uint8_t i = 0; i < NUM_ULTRASOUND_SENSORS; i++) {
        if (i > 0) printf(", ");
        printf("%u", controller.getTriggerToRise(i));
    }
    printf("};\n");

    ESP_LOGI(TAG, "");
    ESP_LOGI(TAG, "Note: Values shown in verbose output above");
    ESP_LOGI(TAG, "");

    // Keep running to allow testing distance measurements
    ESP_LOGI(TAG, "Entering test mode - reading distances every second...");
    ESP_LOGI(TAG, "");

    while (true) {
        vTaskDelay(pdMS_TO_TICKS(1000));

        controller.updateDistances();

        for (uint8_t i = 0; i < NUM_ULTRASOUND_SENSORS; i++) {
            printf("Sensor %d (%c): %u mm\n",
                   i,
                   controller.getPosition(i),
                   controller.getDistance(i));
        }
        printf("\n");
    }
}
