#ifndef PORTQUEUE1I1O_NIOS_H
#define PORTQUEUE1I1O_NIOS_H

#include <stdint.h>
#include "../fifo_map.h"
#include "../fifo_driver/fifo_avalon.h"

/* Stage 3: 1 input from stage2, 1 output to stage4 */
static inline int16_t RECV(void) {
	return (int16_t) fifo_read_u16_blocking(&FIFO_S2_S3_DATA);
}
static inline void SEND(int16_t v) {
	fifo_write_u16_blocking(&FIFO_S3_S4_COEFF, (uint16_t) v);
}

#endif
