#include "mock_freertos.h"
#include "mock_events.h"

void vTaskDelay(TickType_t ticks) {
    mockEventsLogU32("vTaskDelay", {{"ticks", ticks}}, "");
}
