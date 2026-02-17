#include "led_blink.h"

#ifdef TESTING_MODE
#include "../mocks/mock_gpio.h"
#include "../mocks/mock_freertos.h"
#else
#include "stm32f4xx_hal.h"
#endif

#include "config.h"

void ledBlinkInit() {
    gpio_config_t io_conf = {
        GPIO_INTR_DISABLE,
        GPIO_MODE_OUTPUT,
        (1ULL << LED_GPIO_PIN),
        GPIO_PULLDOWN_DISABLE,
        GPIO_PULLUP_DISABLE
    };
    gpio_config(&io_conf);
}

void ledBlinkCycle() {
    const gpio_num_t led_pin = static_cast<gpio_num_t>(LED_GPIO_PIN);

    gpio_set_level(led_pin, 1);
    vTaskDelay(LED_ON_TIME_MS / portTICK_PERIOD_MS);

    gpio_set_level(led_pin, 0);
    vTaskDelay(LED_OFF_TIME_MS / portTICK_PERIOD_MS);
}
