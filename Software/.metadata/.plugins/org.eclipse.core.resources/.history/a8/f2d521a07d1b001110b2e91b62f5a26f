#ifndef PORTQUEUE2I2O_NIOS_H
#define PORTQUEUE2I2O_NIOS_H

#include <stdint.h>
#include "../fifo_map.h"
#include "../fifo_driver/fifo_avalon.h"

/* Stage 5: control from stage1, quant stream from stage4, bytes to stage6 (+ optional done token) */
static inline uint16_t RECV1(void) {
	return fifo_read_u16_blocking(&FIFO_S1_S5_CTRL);
}
static inline int16_t RECV2(void) {
	return (int16_t) fifo_read_u16_blocking(&FIFO_S4_S5_DATA);
}

/* JPEG output bytes (0..255 in low 8 bits) */
static inline void SEND1(uint16_t v) {
	fifo_write_u16_blocking(&FIFO_S5_S6_BYTES, v);
}

/* Optional: send one 32-bit token per encoded macroblock (for shift LED / progress) */
static inline void SEND_DONE_TOKEN(uint32_t v) {
	if (FIFO_S5_S6_DONE.in_base != 0)
		fifo_write_u32_blocking(&FIFO_S5_S6_DONE, v);
}

/* Flush output if you ever send an odd number of bytes. */
static inline void FLUSH_BYTES(void) {
	fifo_flush_u16_writer(&FIFO_S5_S6_BYTES);
}

#endif
