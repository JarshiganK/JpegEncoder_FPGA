#include "fifo_avalon.h"

#include <stddef.h>
#include <io.h>
#include <stdint.h>
#include "../perf.h"
#include "altera_avalon_fifo_regs.h"

void (*g_fifo_stall_hook)(int stalled) = 0;

static uint64_t g_fifo_total_stall_ticks = 0;

static int status_full(uint32_t csr_base)
{
    return (IORD_ALTERA_AVALON_FIFO_STATUS(csr_base) & ALTERA_AVALON_FIFO_STATUS_F_MSK) != 0;
}

static int status_empty(uint32_t csr_base)
{
    return (IORD_ALTERA_AVALON_FIFO_STATUS(csr_base) & ALTERA_AVALON_FIFO_STATUS_E_MSK) != 0;
}

int fifo_is_full(const fifo_avalon_t *f)
{
    return status_full(f->in_csr_base);
}

int fifo_is_empty(const fifo_avalon_t *f)
{
    return status_empty(f->out_csr_base);
}

void fifo_perf_reset(void)
{
    g_fifo_total_stall_ticks = 0;
}

uint64_t fifo_perf_get_stall_ticks(void)
{
    return g_fifo_total_stall_ticks;
}

static void fifo_wait_not_full(uint32_t csr_base)
{
    int in_stall;
    uint64_t stall_start;

    in_stall = 0;
    stall_start = 0;

    while (status_full(csr_base)) {
        if (!in_stall) {
            in_stall = 1;
            stall_start = perf_now_ticks();
            if (g_fifo_stall_hook != 0) {
                g_fifo_stall_hook(1);
            }
        }
    }

    if (in_stall) {
        g_fifo_total_stall_ticks += perf_diff_ticks(stall_start, perf_now_ticks());
        if (g_fifo_stall_hook != 0) {
            g_fifo_stall_hook(0);
        }
    }
}

static void fifo_wait_not_empty(uint32_t csr_base)
{
    int in_stall;
    uint64_t stall_start;

    in_stall = 0;
    stall_start = 0;

    while (status_empty(csr_base)) {
        if (!in_stall) {
            in_stall = 1;
            stall_start = perf_now_ticks();
            if (g_fifo_stall_hook != 0) {
                g_fifo_stall_hook(1);
            }
        }
    }

    if (in_stall) {
        g_fifo_total_stall_ticks += perf_diff_ticks(stall_start, perf_now_ticks());
        if (g_fifo_stall_hook != 0) {
            g_fifo_stall_hook(0);
        }
    }
}

void fifo_write_u32_blocking(fifo_avalon_t *f, uint32_t word)
{
    fifo_wait_not_full(f->in_csr_base);
    IOWR_ALTERA_AVALON_FIFO_DATA(f->in_base, word);
}

uint32_t fifo_read_u32_blocking(fifo_avalon_t *f)
{
    fifo_wait_not_empty(f->out_csr_base);
    return IORD_ALTERA_AVALON_FIFO_DATA(f->out_base);
}

int fifo_read_u32_try(fifo_avalon_t *f, uint32_t *out_word)
{
    if (fifo_is_empty(f)) {
        return 0;
    }
    *out_word = IORD_ALTERA_AVALON_FIFO_DATA(f->out_base);
    return 1;
}

void fifo_write_u16_blocking(fifo_avalon_t *f, uint16_t sym)
{
    uint32_t word;

    if (!f->w_has_hold) {
        f->w_hold = sym;
        f->w_has_hold = 1;
        return;
    }

    word = ((uint32_t)sym << 16) | (uint32_t)f->w_hold;
    f->w_has_hold = 0;
    fifo_write_u32_blocking(f, word);
}

void fifo_flush_u16_writer(fifo_avalon_t *f)
{
    uint32_t word;

    if (f->w_has_hold) {
        word = (uint32_t)f->w_hold;
        f->w_has_hold = 0;
        fifo_write_u32_blocking(f, word);
    }
}

uint16_t fifo_read_u16_blocking(fifo_avalon_t *f)
{
    uint32_t word;

    if (f->r_second_pending) {
        f->r_second_pending = 0;
        return (uint16_t)((f->r_word >> 16) & 0xFFFFu);
    }

    word = fifo_read_u32_blocking(f);
    f->r_word = word;
    f->r_second_pending = 1;
    return (uint16_t)(word & 0xFFFFu);
}
