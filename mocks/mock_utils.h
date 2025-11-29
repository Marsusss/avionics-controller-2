#ifndef MOCK_UTILS_H
#define MOCK_UTILS_H

#include <cstdint>

// Shared counter for creating unique mock handles across all mocks
static int g_mock_handle_counter = 0;

// Helper function to create unique mock handles
static inline void* createMockHandle() {
    return reinterpret_cast<void*>(static_cast<intptr_t>(++g_mock_handle_counter));
}

#endif // MOCK_UTILS_H
