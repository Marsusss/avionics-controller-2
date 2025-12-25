#ifndef MOCK_MCPWM_UTILS_H
#define MOCK_MCPWM_UTILS_H

#include "../main/components/common/mcpwm_utils.h"

// ESP-IDF return code
#ifndef ESP_OK
enum {
    ESP_OK = 0
};
#endif

// Mock implementations of mcpwm_utils functions
// These log to mock_events instead of calling real hardware

// Additional MCPWM function needed by ESCController runtime
int mcpwm_comparator_set_compare_value(mcpwm_cmpr_handle_t cmpr, uint32_t cmp_value);

#endif // MOCK_MCPWM_UTILS_H
