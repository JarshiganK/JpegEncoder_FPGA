#ifndef FIFO_MAP_H
#define FIFO_MAP_H

#include <stdint.h>

/*
 * FIFO register-level wrapper for Intel/Altera "altera_avalon_fifo".
 *
 * Your FIFO settings (recommended for this lab):
 *  - Avalon-MM data width = 32 bits
 *  - bitsPerSymbol = 16
 *  - symbolsPerBeat = 2
 *
 * So each 32-bit FIFO "beat" carries TWO 16-bit symbols.
 */

typedef struct {
	/* Write side ("in" slave + "in_csr" control) */
	uint32_t in_base;
	uint32_t in_csr_base;

	/* Read side ("out" slave + "out_csr" control) */
	uint32_t out_base;
	uint32_t out_csr_base;

	/* Packing state for 16-bit symbol stream (writer side) */
	uint16_t w_hold;
	uint8_t w_has_hold;

	/* Unpacking state for 16-bit symbol stream (reader side) */
	uint32_t r_word;
	uint8_t r_second_pending;
} fifo_avalon_t;

/* FIFO objects (addresses come from system.h generated from your Qsys) */
extern fifo_avalon_t FIFO_S1_S2_Y;
extern fifo_avalon_t FIFO_S1_S2_CB;
extern fifo_avalon_t FIFO_S1_S2_CR;

extern fifo_avalon_t FIFO_S2_S3_DATA;
extern fifo_avalon_t FIFO_S3_S4_COEFF;
extern fifo_avalon_t FIFO_S4_S5_DATA;

extern fifo_avalon_t FIFO_S1_S4_CTRL;
extern fifo_avalon_t FIFO_S1_S5_CTRL;

extern fifo_avalon_t FIFO_S5_S6_BYTES;
extern fifo_avalon_t FIFO_S1_S6_NAME;

/* Optional: 32-bit "done token" FIFO for macroblock completion (Stage5 -> Stage6) */
extern fifo_avalon_t FIFO_S5_S6_DONE;

#endif /* FIFO_MAP_H */
