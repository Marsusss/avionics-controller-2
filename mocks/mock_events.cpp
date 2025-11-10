#include "mock_events.h"
#include <sstream>

// Global event log
std::vector<MockEvent> g_mock_events;

// Test start time
static std::chrono::steady_clock::time_point g_test_start_time;
static bool g_test_time_initialized = false;

MockEvent::MockEvent(const std::string& name, const std::string& input,
                     const std::string& output)
    : function_name(name),
      start_time_us(mockEventsGetTimeSinceStart()),
      end_time_us(0),
      delta_time_us(0),
      input_json(input),
      output_json(output) {
}

void MockEvent::complete() {
    end_time_us = mockEventsGetTimeSinceStart();
    delta_time_us = end_time_us - start_time_us;
}

void mockEventsClear() {
    g_mock_events.clear();
    g_test_start_time = std::chrono::steady_clock::now();
    g_test_time_initialized = true;
}

void mockEventsLog(const std::string& function_name,
                   const std::string& input_json,
                   const std::string& output_json) {
    MockEvent event(function_name, input_json, output_json);
    event.complete();
    g_mock_events.push_back(event);
}

// Overload that builds JSON from string pairs
void mockEventsLog(const std::string& function_name,
                   std::initializer_list<StringPair> input_pairs,
                   const std::string& output_json) {
    std::ostringstream oss;
    oss << "{";
    bool first = true;
    for (const auto& pair : input_pairs) {
        if (!first) oss << ", ";
        oss << R"(")" << pair.first << R"(": )" << pair.second;
        first = false;
    }
    oss << "}";
    mockEventsLog(function_name, oss.str(), output_json);
}

uint64_t mockEventsGetTimeSinceStart() {
    if (!g_test_time_initialized) {
        g_test_start_time = std::chrono::steady_clock::now();
        g_test_time_initialized = true;
    }
    auto now = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(
        now - g_test_start_time);
    return static_cast<uint64_t>(duration.count());
}
