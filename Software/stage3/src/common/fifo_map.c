// -----------------------------------------------------------------------------
// FIFO address map glue
// -----------------------------------------------------------------------------
// IMPORTANT (why you saw "FIFO_..._OUT_BASE undeclared"):
// Each BSP's system.h contains ONLY the slave addresses that are visible
// from THAT CPU's master(s). Example: Stage1 sees FIFO_S1_S2_Y_IN_* (write side),
// but Stage2 sees FIFO_S1_S2_Y_OUT_* (read side). Therefore, this file must
// NOT assume both IN and OUT macros exist in every stage.
//
// Solution: build all FIFO objects using whatever macros exist in system.h.
// Missing sides are set to 0 and MUST NOT be accessed by that stage.
// -----------------------------------------------------------------------------

#include "fifo_map.h"
#include "system.h"   // generated per BSP from your Qsys .sopcinfo

/*
 * IMPORTANT:
 * This file uses system.h macros, so it automatically matches your actual Qsys address map.
 *
 * If you renamed any FIFO instances in Qsys, edit the macro names below.
 *
 * Expected BSP macro pattern (per FIFO instance "fifo_xxx"):
 *   FIFO_XXX_IN_BASE,        FIFO_XXX_IN_CSR_BASE
 *   FIFO_XXX_OUT_BASE,       FIFO_XXX_OUT_CSR_BASE
 *
 * Example:
 *   FIFO_S1_S2_Y_IN_BASE, FIFO_S1_S2_Y_IN_CSR_BASE, FIFO_S1_S2_Y_OUT_BASE, FIFO_S1_S2_Y_OUT_CSR_BASE
 */

#define INIT_FIFO_OBJ(obj, in, in_csr, out, out_csr) \
    fifo_avalon_t obj = { \
        .in_base = (in), .in_csr_base = (in_csr), \
        .out_base = (out), .out_csr_base = (out_csr), \
        .w_hold = 0, .w_has_hold = 0, .r_word = 0, .r_second_pending = 0 \
    };

// -----------------------------------------------------------------------------
// Per-FIFO compile-time constants
// -----------------------------------------------------------------------------
// If a macro is not present in THIS stage's system.h, it means that FIFO side
// is not reachable from this CPU. We set it to 0.

// --- S1->S2 Y ---
#if defined(FIFO_S1_S2_Y_IN_BASE)
#define FIFO_S1_S2_Y_IN_BASE_V FIFO_S1_S2_Y_IN_BASE
#else
#define FIFO_S1_S2_Y_IN_BASE_V 0
#endif
#if defined(FIFO_S1_S2_Y_IN_CSR_BASE)
#define FIFO_S1_S2_Y_IN_CSR_BASE_V FIFO_S1_S2_Y_IN_CSR_BASE
#else
#define FIFO_S1_S2_Y_IN_CSR_BASE_V 0
#endif
#if defined(FIFO_S1_S2_Y_OUT_BASE)
#define FIFO_S1_S2_Y_OUT_BASE_V FIFO_S1_S2_Y_OUT_BASE
#else
#define FIFO_S1_S2_Y_OUT_BASE_V 0
#endif
#if defined(FIFO_S1_S2_Y_OUT_CSR_BASE)
#define FIFO_S1_S2_Y_OUT_CSR_BASE_V FIFO_S1_S2_Y_OUT_CSR_BASE
#else
#define FIFO_S1_S2_Y_OUT_CSR_BASE_V 0
#endif

// --- S1->S2 CB ---
#if defined(FIFO_S1_S2_CB_IN_BASE)
#define FIFO_S1_S2_CB_IN_BASE_V FIFO_S1_S2_CB_IN_BASE
#else
#define FIFO_S1_S2_CB_IN_BASE_V 0
#endif
#if defined(FIFO_S1_S2_CB_IN_CSR_BASE)
#define FIFO_S1_S2_CB_IN_CSR_BASE_V FIFO_S1_S2_CB_IN_CSR_BASE
#else
#define FIFO_S1_S2_CB_IN_CSR_BASE_V 0
#endif
#if defined(FIFO_S1_S2_CB_OUT_BASE)
#define FIFO_S1_S2_CB_OUT_BASE_V FIFO_S1_S2_CB_OUT_BASE
#else
#define FIFO_S1_S2_CB_OUT_BASE_V 0
#endif
#if defined(FIFO_S1_S2_CB_OUT_CSR_BASE)
#define FIFO_S1_S2_CB_OUT_CSR_BASE_V FIFO_S1_S2_CB_OUT_CSR_BASE
#else
#define FIFO_S1_S2_CB_OUT_CSR_BASE_V 0
#endif

