#include "config.h"
#include "led_blink.h"
#include <stdio.h>

extern "C" void app_main(void) {
    ledBlinkInit();

    printf("ESP32-S3 Drone Avionics - LED Blink Test\n");
    printf("LED on for %lums, off for %lums\n", LED_ON_TIME_MS, LED_OFF_TIME_MS);

    while (1) {
        ledBlinkCycle();
    }
}
