#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "config.h"

extern "C" void app_main(void)
{
    // Configure LED GPIO pin as output
    gpio_config_t io_conf = {};
    io_conf.intr_type = GPIO_INTR_DISABLE;
    io_conf.mode = GPIO_MODE_OUTPUT;
    io_conf.pin_bit_mask = (1ULL << LED_GPIO_PIN);
    io_conf.pull_down_en = GPIO_PULLDOWN_DISABLE;
    io_conf.pull_up_en = GPIO_PULLUP_DISABLE;
    gpio_config(&io_conf);

    printf("ESP32-S3 Drone Avionics - LED Blink Test\n");
    printf("LED on for %lums, off for %lums\n", LED_ON_TIME_MS, LED_OFF_TIME_MS);

    while (1) {
        // Turn LED on
        gpio_set_level(static_cast<gpio_num_t>(LED_GPIO_PIN), 1);
        vTaskDelay(LED_ON_TIME_MS / portTICK_PERIOD_MS);

        // Turn LED off
        gpio_set_level(static_cast<gpio_num_t>(LED_GPIO_PIN), 0);
        vTaskDelay(LED_OFF_TIME_MS / portTICK_PERIOD_MS);
    }
}
