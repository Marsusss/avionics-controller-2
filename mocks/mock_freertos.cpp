#include "mock_freertos.h"
#include "mock_events.h"
#include <sstream>

void vTaskDelay(TickType_t ticks) {
    std::ostringstream input;
    input << R"({"ticks": )" << ticks << "}";

    mockEventsLog("vTaskDelay", input.str(), "");
}
