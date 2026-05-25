#include "system.h"

#include "sys/alt_stdio.h"
#include "../common/hw_map.h"
#include "../common/stage_debug.h"
#include "../common/datatype.h"
#include "../common/config.h"
#include "../common/quantdata.h"
#include "../common/platform_config.h"

/* CTRL + output stream to Stage5 */
#include "../common/nios_portqueue/portqueue2i1oA_nios.h"

/* Read DCT coeffs from Stage3 via real FIFO */
#include "../common/fifo_driver/fifo_avalon.h"
#include "../common/fifo_map.h"

UINT8  Lqt[BLOCK_SIZE];
UINT8  Cqt[BLOCK_SIZE];
UINT16 ILqt[BLOCK_SIZE];
UINT16 ICqt[BLOCK_SIZE];
INT16  Temp[BLOCK_SIZE];

/*
 * Stage 4 quantization CI
 * Assumes this CI is connected to nios2_s4.custom_instruction_master
 * and assigned opcode 0.
 */
#define QUANT_CI(coeff, iq) __builtin_custom_inii(0, (int)(coeff), (int)(iq))

UINT16 DSP_Division(UINT32 numer, UINT32 denom)
{
    UINT16 i;
    denom <<= 15;

    for (i = 16; i > 0; i--) {
        if (numer > denom) {
            numer -= denom;
            numer <<= 1;
            numer++;
        } else {
            numer <<= 1;
        }
    }
    return (UINT16)numer;
}

static void initialize_quantization_tables(UINT32 quality_factor)
{
    UINT16 i, index;
    UINT32 value;
    UINT32 scale;

    static const UINT8 luminance_quant_table[64] = {
        16, 11, 10, 16,  24,  40,  51,  61,
        12, 12, 14, 19,  26,  58,  60,  55,
        14, 13, 16, 24,  40,  57,  69,  56,
        14, 17, 22, 29,  51,  87,  80,  62,
        18, 22, 37, 56,  68, 109, 103,  77,
        24, 35, 55, 64,  81, 104, 113,  92,
        49, 64, 78, 87, 103, 121, 120, 101,
        72, 92, 95, 98, 112, 100, 103,  99
    };

    static const UINT8 chrominance_quant_table[64] = {
        17, 18, 24, 47, 99, 99, 99, 99,
        18, 21, 26, 66, 99, 99, 99, 99,
        24, 26, 56, 99, 99, 99, 99, 99,
        47, 66, 99, 99, 99, 99, 99, 99,
        99, 99, 99, 99, 99, 99, 99, 99,
        99, 99, 99, 99, 99, 99, 99, 99,
        99, 99, 99, 99, 99, 99, 99, 99,
        99, 99, 99, 99, 99, 99, 99, 99
    };

    if (quality_factor < 1u) quality_factor = 1u;
    if (quality_factor > 100u) quality_factor = 100u;

    if (quality_factor < 50u) {
        scale = 5000u / quality_factor;
    } else {
        scale = 200u - (quality_factor * 2u);
    }

    for (i = 0; i < 64; i++) {
        index = zigzag_table[i];

        value = ((UINT32)luminance_quant_table[i] * scale + 50u) / 100u;
        if (value == 0u) value = 1u;
        else if (value > 255u) value = 255u;
        Lqt[index] = (UINT8)value;
        ILqt[i] = DSP_Division(0x8000u, value);

        value = ((UINT32)chrominance_quant_table[i] * scale + 50u) / 100u;
        if (value == 0u) value = 1u;
        else if (value > 255u) value = 255u;
        Cqt[index] = (UINT8)value;
        ICqt[i] = DSP_Division(0x8000u, value);
    }

    for (i = 0; i < 64; i++) SEND(Lqt[i]);
    for (i = 0; i < 64; i++) SEND(Cqt[i]);
}

static void quantization(const UINT16 *quant_table_ptr)
{
    INT16 i;
    INT16 coeff;
    const UINT8 *zz = zigzag_table;

    for (i = 0; i < 64; i++) {
        coeff = (INT16)fifo_read_u16_blocking(&FIFO_S3_S4_COEFF);
        Temp[zz[i]] = (INT16)QUANT_CI(coeff, quant_table_ptr[i]);
    }

    for (i = 0; i < 64; i++) {
        SEND(Temp[i]);
    }
}

int main(void)
{
    UINT32 count;
    UINT32 quality_factor;

    stage_debug_init(4, STAGE4_ACTIVE_PIO_BASE, SHIFT_PIO_BASE);
    stage_set_active(0);
    alt_putstr("[S4] Stage4 ready.\n");

    while (1) {
        count = (UINT32)RECV1();
        quality_factor = (UINT32)RECV1();

        stage_set_active(1);

        initialize_quantization_tables(quality_factor);
        PIPELINE_MARK();

        while (count > 0u) {
            quantization(ILqt);
            quantization(ICqt);
            quantization(ICqt);
            count--;
            PIPELINE_MARK();
        }

        stage_set_active(0);
    }

    return 0;
}
