#include "mock_freertos.h"
#include "mock_events.h"

void vTaskDelay(TickType_t ticks) {
    uint64_t delay_us = static_cast<uint64_t>(ticks) * 1000;  // Convert ticks to microseconds
    mockEventsLog("vTaskDelay", static_cast<int64_t>(ticks), 0, 0, 0);
    mockEventsAdvanceTime(delay_us);
}
