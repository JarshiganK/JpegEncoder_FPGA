#include "system.h"

#include "../common/datatype.h"
#include "../common/hw_map.h"
#include "../common/platform_config.h"
#include "../common/stage_debug.h"
#include "../common/fifo_driver/fifo_avalon.h"
#include "../common/fifo_map.h"
#include "sys/alt_stdio.h"

static INT16 data_arr[64];

/*
 * Extended custom instruction opcodes.
 * This assumes the new CI is the only Stage-3 CI and is assigned opcode base 0.
 *
 * n = 0 : a*c2 + b*c6
 * n = 1 : a*c6 - b*c2
 * n = 2 : x0*c7 - x1*c5 + x2*c3 - x3*c1
 * n = 3 : x0*c5 - x1*c1 + x2*c7 + x3*c3
 * n = 4 : x0*c3 - x1*c7 - x2*c1 - x3*c5
 * n = 5 : x0*c1 + x1*c3 + x2*c5 + x3*c7
 *
 * If your generated system uses a different opcode base, update these values.
 */

static UINT32 pack2_s16(INT32 lo, INT32 hi)
{
    return (((UINT32)((UINT16)((INT16)lo))) & 0xFFFFu) |
           (((UINT32)((UINT16)((INT16)hi))) << 16);
}

#define CI_EVEN_ADD(a,b) \
    __builtin_custom_inii(0, (int)pack2_s16((a),(b)), 0)

#define CI_EVEN_SUB(a,b) \
    __builtin_custom_inii(1, (int)pack2_s16((a),(b)), 0)

#define CI_ODD_7(x0,x1,x2,x3) \
    __builtin_custom_inii(2, (int)pack2_s16((x0),(x1)), (int)pack2_s16((x2),(x3)))

#define CI_ODD_5(x0,x1,x2,x3) \
    __builtin_custom_inii(3, (int)pack2_s16((x0),(x1)), (int)pack2_s16((x2),(x3)))

#define CI_ODD_3(x0,x1,x2,x3) \
    __builtin_custom_inii(4, (int)pack2_s16((x0),(x1)), (int)pack2_s16((x2),(x3)))

#define CI_ODD_1(x0,x1,x2,x3) \
    __builtin_custom_inii(5, (int)pack2_s16((x0),(x1)), (int)pack2_s16((x2),(x3)))

static void read_block_from_s2(INT16 *dst64)
{
    int i;
    for (i = 0; i < 64; i++) {
        dst64[i] = (INT16)fifo_read_u16_blocking(&FIFO_S2_S3_DATA);
    }
}

static void write_block_to_s4(const INT16 *src64)
{
    int i;
    for (i = 0; i < 64; i++) {
        fifo_write_u16_blocking(&FIFO_S3_S4_COEFF, (UINT16)src64[i]);
    }
}

static void DCT_compute(void)
{
    UINT16 i;
    INT32 x0, x1, x2, x3, x4, x5, x6, x7, x8;
    INT16 *data = data_arr;

    static const UINT16 s1 = 3;
    static const UINT16 s2 = 10;
    static const UINT16 s3 = 13;

    /* Row-wise 1D DCT */
    for (i = 8; i > 0; i--) {
        x8 = data[0] + data[7];  x0 = data[0] - data[7];
        x7 = data[1] + data[6];  x1 = data[1] - data[6];
        x6 = data[2] + data[5];  x2 = data[2] - data[5];
        x5 = data[3] + data[4];  x3 = data[3] - data[4];

        x4 = x8 + x5;  x8 -= x5;
        x5 = x7 + x6;  x7 -= x6;

        data[0] = (INT16)(x4 + x5);
        data[4] = (INT16)(x4 - x5);

        data[2] = (INT16)(CI_EVEN_ADD(x8, x7) >> s2);
        data[6] = (INT16)(CI_EVEN_SUB(x8, x7) >> s2);

        data[7] = (INT16)(CI_ODD_7(x0, x1, x2, x3) >> s2);
        data[5] = (INT16)(CI_ODD_5(x0, x1, x2, x3) >> s2);
        data[3] = (INT16)(CI_ODD_3(x0, x1, x2, x3) >> s2);
        data[1] = (INT16)(CI_ODD_1(x0, x1, x2, x3) >> s2);

        data += 8;
    }

    data -= 64;

    /* Column-wise 1D DCT */
    for (i = 8; i > 0; i--) {
        x8 = data[0]  + data[56]; x0 = data[0]  - data[56];
        x7 = data[8]  + data[48]; x1 = data[8]  - data[48];
        x6 = data[16] + data[40]; x2 = data[16] - data[40];
        x5 = data[24] + data[32]; x3 = data[24] - data[32];

        x4 = x8 + x5;  x8 -= x5;
        x5 = x7 + x6;  x7 -= x6;

        data[0]  = (INT16)((x4 + x5) >> s1);
        data[32] = (INT16)((x4 - x5) >> s1);

        data[16] = (INT16)(CI_EVEN_ADD(x8, x7) >> s3);
        data[48] = (INT16)(CI_EVEN_SUB(x8, x7) >> s3);

        data[56] = (INT16)(CI_ODD_7(x0, x1, x2, x3) >> s3);
        data[40] = (INT16)(CI_ODD_5(x0, x1, x2, x3) >> s3);
        data[24] = (INT16)(CI_ODD_3(x0, x1, x2, x3) >> s3);
        data[8]  = (INT16)(CI_ODD_1(x0, x1, x2, x3) >> s3);

        data++;
    }
}

static void DCT_one_block(void)
{
    read_block_from_s2(data_arr);
    DCT_compute();
    write_block_to_s4(data_arr);
}

int main(void)
{
    stage_debug_init(3, STAGE3_ACTIVE_PIO_BASE, SHIFT_PIO_BASE);
    stage_set_active(0);
    alt_putstr("[S3] Stage3 ready.\n");

    while (1) {
        stage_set_active(1);

        /* Y, Cb, Cr */
        DCT_one_block();
        DCT_one_block();
        DCT_one_block();

        PIPELINE_MARK();
    }

    return 0;
}
