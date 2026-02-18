#include <iostream>
#include <climits>
#include "test_framework.h"
#include "../main/components/Scheduler/Scheduler.h"
#include "../mocks/mock_scheduler_time.h"

// ── Shared counters ──────────────────────────────────────────────────────────

static int  g_action_calls[4];
static int  g_compute_calls[4];
static bool g_compute_ready[4];
static int  g_exec_log[10];   // records which action ran (by index) in execution order
static int  g_exec_count;

static void action0() { g_action_calls[0]++; g_exec_log[g_exec_count++] = 0; }
static void action1() { g_action_calls[1]++; g_exec_log[g_exec_count++] = 1; }

static void compute0() { g_compute_calls[0]++; g_compute_ready[0] = false; }
static void compute1() { g_compute_calls[1]++; g_compute_ready[1] = false; }

static void reset() {
    mockSetTimeMicros(0);
    for (int i = 0; i < 4; i++) {
        g_action_calls[i]  = 0;
        g_compute_calls[i] = 0;
        g_compute_ready[i] = false;
    }
    for (int i = 0; i < 10; i++) g_exec_log[i] = -1;
    g_exec_count = 0;
}

// ── Action tests ─────────────────────────────────────────────────────────────

TEST(testNoActionsDue) {
    reset();
    mockSetTimeMicros(500);
    ScheduledAction actions[] = {
        {.tonr=1000, .period=1000, .tolerance=200, .expected_cpu_us=50, .priority=0, .action=action0}
    };
    Scheduler s(actions, 1, nullptr, 0);
    s.tick();
    ASSERT_EQ(0, g_action_calls[0]);
    ASSERT_EQ(1000u, actions[0].tonr);  // unchanged
}

TEST(testSingleActionAtExactTonr) {
    reset();
    mockSetTimeMicros(1000);
    ScheduledAction actions[] = {
        {.tonr=1000, .period=1000, .tolerance=200, .expected_cpu_us=50, .priority=0, .action=action0}
    };
    Scheduler s(actions, 1, nullptr, 0);
    s.tick();
    ASSERT_EQ(1, g_action_calls[0]);
    ASSERT_EQ(2000u, actions[0].tonr);  // advanced by period
}

TEST(testActionRunsWhenOverdue) {
    reset();
    mockSetTimeMicros(1150);  // 150us past tonr, within tolerance of 200
    ScheduledAction actions[] = {
        {.tonr=1000, .period=1000, .tolerance=200, .expected_cpu_us=50, .priority=0, .action=action0}
    };
    Scheduler s(actions, 1, nullptr, 0);
    s.tick();
    ASSERT_EQ(1, g_action_calls[0]);
    ASSERT_EQ(2000u, actions[0].tonr);
}

TEST(testPriorityOrdering) {
    reset();
    // Both overdue in same tick; priority=0 must execute before priority=1
    mockSetTimeMicros(2000);
    ScheduledAction actions[] = {
        {.tonr=1000, .period=10000, .tolerance=5000, .expected_cpu_us=50, .priority=1, .action=action1},
        {.tonr=1000, .period=10000, .tolerance=5000, .expected_cpu_us=50, .priority=0, .action=action0}
    };
    Scheduler s(actions, 2, nullptr, 0);

    s.tick();  // both overdue → both run, but priority=0 first
    ASSERT_EQ(1, g_action_calls[0]);
    ASSERT_EQ(1, g_action_calls[1]);
    ASSERT_EQ(0, g_exec_log[0]);   // action0 (priority=0) ran first
    ASSERT_EQ(1, g_exec_log[1]);   // action1 (priority=1) ran second
}

