#ifndef FIFO_AVALON_H
#define FIFO_AVALON_H

#include <stdint.h>
#include "../fifo_map.h"

#ifdef __cplusplus
extern "C" {
#endif

extern void (*g_fifo_stall_hook)(int stalled);

/* Raw 32-bit beat access */
void fifo_write_u32_blocking(fifo_avalon_t *f, uint32_t word);
uint32_t fifo_read_u32_blocking(fifo_avalon_t *f);

/* 16-bit symbol stream (packed 2 symbols per 32-bit beat) */
void fifo_write_u16_blocking(fifo_avalon_t *f, uint16_t sym);
uint16_t fifo_read_u16_blocking(fifo_avalon_t *f);

/* Status helpers */
int fifo_is_full(const fifo_avalon_t *f);
int fifo_is_empty(const fifo_avalon_t *f);

/* Non-blocking raw beat read */
int fifo_read_u32_try(fifo_avalon_t *f, uint32_t *out_word);

/* Flush pending half-word */
void fifo_flush_u16_writer(fifo_avalon_t *f);

#ifdef __cplusplus
}
#endif

#endif /* FIFO_AVALON_H */
