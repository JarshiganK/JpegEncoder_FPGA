#ifndef PERF_H
#define PERF_H

#include <stdint.h>

typedef struct {
    uint64_t start_ticks;
    uint64_t stall_ticks_base;
} perf_scope_t;

uint64_t perf_now_ticks(void);
uint32_t perf_ticks_per_sec(void);
uint64_t perf_diff_ticks(uint64_t start, uint64_t end);
uint32_t perf_ticks_to_ms(uint64_t ticks);
uint32_t perf_rate_per_sec_x100(uint32_t units, uint64_t ticks);

void perf_scope_begin(perf_scope_t *scope, uint64_t stall_ticks_now);
uint64_t perf_scope_total_ticks(const perf_scope_t *scope);
uint64_t perf_scope_stall_ticks(const perf_scope_t *scope, uint64_t stall_ticks_now);
uint64_t perf_scope_busy_ticks(const perf_scope_t *scope, uint64_t stall_ticks_now);

#endif /* PERF_H */
