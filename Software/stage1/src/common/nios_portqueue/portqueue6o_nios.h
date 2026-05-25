#ifndef PORTQUEUE6O_NIOS_H
#define PORTQUEUE6O_NIOS_H

#include <stdint.h>
#include "../fifo_map.h"
#include "../fifo_driver/fifo_avalon.h"

/* Stage 1 outputs */
static inline void SEND1(uint16_t v) {
	fifo_write_u16_blocking(&FIFO_S1_S2_Y, v);
}
static inline void SEND2(uint16_t v) {
	fifo_write_u16_blocking(&FIFO_S1_S2_CB, v);
}
static inline void SEND3(uint16_t v) {
	fifo_write_u16_blocking(&FIFO_S1_S2_CR, v);
}

/* Control to Stage 4 (macroblock_count, quality) */
static inline void SEND4(uint16_t v) {
	fifo_write_u16_blocking(&FIFO_S1_S4_CTRL, v);
}

/* Control to Stage 5 (width, height, macroblock_count, pad0) */
static inline void SEND5(uint16_t v) {
	fifo_write_u16_blocking(&FIFO_S1_S5_CTRL, v);
}

/* Output filename bytes to Stage 6 (ASCII in low 8 bits) */
static inline void SEND6(uint16_t v) {
	fifo_write_u16_blocking(&FIFO_S1_S6_NAME, v);
}

#endif