TEST(testTieBreakBySoonestExpiry) {
    reset();
    // now=1800: both overdue, both within tolerance; tie-break by soonest expiry
    // action0 expiry = 1000+2000 = 3000; action1 expiry = 1500+500 = 2000 ← earlier
    mockSetTimeMicros(1800);
    ScheduledAction actions[] = {
        {.tonr=1000, .period=10000, .tolerance=2000, .expected_cpu_us=50, .priority=0, .action=action0},
        {.tonr=1500, .period=10000, .tolerance=500,  .expected_cpu_us=50, .priority=0, .action=action1}
    };
    Scheduler s(actions, 2, nullptr, 0);

    s.tick();  // both overdue and within tolerance → both run, action1 (expiry=2000) first
    ASSERT_EQ(1, g_action_calls[0]);
    ASSERT_EQ(1, g_action_calls[1]);
    ASSERT_EQ(1, g_exec_log[0]);   // action1 (earlier expiry) ran first
    ASSERT_EQ(0, g_exec_log[1]);   // action0 ran second
}

TEST(testActionSkippedPastTolerance) {
    reset();
    // tonr=1000, tolerance=100, now=1200 → past window (tonr+tolerance=1100 < 1200)
    mockSetTimeMicros(1200);
    ScheduledAction actions[] = {
        {.tonr=1000, .period=1000, .tolerance=100, .expected_cpu_us=50, .priority=0, .action=action0}
    };
    Scheduler s(actions, 1, nullptr, 0);
    s.tick();
    ASSERT_EQ(0, g_action_calls[0]);    // action NOT called
    ASSERT_EQ(2000u, actions[0].tonr);  // advanced one period past now
}

TEST(testSkipAdvancesMultiplePeriods) {
    reset();
    // tonr=1000, period=1000, tolerance=100, now=5500
    // Must skip 5 periods → tonr lands at 6000
    mockSetTimeMicros(5500);
    ScheduledAction actions[] = {
        {.tonr=1000, .period=1000, .tolerance=100, .expected_cpu_us=50, .priority=0, .action=action0}
    };
    Scheduler s(actions, 1, nullptr, 0);
    s.tick();
    ASSERT_EQ(0, g_action_calls[0]);
    ASSERT_EQ(6000u, actions[0].tonr);
}

TEST(testAfterSkipActionRunsNextTick) {
    reset();
    mockSetTimeMicros(5500);
    ScheduledAction actions[] = {
        {.tonr=1000, .period=1000, .tolerance=100, .expected_cpu_us=50, .priority=0, .action=action0}
    };
    Scheduler s(actions, 1, nullptr, 0);
    s.tick();  // skip → tonr=6000
    ASSERT_EQ(0, g_action_calls[0]);

    mockSetTimeMicros(6000);
    s.tick();  // now due
    ASSERT_EQ(1, g_action_calls[0]);
    ASSERT_EQ(7000u, actions[0].tonr);
}

TEST(testMultipleOverdueAllRun) {
    reset();
    mockSetTimeMicros(2000);
    ScheduledAction actions[] = {
        {.tonr=1000, .period=10000, .tolerance=5000, .expected_cpu_us=50, .priority=0, .action=action0},
        {.tonr=1000, .period=10000, .tolerance=5000, .expected_cpu_us=50, .priority=1, .action=action1}
    };
    Scheduler s(actions, 2, nullptr, 0);
    s.tick();
    // Both ran in one tick(), higher priority first
    ASSERT_EQ(1, g_action_calls[0]);
    ASSERT_EQ(1, g_action_calls[1]);
}

// ── Computation tests ────────────────────────────────────────────────────────

TEST(testComputationRunsWhenReady) {
    reset();
    g_compute_ready[0] = true;
    ScheduledComputation computations[] = {
        {.compute=compute0, .expected_cpu_us=100, .soft_deadline=UINT32_MAX,
         .hard_deadline=UINT32_MAX, .priority=0, .ready=&g_compute_ready[0]}
    };
    Scheduler s(nullptr, 0, computations, 1);
    s.tick();
    ASSERT_EQ(1, g_compute_calls[0]);
}

TEST(testComputationSkippedNotReady) {
    reset();
    g_compute_ready[0] = false;
    ScheduledComputation computations[] = {
        {.compute=compute0, .expected_cpu_us=100, .soft_deadline=UINT32_MAX,
         .hard_deadline=UINT32_MAX, .priority=0, .ready=&g_compute_ready[0]}
    };
    Scheduler s(nullptr, 0, computations, 1);
    s.tick();
    ASSERT_EQ(0, g_compute_calls[0]);
}

