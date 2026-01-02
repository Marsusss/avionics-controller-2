#ifndef MOCK_TIME_H
#define MOCK_TIME_H

#include <cstdint>

// Mock time functions
int64_t esp_timer_get_time();

// Test helper functions
void mockSetTime(int64_t time_us);
void mockAdvanceTime(int64_t delta_us);
void mockSetAutoAdvanceTime(int64_t auto_advance_us);  // Auto-advance on each call

#endif // MOCK_TIME_H
