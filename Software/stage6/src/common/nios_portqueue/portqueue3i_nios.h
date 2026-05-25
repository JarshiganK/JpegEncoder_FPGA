#ifndef PORTQUEUE3I_NIOS_H
#define PORTQUEUE3I_NIOS_H

#include <stdint.h>
#include "../fifo_map.h"
#include "../fifo_driver/fifo_avalon.h"

/* Stage 6: filename from stage1, bytes from stage5 */
static inline uint16_t RECV1(void) {
	return fifo_read_u16_blocking(&FIFO_S1_S6_NAME);
}
static inline uint16_t RECV2(void) {
	return fifo_read_u16_blocking(&FIFO_S5_S6_BYTES);
}

#endif
