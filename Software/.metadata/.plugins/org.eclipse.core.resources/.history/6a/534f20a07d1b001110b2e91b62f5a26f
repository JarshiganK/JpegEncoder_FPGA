#ifndef STAGE_DEBUG_H
#define STAGE_DEBUG_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Call once at boot of each stage. */
void stage_debug_init(int stage_num, uint32_t pio_active_base,
		uint32_t pio_shift_base);

/* Turn the stage ACTIVE LED on/off (on = working, off = stalled/idle). */
void stage_set_active(int on);

/* Pulse the SHIFT LED once (one short blink). */
void stage_pulse_shift(void);

/* Optional: prefix prints with stage number. */
void stage_printf(const char *fmt, ...);

/*
 * Hook called by FIFO driver when it is busy-waiting on FULL/EMPTY.
 * Do not call directly (stage_debug_init installs it for you).
 */
void stage_on_fifo_stall(int stalled);

#ifdef __cplusplus
}
#endif

#endif /* STAGE_DEBUG_H */
