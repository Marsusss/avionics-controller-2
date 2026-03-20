#ifndef MOCK_UTILS_H
#define MOCK_UTILS_H

#include <cstdint>

// Forward declarations for common ESP-IDF types used across mocks
#ifndef ESP_OK
enum { ESP_OK = 0, ESP_ERR_NO_MEM = -1 };
#endif

typedef int gpio_num_t;

// Shared counter for creating unique mock handles across all mocks
inline int g_mock_handle_counter = 0;

// Helper function to create unique mock handles
inline void* createMockHandle() {
    return reinterpret_cast<void*>(static_cast<intptr_t>(++g_mock_handle_counter));
}

#endif // MOCK_UTILS_H
