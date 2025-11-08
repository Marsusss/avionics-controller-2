#include "mock_events.h"
#include <chrono>

// Global event log
std::vector<MockEvent> g_mock_events;

// Time tracking for mocks
static uint64_t g_mock_time_offset_us = 0;
static uint64_t g_mock_virtual_time_us = 0;

MockEvent::MockEvent(const std::string& name, int64_t p1, int64_t p2,
                     int64_t p3, int64_t p4)
    : function_name(name), timestamp_us(mockEventsGetTime()),
      param1(p1), param2(p2), param3(p3), param4(p4) {
}

void mockEventsClear() {
    g_mock_events.clear();
    mockEventsResetTime();
}

void mockEventsLog(const std::string& function_name, int64_t p1,
                   int64_t p2, int64_t p3, int64_t p4) {
    g_mock_events.emplace_back(function_name, p1, p2, p3, p4);
}

uint64_t mockEventsGetTime() {
    return g_mock_virtual_time_us;
}

void mockEventsResetTime() {
    g_mock_virtual_time_us = 0;
    auto now = std::chrono::steady_clock::now();
    g_mock_time_offset_us = std::chrono::duration_cast<std::chrono::microseconds>(
        now.time_since_epoch()).count();
}

// Function to advance virtual time (used by vTaskDelay mock)
void mockEventsAdvanceTime(uint64_t delta_us) {
    g_mock_virtual_time_us += delta_us;
}
