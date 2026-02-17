#include <cstdio>
#include "led_blink.h"
#include "config.h"

#ifndef TESTING_MODE
#include "stm32f4xx_hal.h"
#endif

int main(void)
{
#ifndef TESTING_MODE
    HAL_Init();
    // SystemClock_Config(); // TODO: implement clock configuration
#endif

    ledBlinkInit();

    printf("STM32F405 Drone Avionics - LED Blink Test\n");
    printf("LED on for %lums, off for %lums\n",
           static_cast<unsigned long>(LED_ON_TIME_MS),
           static_cast<unsigned long>(LED_OFF_TIME_MS));

    while (1) {
        ledBlinkCycle();
    }
}
