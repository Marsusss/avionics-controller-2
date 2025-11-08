#include "led_blink.h"

#ifdef TESTING_MODE
// When testing, use mocks
#include "../mocks/mock_gpio.h"
#include "../mocks/mock_freertos.h"
#else
// When on real hardware, use ESP-IDF
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#endif

#include "config.h"

// Initialize LED GPIO pin for blinking
void ledBlinkInit() {
    gpio_config_t io_conf = {};
    io_conf.intr_type = GPIO_INTR_DISABLE;
    io_conf.mode = GPIO_MODE_OUTPUT;
    io_conf.pin_bit_mask = (1ULL << LED_GPIO_PIN);
    io_conf.pull_down_en = GPIO_PULLDOWN_DISABLE;
    io_conf.pull_up_en = GPIO_PULLUP_DISABLE;
    gpio_config(&io_conf);
}

// Perform one LED blink cycle (on then off)
void ledBlinkCycle() {
    // Turn LED on
    gpio_set_level(static_cast<gpio_num_t>(LED_GPIO_PIN), 1);
    vTaskDelay(LED_ON_TIME_MS / portTICK_PERIOD_MS);

    // Turn LED off
    gpio_set_level(static_cast<gpio_num_t>(LED_GPIO_PIN), 0);
    vTaskDelay(LED_OFF_TIME_MS / portTICK_PERIOD_MS);
}
