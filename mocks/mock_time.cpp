#include "mock_time.h"
#include "mock_events.h"
#include <sstream>

static int64_t g_mock_time_us = 0;
static int64_t g_auto_advance_us = 0;

void mockSetTime(int64_t time_us) {
    g_mock_time_us = time_us;
}

void mockAdvanceTime(int64_t delta_us) {
    g_mock_time_us += delta_us;
}

void mockSetAutoAdvanceTime(int64_t auto_advance_us) {
    g_auto_advance_us = auto_advance_us;
}

int64_t esp_timer_get_time() {
    int64_t current_time = g_mock_time_us;

    std::ostringstream output;
    output << "{\"time_us\": " << current_time << "}";

    mockEventsLog("esp_timer_get_time", "{}", output.str());

    // Auto-advance time after logging and before returning
    g_mock_time_us += g_auto_advance_us;

    return current_time;
}
