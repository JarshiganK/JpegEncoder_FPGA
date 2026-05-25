#ifndef FIFO_AVALON_H
#define FIFO_AVALON_H

#include <stdint.h>
#include "../fifo_map.h"

#ifdef __cplusplus
extern "C" {
#endif

extern void (*g_fifo_stall_hook)(int stalled);

void fifo_write_u32_blocking(fifo_avalon_t *f, uint32_t word);
uint32_t fifo_read_u32_blocking(fifo_avalon_t *f);

void fifo_write_u16_blocking(fifo_avalon_t *f, uint16_t sym);
uint16_t fifo_read_u16_blocking(fifo_avalon_t *f);

int fifo_is_full(const fifo_avalon_t *f);
int fifo_is_empty(const fifo_avalon_t *f);
int fifo_read_u32_try(fifo_avalon_t *f, uint32_t *out_word);
void fifo_flush_u16_writer(fifo_avalon_t *f);

void fifo_perf_reset(void);
uint64_t fifo_perf_get_stall_ticks(void);

#ifdef __cplusplus
}
#endif

#endif /* FIFO_AVALON_H */