// --- S1->S2 CR ---
#if defined(FIFO_S1_S2_CR_IN_BASE)
#define FIFO_S1_S2_CR_IN_BASE_V FIFO_S1_S2_CR_IN_BASE
#else
#define FIFO_S1_S2_CR_IN_BASE_V 0
#endif
#if defined(FIFO_S1_S2_CR_IN_CSR_BASE)
#define FIFO_S1_S2_CR_IN_CSR_BASE_V FIFO_S1_S2_CR_IN_CSR_BASE
#else
#define FIFO_S1_S2_CR_IN_CSR_BASE_V 0
#endif
#if defined(FIFO_S1_S2_CR_OUT_BASE)
#define FIFO_S1_S2_CR_OUT_BASE_V FIFO_S1_S2_CR_OUT_BASE
#else
#define FIFO_S1_S2_CR_OUT_BASE_V 0
#endif
#if defined(FIFO_S1_S2_CR_OUT_CSR_BASE)
#define FIFO_S1_S2_CR_OUT_CSR_BASE_V FIFO_S1_S2_CR_OUT_CSR_BASE
#else
#define FIFO_S1_S2_CR_OUT_CSR_BASE_V 0
#endif

// --- S2->S3 DATA ---
#if defined(FIFO_S2_S3_DATA_IN_BASE)
#define FIFO_S2_S3_DATA_IN_BASE_V FIFO_S2_S3_DATA_IN_BASE
#else
#define FIFO_S2_S3_DATA_IN_BASE_V 0
#endif
#if defined(FIFO_S2_S3_DATA_IN_CSR_BASE)
#define FIFO_S2_S3_DATA_IN_CSR_BASE_V FIFO_S2_S3_DATA_IN_CSR_BASE
#else
#define FIFO_S2_S3_DATA_IN_CSR_BASE_V 0
#endif
#if defined(FIFO_S2_S3_DATA_OUT_BASE)
#define FIFO_S2_S3_DATA_OUT_BASE_V FIFO_S2_S3_DATA_OUT_BASE
#else
#define FIFO_S2_S3_DATA_OUT_BASE_V 0
#endif
#if defined(FIFO_S2_S3_DATA_OUT_CSR_BASE)
#define FIFO_S2_S3_DATA_OUT_CSR_BASE_V FIFO_S2_S3_DATA_OUT_CSR_BASE
#else
#define FIFO_S2_S3_DATA_OUT_CSR_BASE_V 0
#endif

// --- S3->S4 COEFF ---
#if defined(FIFO_S3_S4_COEFF_IN_BASE)
#define FIFO_S3_S4_COEFF_IN_BASE_V FIFO_S3_S4_COEFF_IN_BASE
#else
#define FIFO_S3_S4_COEFF_IN_BASE_V 0
#endif
#if defined(FIFO_S3_S4_COEFF_IN_CSR_BASE)
#define FIFO_S3_S4_COEFF_IN_CSR_BASE_V FIFO_S3_S4_COEFF_IN_CSR_BASE
#else
#define FIFO_S3_S4_COEFF_IN_CSR_BASE_V 0
#endif
#if defined(FIFO_S3_S4_COEFF_OUT_BASE)
#define FIFO_S3_S4_COEFF_OUT_BASE_V FIFO_S3_S4_COEFF_OUT_BASE
#else
#define FIFO_S3_S4_COEFF_OUT_BASE_V 0
#endif
#if defined(FIFO_S3_S4_COEFF_OUT_CSR_BASE)
#define FIFO_S3_S4_COEFF_OUT_CSR_BASE_V FIFO_S3_S4_COEFF_OUT_CSR_BASE
#else
#define FIFO_S3_S4_COEFF_OUT_CSR_BASE_V 0
#endif

