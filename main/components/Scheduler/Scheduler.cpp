#include "Scheduler.h"
#include "config.h"

// Hardware init and getTimeMicros() are only compiled for the real firmware.
// In test builds, getTimeMicros() is provided by mocks/mock_scheduler_time.cpp.
#ifndef TESTING_MODE
#include "stm32f4xx_hal.h"

void Scheduler::init() {
    __HAL_RCC_TIM5_CLK_ENABLE();
    TIM5->PSC = SCHEDULER_TIM_PRESCALER;  // 84MHz / 84 = 1MHz
    TIM5->ARR = SCHEDULER_TIM_PERIOD;     // 0xFFFFFFFF — full 32-bit range
    TIM5->EGR = TIM_EGR_UG;              // apply prescaler/period immediately
    TIM5->CR1 = TIM_CR1_CEN;             // start counter
}

uint32_t getTimeMicros() {
    return TIM5->CNT;
}

#else
void Scheduler::init() {}
// getTimeMicros() provided by mocks/mock_scheduler_time.cpp
#endif

Scheduler::Scheduler(ScheduledAction* actions, uint8_t n_actions,
                     ScheduledComputation* computations, uint8_t n_computations)
    : actions_(actions), n_actions_(n_actions),
      computations_(computations), n_computations_(n_computations) {}

void Scheduler::tick() {
    runOverdueActions();

    if (n_computations_ == 0) return;

    uint32_t now = getTimeMicros();
    uint32_t available;
    if (n_actions_ == 0) {
        available = UINT32_MAX;
    } else {
        uint32_t next = earliestTonr();
        available = ((int32_t)(next - now) > 0) ? (next - now) : 0;
    }
    runBestComputation(available, now);
}

// Returns the minimum tonr across all actions. Assumes n_actions_ > 0.
uint32_t Scheduler::earliestTonr() const {
    uint32_t earliest = actions_[0].tonr;
    for (uint8_t i = 1; i < n_actions_; i++) {
        if ((int32_t)(actions_[i].tonr - earliest) < 0) {
            earliest = actions_[i].tonr;
        }
    }
    return earliest;
}

// Runs all overdue actions in priority order (one per outer loop iteration),
// refreshing 'now' after each execution to catch newly-overdue actions.
void Scheduler::runOverdueActions() {
    while (true) {
        uint32_t now = getTimeMicros();

        // Find highest-priority overdue action
        int8_t best = -1;
        for (uint8_t i = 0; i < n_actions_; i++) {
            if ((int32_t)(now - actions_[i].tonr) < 0) continue;  // not yet due
            if (best == -1) { best = i; continue; }

            uint8_t pri_i = actions_[i].priority;
            uint8_t pri_b = actions_[best].priority;
            if (pri_i < pri_b) { best = i; continue; }
            if (pri_i > pri_b) continue;

            // Same priority: earlier expiry (tonr + tolerance) runs first
            uint32_t exp_i = actions_[i].tonr + actions_[i].tolerance;
            uint32_t exp_b = actions_[best].tonr + actions_[best].tolerance;
            if ((int32_t)(exp_i - exp_b) < 0) best = i;
        }

        if (best == -1) return;  // no overdue actions

        ScheduledAction& a = actions_[best];
        if ((int32_t)(now - (a.tonr + a.tolerance)) >= 0) {
            // Past tolerance window — skip slot and advance to next future period
            while ((int32_t)(now - a.tonr) >= 0) {
                a.tonr += a.period;
            }
        } else {
            a.action();
            a.tonr += a.period;
        }
    }
}

// Runs at most one computation per tick: the highest-priority ready computation
// that fits within the available idle window and hasn't exceeded its hard deadline.
void Scheduler::runBestComputation(uint32_t available_us, uint32_t now) {
    int8_t best = -1;
    for (uint8_t i = 0; i < n_computations_; i++) {
        ScheduledComputation& c = computations_[i];
        if (!*c.ready) continue;
        if (c.expected_cpu_us > available_us) continue;
        if (c.hard_deadline != UINT32_MAX && (int32_t)(now - c.hard_deadline) >= 0) continue;

        if (best == -1) { best = i; continue; }

        ScheduledComputation& b = computations_[best];
        if (c.priority < b.priority) { best = i; continue; }
        if (c.priority > b.priority) continue;

        // Same priority: earlier soft_deadline wins; UINT32_MAX treated as latest possible
        if (b.soft_deadline == UINT32_MAX && c.soft_deadline != UINT32_MAX) { best = i; continue; }
        if (c.soft_deadline == UINT32_MAX) continue;
        if ((int32_t)(c.soft_deadline - b.soft_deadline) < 0) best = i;
    }

    if (best != -1) {
        computations_[best].compute();
    }
}
