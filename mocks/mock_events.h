#ifndef MOCK_EVENTS_H
#define MOCK_EVENTS_H

#include <vector>
#include <string>
#include <cstdint>
#include <chrono>
#include <initializer_list>
#include <utility>

// Structure to capture mock function calls
struct MockEvent {
    std::string function_name;
    uint64_t start_time_us;   // Microseconds since test start
    uint64_t end_time_us;     // Microseconds since test start
    uint64_t delta_time_us;   // Duration in microseconds
    std::string input_json;   // Input parameters as JSON
    std::string output_json;  // Output values as JSON

    // Constructor
    MockEvent(const std::string& name, const std::string& input = "",
              const std::string& output = "");

    // Mark the event as complete (sets end_time and delta_time)
    void complete();
};

// Global mock event log - accessible to all mocks and tests
extern std::vector<MockEvent> g_mock_events;

// Simple string pair for key-value inputs
using StringPair = std::pair<std::string, std::string>;

// Main logging functions
void mockEventsClear();

// Log with raw JSON strings
void mockEventsLog(const std::string& function_name,
                   const std::string& input_json = "",
                   const std::string& output_json = "");

// Log with key-value string pairs (builds JSON automatically)
void mockEventsLog(const std::string& function_name,
                   std::initializer_list<StringPair> input_pairs,
                   const std::string& output_json = "");

// Get time since test start in microseconds
uint64_t mockEventsGetTimeSinceStart();

#endif // MOCK_EVENTS_H
