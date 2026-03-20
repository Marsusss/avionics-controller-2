#ifndef MOCK_MCPWM_CAP_H
#define MOCK_MCPWM_CAP_H

#include "mock_utils.h"
#include <cstdint>

// Forward declarations
typedef void* mcpwm_cap_channel_handle_t;

// Mock MCPWM capture functions
int mcpwm_capture_channel_get_last_capture(mcpwm_cap_channel_handle_t cap_channel, uint32_t* out_value,
                                           uint32_t* out_edge);
int mcpwm_capture_channel_disable(mcpwm_cap_channel_handle_t cap_channel);
int mcpwm_del_capture_channel(mcpwm_cap_channel_handle_t cap_channel);

// Test helper functions
void mockSetCaptureValue(mcpwm_cap_channel_handle_t cap_channel, uint32_t value, uint32_t edge);
void mockSetDefaultCaptureValue(uint32_t value, uint32_t edge); // Default for all channels
void mockClearCaptureValues();

#endif // MOCK_MCPWM_CAP_H
