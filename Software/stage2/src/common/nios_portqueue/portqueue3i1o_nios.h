#ifndef PORTQUEUE3I1O_NIOS_H
#define PORTQUEUE3I1O_NIOS_H

#include <stdint.h>
#include "../fifo_map.h"
#include "../fifo_driver/fifo_avalon.h"

/* Stage 2: 3 inputs from stage1, 1 output to stage3 */
static inline uint16_t RECV1(void) {
	return fifo_read_u16_blocking(&FIFO_S1_S2_Y);
}
static inline uint16_t RECV2(void) {
	return fifo_read_u16_blocking(&FIFO_S1_S2_CB);
}
static inline uint16_t RECV3(void) {
	return fifo_read_u16_blocking(&FIFO_S1_S2_CR);
}

static inline void SEND(int16_t v) {
	fifo_write_u16_blocking(&FIFO_S2_S3_DATA, (uint16_t) v);
}

#endif
