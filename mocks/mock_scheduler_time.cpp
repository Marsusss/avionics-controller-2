#include "mock_scheduler_time.h"

static uint32_t g_mock_time_us = 0;

void mockSetTimeMicros(uint32_t time_us) {
    g_mock_time_us = time_us;
}

void mockAdvanceTimeMicros(uint32_t delta_us) {
    g_mock_time_us += delta_us;
}

uint32_t getTimeMicros() {
    return g_mock_time_us;
}
