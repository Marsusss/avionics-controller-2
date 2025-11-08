#ifndef MOCK_EVENTS_H
#define MOCK_EVENTS_H

#include <vector>
#include <string>
#include <cstdint>

// Structure to capture mock function calls
struct MockEvent {
    std::string function_name;
    uint64_t timestamp_us;  // Microseconds since test start

    // Generic parameter storage
    int64_t param1;
    int64_t param2;
    int64_t param3;
    int64_t param4;

    // Constructor for convenience
    MockEvent(const std::string& name, int64_t p1 = 0, int64_t p2 = 0,
              int64_t p3 = 0, int64_t p4 = 0);
};

// Global mock event log - accessible to all mocks and tests
extern std::vector<MockEvent> g_mock_events;

// Helper functions
void mockEventsClear();
void mockEventsLog(const std::string& function_name, int64_t p1 = 0,
                   int64_t p2 = 0, int64_t p3 = 0, int64_t p4 = 0);
uint64_t mockEventsGetTime();
void mockEventsResetTime();

#endif // MOCK_EVENTS_H
