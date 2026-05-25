#ifndef PORTQUEUE2I1OA_NIOS_H
#define PORTQUEUE2I1OA_NIOS_H

#include <stdint.h>
#include "../fifo_map.h"
#include "../fifo_driver/fifo_avalon.h"

/* Stage 4: control from stage1, coeffs from stage3, output to stage5 */
static inline uint16_t RECV1(void) {
	return fifo_read_u16_blocking(&FIFO_S1_S4_CTRL);
}
static inline int16_t RECV2(void) {
	return (int16_t) fifo_read_u16_blocking(&FIFO_S3_S4_COEFF);
}
static inline void SEND(int16_t v) {
	fifo_write_u16_blocking(&FIFO_S4_S5_DATA, (uint16_t) v);
}

#endif
