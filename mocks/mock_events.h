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

// Helper type for key-value pairs
template<typename T>
struct JsonPair {
    std::string key;
    T value;
    JsonPair(const std::string& k, const T& v) : key(k), value(v) {}
};

// Helper functions to build JSON from key-value pairs
std::string mockJsonBuild(std::initializer_list<JsonPair<int>> pairs);
std::string mockJsonBuild(std::initializer_list<JsonPair<uint32_t>> pairs);
std::string mockJsonBuild(std::initializer_list<JsonPair<uint64_t>> pairs);

// Main logging functions
void mockEventsClear();
void mockEventsLog(const std::string& function_name,
                   const std::string& input_json = "",
                   const std::string& output_json = "");

// Convenient overload for logging with key-value pairs (int values)
void mockEventsLogInt(const std::string& function_name,
                      std::initializer_list<JsonPair<int>> input_pairs,
                      const std::string& output_json = "");

// Convenient overload for logging with key-value pairs (uint32_t values)
void mockEventsLogU32(const std::string& function_name,
                      std::initializer_list<JsonPair<uint32_t>> input_pairs,
                      const std::string& output_json = "");

// Convenient overload for logging with key-value pairs (uint64_t values)
void mockEventsLogU64(const std::string& function_name,
                      std::initializer_list<JsonPair<uint64_t>> input_pairs,
                      const std::string& output_json = "");

// Get time since test start in microseconds
uint64_t mockEventsGetTimeSinceStart();

#endif // MOCK_EVENTS_H
