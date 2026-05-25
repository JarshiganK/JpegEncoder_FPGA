#include "perf.h"

#include <sys/alt_alarm.h>

uint64_t perf_now_ticks(void)
{
    return (uint64_t)alt_nticks();
}

uint32_t perf_ticks_per_sec(void)
{
    uint32_t ticks_per_sec = (uint32_t)alt_ticks_per_second();
    return (ticks_per_sec != 0u) ? ticks_per_sec : 1u;
}

uint64_t perf_diff_ticks(uint64_t start, uint64_t end)
{
    if (end >= start) {
        return end - start;
    }
    return 0;
}

uint32_t perf_ticks_to_ms(uint64_t ticks)
{
    uint64_t ticks_per_sec = (uint64_t)perf_ticks_per_sec();
    return (uint32_t)((ticks * 1000u + (ticks_per_sec / 2u)) / ticks_per_sec);
}

uint32_t perf_rate_per_sec_x100(uint32_t units, uint64_t ticks)
{
    uint64_t ticks_per_sec;

    if (ticks == 0u) {
        return 0u;
    }

    ticks_per_sec = (uint64_t)perf_ticks_per_sec();
    return (uint32_t)((((uint64_t)units * ticks_per_sec * 100u) + (ticks / 2u)) / ticks);
}

void perf_scope_begin(perf_scope_t *scope, uint64_t stall_ticks_now)
{
    scope->start_ticks = perf_now_ticks();
    scope->stall_ticks_base = stall_ticks_now;
}

uint64_t perf_scope_total_ticks(const perf_scope_t *scope)
{
    return perf_diff_ticks(scope->start_ticks, perf_now_ticks());
}

uint64_t perf_scope_stall_ticks(const perf_scope_t *scope, uint64_t stall_ticks_now)
{
    return perf_diff_ticks(scope->stall_ticks_base, stall_ticks_now);
}

uint64_t perf_scope_busy_ticks(const perf_scope_t *scope, uint64_t stall_ticks_now)
{
    uint64_t total_ticks = perf_scope_total_ticks(scope);
    uint64_t stall_ticks = perf_scope_stall_ticks(scope, stall_ticks_now);

    if (total_ticks > stall_ticks) {
        return total_ticks - stall_ticks;
    }
    return 0u;
}