TEST(testComputationSkippedInsufficientTime) {
    reset();
    g_compute_ready[0] = true;
    // Action due at now+500; available = 500, but computation needs 600
    mockSetTimeMicros(1000);
    ScheduledAction actions[] = {
        {.tonr=1500, .period=10000, .tolerance=200, .expected_cpu_us=50, .priority=0, .action=action0}
    };
    ScheduledComputation computations[] = {
        {.compute=compute0, .expected_cpu_us=600, .soft_deadline=UINT32_MAX,
         .hard_deadline=UINT32_MAX, .priority=0, .ready=&g_compute_ready[0]}
    };
    Scheduler s(actions, 1, computations, 1);
    s.tick();
    ASSERT_EQ(0, g_compute_calls[0]);
}

TEST(testComputationRunsWhenEnoughTime) {
    reset();
    g_compute_ready[0] = true;
    // Action due at now+1000; available = 1000, computation needs 400 → runs
    mockSetTimeMicros(1000);
    ScheduledAction actions[] = {
        {.tonr=2000, .period=10000, .tolerance=200, .expected_cpu_us=50, .priority=0, .action=action0}
    };
    ScheduledComputation computations[] = {
        {.compute=compute0, .expected_cpu_us=400, .soft_deadline=UINT32_MAX,
         .hard_deadline=UINT32_MAX, .priority=0, .ready=&g_compute_ready[0]}
    };
    Scheduler s(actions, 1, computations, 1);
    s.tick();
    ASSERT_EQ(1, g_compute_calls[0]);
}

TEST(testComputationSkippedHardDeadlineExceeded) {
    reset();
    g_compute_ready[0] = true;
    mockSetTimeMicros(5000);
    ScheduledComputation computations[] = {
        {.compute=compute0, .expected_cpu_us=100, .soft_deadline=UINT32_MAX,
         .hard_deadline=4000,  // 4000 < now=5000 → exceeded
         .priority=0, .ready=&g_compute_ready[0]}
    };
    Scheduler s(nullptr, 0, computations, 1);
    s.tick();
    ASSERT_EQ(0, g_compute_calls[0]);
}

TEST(testComputationRunsAtExactHardDeadline) {
    reset();
    g_compute_ready[0] = true;
    mockSetTimeMicros(4999);
    ScheduledComputation computations[] = {
        {.compute=compute0, .expected_cpu_us=100, .soft_deadline=UINT32_MAX,
         .hard_deadline=5000,  // now=4999 < hard_deadline=5000 → still valid
         .priority=0, .ready=&g_compute_ready[0]}
    };
    Scheduler s(nullptr, 0, computations, 1);
    s.tick();
    ASSERT_EQ(1, g_compute_calls[0]);
}

TEST(testComputationPriorityOrdering) {
    reset();
    g_compute_ready[0] = g_compute_ready[1] = true;
    ScheduledComputation computations[] = {
        {.compute=compute1, .expected_cpu_us=100, .soft_deadline=UINT32_MAX,
         .hard_deadline=UINT32_MAX, .priority=1, .ready=&g_compute_ready[1]},
        {.compute=compute0, .expected_cpu_us=100, .soft_deadline=UINT32_MAX,
         .hard_deadline=UINT32_MAX, .priority=0, .ready=&g_compute_ready[0]}
    };
    Scheduler s(nullptr, 0, computations, 2);

    s.tick();  // priority=0 runs first
    ASSERT_EQ(1, g_compute_calls[0]);
    ASSERT_EQ(0, g_compute_calls[1]);

    g_compute_ready[0] = false;
    g_compute_ready[1] = true;
    s.tick();  // now priority=1 runs
    ASSERT_EQ(1, g_compute_calls[1]);
}

