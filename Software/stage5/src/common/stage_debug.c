#include "stage_debug.h"
#include <io.h>

extern void (*g_fifo_stall_hook)(int stalled);

static int g_stage_num = 0;
static uint32_t g_pio_active_base = 0;
static uint32_t g_pio_shift_base = 0;
static int g_active_target = 0;
static int g_in_stall = 0;

static void pio_write_1(uint32_t base, int v)
{
    IOWR_32DIRECT(base, 0, (uint32_t)(v ? 1 : 0));
}

void stage_debug_init(int stage_num, uint32_t pio_active_base, uint32_t pio_shift_base)
{
    g_stage_num = stage_num;
    g_pio_active_base = pio_active_base;
    g_pio_shift_base = pio_shift_base;
    g_active_target = 0;
    g_in_stall = 0;

    g_fifo_stall_hook = stage_on_fifo_stall;

    if (g_pio_active_base != 0u) {
        pio_write_1(g_pio_active_base, 0);
    }
    if (g_pio_shift_base != 0u) {
        pio_write_1(g_pio_shift_base, 0);
    }
}

void stage_set_active(int on)
{
    g_active_target = on ? 1 : 0;
    if (!g_in_stall && g_pio_active_base != 0u) {
        pio_write_1(g_pio_active_base, g_active_target);
    }
}

void stage_pulse_shift(void)
{
    if (g_pio_shift_base == 0u) {
        return;
    }
    pio_write_1(g_pio_shift_base, 1);
    pio_write_1(g_pio_shift_base, 0);
}

void stage_on_fifo_stall(int stalled)
{
    g_in_stall = stalled ? 1 : 0;
    if (g_pio_active_base == 0u) {
        return;
    }

    if (g_in_stall) {
        pio_write_1(g_pio_active_base, 0);
    } else {
        pio_write_1(g_pio_active_base, g_active_target);
    }
}

void stage_printf(const char *fmt, ...)
{
    (void)fmt;
    (void)g_stage_num;
}
