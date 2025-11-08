#ifndef MOCK_FREERTOS_H
#define MOCK_FREERTOS_H

#include <cstdint>

// Mock FreeRTOS types and constants
typedef uint32_t TickType_t;

// Mock tick rate - 1000 Hz (1 tick = 1 ms)
constexpr uint32_t portTICK_PERIOD_MS = 1;

// Mock FreeRTOS functions
void vTaskDelay(TickType_t ticks);

// External function to advance mock time
extern void mockEventsAdvanceTime(uint64_t delta_us);

#endif // MOCK_FREERTOS_H
