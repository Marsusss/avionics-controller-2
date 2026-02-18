#ifndef MOCK_SCHEDULER_TIME_H
#define MOCK_SCHEDULER_TIME_H

#include <cstdint>

// Scheduler time abstraction — wraps TIM5->CNT on hardware, controllable in tests
uint32_t getTimeMicros();

// Test helpers
void mockSetTimeMicros(uint32_t time_us);
void mockAdvanceTimeMicros(uint32_t delta_us);

#endif // MOCK_SCHEDULER_TIME_H