// --- S4->S5 DATA ---
#if defined(FIFO_S4_S5_DATA_IN_BASE)
#define FIFO_S4_S5_DATA_IN_BASE_V FIFO_S4_S5_DATA_IN_BASE
#else
#define FIFO_S4_S5_DATA_IN_BASE_V 0
#endif
#if defined(FIFO_S4_S5_DATA_IN_CSR_BASE)
#define FIFO_S4_S5_DATA_IN_CSR_BASE_V FIFO_S4_S5_DATA_IN_CSR_BASE
#else
#define FIFO_S4_S5_DATA_IN_CSR_BASE_V 0
#endif
#if defined(FIFO_S4_S5_DATA_OUT_BASE)
#define FIFO_S4_S5_DATA_OUT_BASE_V FIFO_S4_S5_DATA_OUT_BASE
#else
#define FIFO_S4_S5_DATA_OUT_BASE_V 0
#endif
#if defined(FIFO_S4_S5_DATA_OUT_CSR_BASE)
#define FIFO_S4_S5_DATA_OUT_CSR_BASE_V FIFO_S4_S5_DATA_OUT_CSR_BASE
#else
#define FIFO_S4_S5_DATA_OUT_CSR_BASE_V 0
#endif

// --- S1->S4 CTRL ---
#if defined(FIFO_S1_S4_CTRL_IN_BASE)
#define FIFO_S1_S4_CTRL_IN_BASE_V FIFO_S1_S4_CTRL_IN_BASE
#else
#define FIFO_S1_S4_CTRL_IN_BASE_V 0
#endif
#if defined(FIFO_S1_S4_CTRL_IN_CSR_BASE)
#define FIFO_S1_S4_CTRL_IN_CSR_BASE_V FIFO_S1_S4_CTRL_IN_CSR_BASE
#else
#define FIFO_S1_S4_CTRL_IN_CSR_BASE_V 0
#endif
#if defined(FIFO_S1_S4_CTRL_OUT_BASE)
#define FIFO_S1_S4_CTRL_OUT_BASE_V FIFO_S1_S4_CTRL_OUT_BASE
#else
#define FIFO_S1_S4_CTRL_OUT_BASE_V 0
#endif
#if defined(FIFO_S1_S4_CTRL_OUT_CSR_BASE)
#define FIFO_S1_S4_CTRL_OUT_CSR_BASE_V FIFO_S1_S4_CTRL_OUT_CSR_BASE
#else
#define FIFO_S1_S4_CTRL_OUT_CSR_BASE_V 0
#endif

// --- S1->S5 CTRL ---
#if defined(FIFO_S1_S5_CTRL_IN_BASE)
#define FIFO_S1_S5_CTRL_IN_BASE_V FIFO_S1_S5_CTRL_IN_BASE
#else
#define FIFO_S1_S5_CTRL_IN_BASE_V 0
#endif
#if defined(FIFO_S1_S5_CTRL_IN_CSR_BASE)
#define FIFO_S1_S5_CTRL_IN_CSR_BASE_V FIFO_S1_S5_CTRL_IN_CSR_BASE
#else
#define FIFO_S1_S5_CTRL_IN_CSR_BASE_V 0
#endif
#if defined(FIFO_S1_S5_CTRL_OUT_BASE)
#define FIFO_S1_S5_CTRL_OUT_BASE_V FIFO_S1_S5_CTRL_OUT_BASE
#else
#define FIFO_S1_S5_CTRL_OUT_BASE_V 0
#endif
#if defined(FIFO_S1_S5_CTRL_OUT_CSR_BASE)
#define FIFO_S1_S5_CTRL_OUT_CSR_BASE_V FIFO_S1_S5_CTRL_OUT_CSR_BASE
#else
#define FIFO_S1_S5_CTRL_OUT_CSR_BASE_V 0
#endif

