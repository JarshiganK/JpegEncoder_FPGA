#include "system.h"

#include "../common/hw_map.h"
#include "../common/datatype.h"
#include "../common/platform_config.h"
#include "../common/stage_debug.h"
#include "../common/nios_portqueue/portqueue3i1o_nios.h"
#include "../common/fifo_driver/fifo_avalon.h"
#include "../common/fifo_map.h"
#include "sys/alt_stdio.h"

static void levelshift_forever(void)
{
    int j;
    INT16 v;
    alt_putstr("[S2] Stage2 ready.\n");
    while (1) {
        stage_set_active(1);

        for (j = 0; j < 64; j++) {
            v = (INT16)(RECV1() & 0xFF);
            v = (INT16)(v - 128);
            fifo_write_u16_blocking(&FIFO_S2_S3_DATA, (UINT16)v);
        }

        for (j = 0; j < 64; j++) {
            v = (INT16)(RECV2() & 0xFF);
            v = (INT16)(v - 128);
            fifo_write_u16_blocking(&FIFO_S2_S3_DATA, (UINT16)v);
        }

        for (j = 0; j < 64; j++) {
            v = (INT16)(RECV3() & 0xFF);
            v = (INT16)(v - 128);
            fifo_write_u16_blocking(&FIFO_S2_S3_DATA, (UINT16)v);
        }
    }
}

int main(void)
{
    stage_debug_init(2, STAGE2_ACTIVE_PIO_BASE, SHIFT_PIO_BASE);
    stage_set_active(0);
    levelshift_forever();
    return 0;
}
