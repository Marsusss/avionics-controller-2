#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <cstdint>
#include <climits>

// Time source — wraps TIM5->CNT on hardware, provided by mock in tests
uint32_t getTimeMicros();

// Periodic hardware action (sensor read, ESC update, etc.)
// All timing in microseconds. priority: 0 = highest.
struct ScheduledAction {
    uint32_t tonr;             // time of next required execution (from getTimeMicros())
    uint32_t period;           // fixed interval between executions
    uint32_t tolerance;        // max lateness before the slot is skipped
    uint32_t expected_cpu_us;  // empirical execution time — measure with timing scripts
    uint8_t  priority;         // 0 = highest priority; tie-break by soonest (tonr + tolerance)
    void   (*action)();
};

// Deferred computation (PID, distance calc, etc.) run opportunistically between actions.
// Only runs when *ready == true and enough idle time is available.
struct ScheduledComputation {
    void   (*compute)();
    uint32_t expected_cpu_us;  // empirical execution time — measure with timing scripts
    uint32_t soft_deadline;    // preferred latest start time; UINT32_MAX = none
    uint32_t hard_deadline;    // must start by this time or be skipped; UINT32_MAX = none
    uint8_t  priority;         // 0 = highest priority; tie-break by soonest soft_deadline
    bool    *ready;            // set by data provider when fresh data is available
};

class Scheduler {
public:
    Scheduler(ScheduledAction* actions, uint8_t n_actions,
              ScheduledComputation* computations, uint8_t n_computations);

    void init();  // configure TIM5 as 1MHz free-running counter (no-op in test builds)
    void tick();  // one full scheduling iteration: run overdue actions, then best computation

private:
    ScheduledAction*      actions_;
    uint8_t               n_actions_;
    ScheduledComputation* computations_;
    uint8_t               n_computations_;

    uint32_t earliestTonr() const;
    void     runOverdueActions();
    void     runBestComputation(uint32_t available_us, uint32_t now);
};

#endif // SCHEDULER_H