// --- S5->S6 BYTES ---
#if defined(FIFO_S5_S6_BYTES_IN_BASE)
#define FIFO_S5_S6_BYTES_IN_BASE_V FIFO_S5_S6_BYTES_IN_BASE
#else
#define FIFO_S5_S6_BYTES_IN_BASE_V 0
#endif
#if defined(FIFO_S5_S6_BYTES_IN_CSR_BASE)
#define FIFO_S5_S6_BYTES_IN_CSR_BASE_V FIFO_S5_S6_BYTES_IN_CSR_BASE
#else
#define FIFO_S5_S6_BYTES_IN_CSR_BASE_V 0
#endif
#if defined(FIFO_S5_S6_BYTES_OUT_BASE)
#define FIFO_S5_S6_BYTES_OUT_BASE_V FIFO_S5_S6_BYTES_OUT_BASE
#else
#define FIFO_S5_S6_BYTES_OUT_BASE_V 0
#endif
#if defined(FIFO_S5_S6_BYTES_OUT_CSR_BASE)
#define FIFO_S5_S6_BYTES_OUT_CSR_BASE_V FIFO_S5_S6_BYTES_OUT_CSR_BASE
#else
#define FIFO_S5_S6_BYTES_OUT_CSR_BASE_V 0
#endif

// --- S1->S6 NAME ---
#if defined(FIFO_S1_S6_NAME_IN_BASE)
#define FIFO_S1_S6_NAME_IN_BASE_V FIFO_S1_S6_NAME_IN_BASE
#else
#define FIFO_S1_S6_NAME_IN_BASE_V 0
#endif
#if defined(FIFO_S1_S6_NAME_IN_CSR_BASE)
#define FIFO_S1_S6_NAME_IN_CSR_BASE_V FIFO_S1_S6_NAME_IN_CSR_BASE
#else
#define FIFO_S1_S6_NAME_IN_CSR_BASE_V 0
#endif
#if defined(FIFO_S1_S6_NAME_OUT_BASE)
#define FIFO_S1_S6_NAME_OUT_BASE_V FIFO_S1_S6_NAME_OUT_BASE
#else
#define FIFO_S1_S6_NAME_OUT_BASE_V 0
#endif
#if defined(FIFO_S1_S6_NAME_OUT_CSR_BASE)
#define FIFO_S1_S6_NAME_OUT_CSR_BASE_V FIFO_S1_S6_NAME_OUT_CSR_BASE
#else
#define FIFO_S1_S6_NAME_OUT_CSR_BASE_V 0
#endif

/* Stage1 -> Stage2 (Y/Cb/Cr) */
INIT_FIFO_OBJ(FIFO_S1_S2_Y,
        FIFO_S1_S2_Y_IN_BASE_V,  FIFO_S1_S2_Y_IN_CSR_BASE_V,
        FIFO_S1_S2_Y_OUT_BASE_V, FIFO_S1_S2_Y_OUT_CSR_BASE_V)

INIT_FIFO_OBJ(FIFO_S1_S2_CB,
        FIFO_S1_S2_CB_IN_BASE_V,  FIFO_S1_S2_CB_IN_CSR_BASE_V,
        FIFO_S1_S2_CB_OUT_BASE_V, FIFO_S1_S2_CB_OUT_CSR_BASE_V)

INIT_FIFO_OBJ(FIFO_S1_S2_CR,
        FIFO_S1_S2_CR_IN_BASE_V,  FIFO_S1_S2_CR_IN_CSR_BASE_V,
        FIFO_S1_S2_CR_OUT_BASE_V, FIFO_S1_S2_CR_OUT_CSR_BASE_V)

/* Stage2 -> Stage3 */
INIT_FIFO_OBJ(FIFO_S2_S3_DATA,
        FIFO_S2_S3_DATA_IN_BASE_V,  FIFO_S2_S3_DATA_IN_CSR_BASE_V,
        FIFO_S2_S3_DATA_OUT_BASE_V, FIFO_S2_S3_DATA_OUT_CSR_BASE_V)

/* Stage3 -> Stage4 */
INIT_FIFO_OBJ(FIFO_S3_S4_COEFF,
        FIFO_S3_S4_COEFF_IN_BASE_V,  FIFO_S3_S4_COEFF_IN_CSR_BASE_V,
        FIFO_S3_S4_COEFF_OUT_BASE_V, FIFO_S3_S4_COEFF_OUT_CSR_BASE_V)

