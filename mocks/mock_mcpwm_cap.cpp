#include "mock_mcpwm_cap.h"
#include "mock_events.h"
#include <map>
#include <sstream>

// Storage for simulated capture values per channel
static std::map<mcpwm_cap_channel_handle_t, uint32_t> g_capture_values;
static std::map<mcpwm_cap_channel_handle_t, uint32_t> g_capture_edges;
static uint32_t g_default_capture_value = 8000; // Default: 400us * 20 ticks/us
static uint32_t g_default_capture_edge = 0;

// Set capture value for a specific channel (for testing)
void mockSetCaptureValue(mcpwm_cap_channel_handle_t cap_channel, uint32_t value, uint32_t edge) {
    g_capture_values[cap_channel] = value;
    g_capture_edges[cap_channel] = edge;
}

// Set default capture value for all channels (used when specific value not set)
void mockSetDefaultCaptureValue(uint32_t value, uint32_t edge) {
    g_default_capture_value = value;
    g_default_capture_edge = edge;
}

// Clear all capture values and reset default
void mockClearCaptureValues() {
    g_capture_values.clear();
    g_capture_edges.clear();
    g_default_capture_value = 8000; // Reset to default: 400us * 20 ticks/us
    g_default_capture_edge = 0;
}

int mcpwm_capture_channel_get_last_capture(mcpwm_cap_channel_handle_t cap_channel, uint32_t* out_value,
                                           uint32_t* out_edge) {
    std::ostringstream input;
    input << "{\"cap_channel\": " << (intptr_t)cap_channel << "}";

    // Return simulated value if set, otherwise default
    if (g_capture_values.find(cap_channel) != g_capture_values.end()) {
        *out_value = g_capture_values[cap_channel];
        *out_edge = g_capture_edges[cap_channel];
    } else {
        *out_value = g_default_capture_value;
        *out_edge = g_default_capture_edge;
    }

    std::ostringstream output;
    output << "{\"value\": " << *out_value << ", \"edge\": " << *out_edge << "}";

    mockEventsLog("mcpwm_capture_channel_get_last_capture", input.str(), output.str());
    return ESP_OK;
}

int mcpwm_capture_channel_disable(mcpwm_cap_channel_handle_t cap_channel) {
    std::ostringstream input;
    input << "{\"cap_channel\": " << (intptr_t)cap_channel << "}";

    mockEventsLog("mcpwm_capture_channel_disable", input.str());
    return ESP_OK;
}

int mcpwm_del_capture_channel(mcpwm_cap_channel_handle_t cap_channel) {
    std::ostringstream input;
    input << "{\"cap_channel\": " << (intptr_t)cap_channel << "}";

    mockEventsLog("mcpwm_del_capture_channel", input.str());
    return ESP_OK;
}
