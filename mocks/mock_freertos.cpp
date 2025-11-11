#include "mock_freertos.h"
#include "mock_events.h"
#include <string>

void vTaskDelay(TickType_t ticks) {
    mockEventsLog("vTaskDelay", {{"ticks", std::to_string(ticks)}}, "");
}