/* Stage4 -> Stage5 */
INIT_FIFO_OBJ(FIFO_S4_S5_DATA,
        FIFO_S4_S5_DATA_IN_BASE_V,  FIFO_S4_S5_DATA_IN_CSR_BASE_V,
        FIFO_S4_S5_DATA_OUT_BASE_V, FIFO_S4_S5_DATA_OUT_CSR_BASE_V)

/* Stage1 -> Stage4 control */
INIT_FIFO_OBJ(FIFO_S1_S4_CTRL,
        FIFO_S1_S4_CTRL_IN_BASE_V,  FIFO_S1_S4_CTRL_IN_CSR_BASE_V,
        FIFO_S1_S4_CTRL_OUT_BASE_V, FIFO_S1_S4_CTRL_OUT_CSR_BASE_V)

/* Stage1 -> Stage5 control */
INIT_FIFO_OBJ(FIFO_S1_S5_CTRL,
        FIFO_S1_S5_CTRL_IN_BASE_V,  FIFO_S1_S5_CTRL_IN_CSR_BASE_V,
        FIFO_S1_S5_CTRL_OUT_BASE_V, FIFO_S1_S5_CTRL_OUT_CSR_BASE_V)

/* Stage5 -> Stage6 byte stream */
INIT_FIFO_OBJ(FIFO_S5_S6_BYTES,
        FIFO_S5_S6_BYTES_IN_BASE_V,  FIFO_S5_S6_BYTES_IN_CSR_BASE_V,
        FIFO_S5_S6_BYTES_OUT_BASE_V, FIFO_S5_S6_BYTES_OUT_CSR_BASE_V)

/* Stage1 -> Stage6 file name */
INIT_FIFO_OBJ(FIFO_S1_S6_NAME,
        FIFO_S1_S6_NAME_IN_BASE_V,  FIFO_S1_S6_NAME_IN_CSR_BASE_V,
        FIFO_S1_S6_NAME_OUT_BASE_V, FIFO_S1_S6_NAME_OUT_CSR_BASE_V)

/* Stage5 -> Stage6 macroblock done token (optional) */
#ifdef FIFO_S5_S6_DONE_IN_BASE
// Optional done-token FIFO (only if you added it in Qsys)
#if defined(FIFO_S5_S6_DONE_IN_BASE)
#define FIFO_S5_S6_DONE_IN_BASE_V FIFO_S5_S6_DONE_IN_BASE
#else
#define FIFO_S5_S6_DONE_IN_BASE_V 0
#endif
#if defined(FIFO_S5_S6_DONE_IN_CSR_BASE)
#define FIFO_S5_S6_DONE_IN_CSR_BASE_V FIFO_S5_S6_DONE_IN_CSR_BASE
#else
#define FIFO_S5_S6_DONE_IN_CSR_BASE_V 0
#endif
#if defined(FIFO_S5_S6_DONE_OUT_BASE)
#define FIFO_S5_S6_DONE_OUT_BASE_V FIFO_S5_S6_DONE_OUT_BASE
#else
#define FIFO_S5_S6_DONE_OUT_BASE_V 0
#endif
#if defined(FIFO_S5_S6_DONE_OUT_CSR_BASE)
#define FIFO_S5_S6_DONE_OUT_CSR_BASE_V FIFO_S5_S6_DONE_OUT_CSR_BASE
#else
#define FIFO_S5_S6_DONE_OUT_CSR_BASE_V 0
#endif

INIT_FIFO_OBJ(FIFO_S5_S6_DONE,
        FIFO_S5_S6_DONE_IN_BASE_V,  FIFO_S5_S6_DONE_IN_CSR_BASE_V,
        FIFO_S5_S6_DONE_OUT_BASE_V, FIFO_S5_S6_DONE_OUT_CSR_BASE_V)
#else
/* If you didn't add this FIFO, keep a dummy object (so code still links). */
fifo_avalon_t FIFO_S5_S6_DONE = { 0 };
#endif