TEST(testComputationSoftDeadlineOrdering) {
    reset();
    g_compute_ready[0] = g_compute_ready[1] = true;
    // Same priority; earlier soft_deadline wins
    ScheduledComputation computations[] = {
        {.compute=compute0, .expected_cpu_us=100, .soft_deadline=8000,
         .hard_deadline=UINT32_MAX, .priority=0, .ready=&g_compute_ready[0]},
        {.compute=compute1, .expected_cpu_us=100, .soft_deadline=5000,  // ← earlier
         .hard_deadline=UINT32_MAX, .priority=0, .ready=&g_compute_ready[1]}
    };
    Scheduler s(nullptr, 0, computations, 2);
    s.tick();
    ASSERT_EQ(0, g_compute_calls[0]);
    ASSERT_EQ(1, g_compute_calls[1]);  // soft_deadline=5000 ran first
}

TEST(testSoftDeadlineNoneIsLowestPriority) {
    reset();
    g_compute_ready[0] = g_compute_ready[1] = true;
    // UINT32_MAX soft_deadline should lose to any finite soft_deadline
    ScheduledComputation computations[] = {
        {.compute=compute0, .expected_cpu_us=100, .soft_deadline=UINT32_MAX,
         .hard_deadline=UINT32_MAX, .priority=0, .ready=&g_compute_ready[0]},
        {.compute=compute1, .expected_cpu_us=100, .soft_deadline=9000,
         .hard_deadline=UINT32_MAX, .priority=0, .ready=&g_compute_ready[1]}
    };
    Scheduler s(nullptr, 0, computations, 2);
    s.tick();
    ASSERT_EQ(0, g_compute_calls[0]);
    ASSERT_EQ(1, g_compute_calls[1]);  // finite deadline beats UINT32_MAX
}

// ── Overflow test ────────────────────────────────────────────────────────────

TEST(testOverflowHandling) {
    reset();
    // now=0xFFFFFFCD, tonr=0xFFFFFF9B (50us before now → overdue)
    // tonr+tolerance = 0xFFFFFF9B+200 = 0x63 (wraps); signed delta = -150 → within tolerance → runs
    // After run: new tonr = 0xFFFFFF9B+1000 = 0x363 (wraps past zero)
    mockSetTimeMicros(0xFFFFFFCD);
    ScheduledAction actions[] = {
        {.tonr=0xFFFFFF9B, .period=1000, .tolerance=200, .expected_cpu_us=50,
         .priority=0, .action=action0}
    };
    Scheduler s(actions, 1, nullptr, 0);
    s.tick();

    // tonr+tolerance = 0xFFFFFF9B + 200 = 0x63 (wraps); (int32_t)(0xFFFFFFCD - 0x63) = -150 → within tolerance
    ASSERT_EQ(1, g_action_calls[0]);
    // new tonr = 0xFFFFFF9B + 1000 = 4294967195 + 1000 = 4294968195 mod 2^32 = 899 = 0x383
    ASSERT_EQ(0x383u, actions[0].tonr);
}

// ── main ─────────────────────────────────────────────────────────────────────

int main() {
    std::cout << "Running Scheduler Tests..." << std::endl;
    std::cout << "==================================" << std::endl;

    RUN_TEST(testNoActionsDue);
    RUN_TEST(testSingleActionAtExactTonr);
    RUN_TEST(testActionRunsWhenOverdue);
    RUN_TEST(testPriorityOrdering);
    RUN_TEST(testTieBreakBySoonestExpiry);
    RUN_TEST(testActionSkippedPastTolerance);
    RUN_TEST(testSkipAdvancesMultiplePeriods);
    RUN_TEST(testAfterSkipActionRunsNextTick);
    RUN_TEST(testMultipleOverdueAllRun);
    RUN_TEST(testComputationRunsWhenReady);
    RUN_TEST(testComputationSkippedNotReady);
    RUN_TEST(testComputationSkippedInsufficientTime);
    RUN_TEST(testComputationRunsWhenEnoughTime);
    RUN_TEST(testComputationSkippedHardDeadlineExceeded);
    RUN_TEST(testComputationRunsAtExactHardDeadline);
    RUN_TEST(testComputationPriorityOrdering);
    RUN_TEST(testComputationSoftDeadlineOrdering);
    RUN_TEST(testSoftDeadlineNoneIsLowestPriority);
    RUN_TEST(testOverflowHandling);

    std::cout << "==================================" << std::endl;
    std::cout << "All tests passed!" << std::endl;

    return 0;
}
