#include <sys/alt_stdio.h>
#include "system.h"

#include "../common/hw_map.h"
#include "../common/stage_debug.h"
#include "../common/datatype.h"
#include "../common/huffdata.h"
#include "../common/markdata.h"
#include "../common/platform_config.h"
#include "../common/perf.h"
#include "../common/nios_portqueue/portqueue2i2o_nios.h"
#include "../common/fifo_driver/fifo_avalon.h"
#include "../common/fifo_map.h"

#define DBG_CTRL_FLOW       0
#define DBG_MARKERS         0
#define DBG_FIRST_BYTES     0
#define DBG_FIRST_BYTES_N   16

UINT32 lcode = 0;
UINT16 bitindex = 0;
INT16 ldc1 = 0, ldc2 = 0, ldc3 = 0;

static unsigned long s5_bytes_sent = 0;
static unsigned long s5_mb_done = 0;

static INT16 block_buf[64];

static void put_u32(uint32_t v)
{
    char buf[10];
    int i;

    i = 0;

    if (v == 0u) {
        alt_putchar('0');
        return;
    }

    while (v != 0u) {
        buf[i++] = (char)('0' + (v % 10u));
        v /= 10u;
    }

    while (i > 0) {
        alt_putchar(buf[--i]);
    }
}

static void put_x100(uint32_t value_x100)
{
    put_u32(value_x100 / 100u);
    alt_putchar('.');
    alt_putchar((char)('0' + ((value_x100 / 10u) % 10u)));
    alt_putchar((char)('0' + (value_x100 % 10u)));
}

static inline void SEND1_WR(UINT8 b)
{
    SEND1((UINT16)b);
#if DBG_FIRST_BYTES
    if (s5_bytes_sent < DBG_FIRST_BYTES_N) {
        stage_printf("BYTE[%lu]=0x%02X\n", s5_bytes_sent, (unsigned)b);
    }
#endif
    s5_bytes_sent++;
}

#define PUTBITS \
{ \
    bits_in_next_word = (INT16)(bitindex + numbits - 32); \
    if (bits_in_next_word < 0) { \
        lcode = (lcode << numbits) | data; \
        bitindex += numbits; \
    } else { \
        lcode = (lcode << (32 - bitindex)) | (data >> bits_in_next_word); \
        out = (UINT8)(lcode >> 24); \
        SEND1_WR(out); \
        if (out == 0xff) SEND1_WR(0); \
        out = (UINT8)(lcode >> 16); \
        SEND1_WR(out); \
        if (out == 0xff) SEND1_WR(0); \
        out = (UINT8)(lcode >> 8); \
        SEND1_WR(out); \
        if (out == 0xff) SEND1_WR(0); \
        out = (UINT8)lcode; \
        SEND1_WR(out); \
        if (out == 0xff) SEND1_WR(0); \
        lcode = data; \
        bitindex = bits_in_next_word; \
    } \
}

static void read_block_from_s4(INT16 *dst)
{
    int i;
    for (i = 0; i < 64; i++) {
        dst[i] = RECV2();
    }
}

static UINT16 coeff_bitsize(UINT16 abs_coeff)
{
    if ((abs_coeff >> 8) == 0u) {
        return bitsize[abs_coeff];
    }
    return (UINT16)(bitsize[abs_coeff >> 8] + 8u);
}

static void write_markers(UINT32 image_width, UINT32 image_height)
{
    UINT16 i;
    UINT16 header_length;
    UINT8 number_of_components;

    number_of_components = 3;

    SEND1_WR(0xFF);
    SEND1_WR(0xD8);

    SEND1_WR(0xFF);
    SEND1_WR(0xDB);
    SEND1_WR(0x00);
    SEND1_WR(0x84);
    SEND1_WR(0x00);

    for (i = 0; i < 64; i++) {
        SEND1_WR((UINT8)(RECV2() & 0xFF));
    }

    SEND1_WR(0x01);

    for (i = 0; i < 64; i++) {
        SEND1_WR((UINT8)(RECV2() & 0xFF));
    }

    for (i = 0; i < 210; i++) {
        SEND1_WR((UINT8)(markerdata[i] >> 8));
        SEND1_WR((UINT8)markerdata[i]);
    }

    SEND1_WR(0xFF);
    SEND1_WR(0xC0);

    header_length = (UINT16)(8 + 3 * number_of_components);
    SEND1_WR((UINT8)(header_length >> 8));
    SEND1_WR((UINT8)header_length);

    SEND1_WR(0x08);
    SEND1_WR((UINT8)(image_height >> 8));
    SEND1_WR((UINT8)image_height);
    SEND1_WR((UINT8)(image_width >> 8));
    SEND1_WR((UINT8)image_width);
    SEND1_WR(number_of_components);

    SEND1_WR(0x01); SEND1_WR(0x11); SEND1_WR(0x00);
    SEND1_WR(0x02); SEND1_WR(0x11); SEND1_WR(0x01);
    SEND1_WR(0x03); SEND1_WR(0x11); SEND1_WR(0x01);

    SEND1_WR(0xFF);
    SEND1_WR(0xDA);

    header_length = (UINT16)(6 + (number_of_components << 1));
    SEND1_WR((UINT8)(header_length >> 8));
    SEND1_WR((UINT8)header_length);

    SEND1_WR(number_of_components);
    SEND1_WR(0x01); SEND1_WR(0x00);
    SEND1_WR(0x02); SEND1_WR(0x11);
    SEND1_WR(0x03); SEND1_WR(0x11);
    SEND1_WR(0x00);
    SEND1_WR(0x3F);
    SEND1_WR(0x00);
}

static void huffman_block(
    const INT16 *blk,
    INT16 *last_dc_ptr,
    UINT16 *DcCodeTable,
    UINT16 *DcSizeTable,
    UINT16 *AcCodeTable,
    UINT16 *AcSizeTable)
{
    UINT16 i;
    INT16 Coeff;
    INT16 LastDc;
    UINT16 AbsCoeff;
    UINT16 HuffCode;
    UINT16 HuffSize;
    UINT16 RunLength;
    UINT16 DataSize;
    UINT16 index;
    INT16 bits_in_next_word;
    UINT16 numbits;
    UINT32 data;
    UINT8 out;

    RunLength = 0;
    DataSize = 0;

    Coeff = blk[0];
    LastDc = *last_dc_ptr;
    *last_dc_ptr = Coeff;

    Coeff -= LastDc;
    AbsCoeff = (Coeff < 0) ? (UINT16)(-Coeff--) : (UINT16)Coeff;

    while (AbsCoeff != 0u) {
        AbsCoeff >>= 1;
        DataSize++;
    }

    HuffCode = DcCodeTable[DataSize];
    HuffSize = DcSizeTable[DataSize];

    Coeff &= (1 << DataSize) - 1;
    data = (HuffCode << DataSize) | (UINT16)Coeff;
    numbits = HuffSize + DataSize;
    PUTBITS

    for (i = 1; i < 64; i++) {
        Coeff = blk[i];

        if (Coeff != 0) {
            while (RunLength > 15u) {
                RunLength -= 16u;
                data = AcCodeTable[161];
                numbits = AcSizeTable[161];
                PUTBITS
            }

            AbsCoeff = (Coeff < 0) ? (UINT16)(-Coeff--) : (UINT16)Coeff;
            DataSize = coeff_bitsize(AbsCoeff);

            index = (UINT16)(RunLength * 10u + DataSize);
            HuffCode = AcCodeTable[index];
            HuffSize = AcSizeTable[index];

            Coeff &= (1 << DataSize) - 1;
            data = (HuffCode << DataSize) | (UINT16)Coeff;
            numbits = HuffSize + DataSize;
            PUTBITS

            RunLength = 0;
        } else {
            RunLength++;
        }
    }

    if (RunLength != 0u) {
        data = AcCodeTable[0];
        numbits = AcSizeTable[0];
        PUTBITS
    }
}

static void huffman_luma(void)
{
    read_block_from_s4(block_buf);
    huffman_block(block_buf,
                  &ldc1,
                  luminance_dc_code_table,
                  luminance_dc_size_table,
                  luminance_ac_code_table,
                  luminance_ac_size_table);
}

static void huffman_chroma_cb(void)
{
    read_block_from_s4(block_buf);
    huffman_block(block_buf,
                  &ldc2,
                  chrominance_dc_code_table,
                  chrominance_dc_size_table,
                  chrominance_ac_code_table,
                  chrominance_ac_size_table);
}

static void huffman_chroma_cr(void)
{
    read_block_from_s4(block_buf);
    huffman_block(block_buf,
                  &ldc3,
                  chrominance_dc_code_table,
                  chrominance_dc_size_table,
                  chrominance_ac_code_table,
                  chrominance_ac_size_table);
}

static void close_bitstream(void)
{
    UINT16 i;
    UINT16 count;
    UINT8 *ptr;
    UINT8 out;

    if (bitindex > 0u) {
        lcode <<= (32 - bitindex);
        count = (UINT16)((bitindex + 7u) >> 3);
        ptr = (UINT8 *)&lcode + 3;

        for (i = count; i > 0; i--) {
            out = *ptr--;
            SEND1_WR(out);
            if (out == 0xff) {
                SEND1_WR(0);
            }
        }
    }

    SEND1_WR(0xFF);
    SEND1_WR(0xD9);
}

static void print_stage5_perf(uint32_t macroblocks, uint32_t bytes_sent, const perf_scope_t *scope)
{
#if PERF_ENABLE
    uint64_t stall_ticks_now;
    uint64_t total_ticks;
    uint64_t stall_ticks;
    uint64_t busy_ticks;
    uint32_t total_ms;
    uint32_t stall_ms;
    uint32_t busy_ms;
    uint32_t mbps_x100;
    uint32_t bytesps_x100;

    stall_ticks_now = fifo_perf_get_stall_ticks();
    total_ticks = perf_scope_total_ticks(scope);
    stall_ticks = perf_scope_stall_ticks(scope, stall_ticks_now);
    busy_ticks = perf_scope_busy_ticks(scope, stall_ticks_now);

    total_ms = perf_ticks_to_ms(total_ticks);
    stall_ms = perf_ticks_to_ms(stall_ticks);
    busy_ms = perf_ticks_to_ms(busy_ticks);
    mbps_x100 = perf_rate_per_sec_x100(macroblocks, total_ticks);
    bytesps_x100 = perf_rate_per_sec_x100(bytes_sent, total_ticks);

    alt_putstr("[S5] PERF mb=");
    put_u32(macroblocks);
    alt_putstr(" bytes=");
    put_u32(bytes_sent);
    alt_putstr(" total_ms=");
    put_u32(total_ms);
    alt_putstr(" stall_ms=");
    put_u32(stall_ms);
    alt_putstr(" busy_ms=");
    put_u32(busy_ms);
    alt_putstr(" mbps=");
    put_x100(mbps_x100);
    alt_putstr(" bytesps=");
    put_x100(bytesps_x100);
    alt_putstr("\n");
#else
    (void)macroblocks;
    (void)bytes_sent;
    (void)scope;
#endif
}

int main(void)
{
    stage_debug_init(5, STAGE5_ACTIVE_PIO_BASE, SHIFT_PIO_BASE);
    fifo_perf_reset();
    alt_putstr("[S5] Stage5 ready.\n");
    stage_set_active(0);

    while (1) {
        UINT32 width;
        UINT32 height;
        UINT32 count;
        UINT32 total_macroblocks;
        perf_scope_t image_scope;

        lcode = 0;
        bitindex = 0;
        ldc1 = 0;
        ldc2 = 0;
        ldc3 = 0;
        s5_bytes_sent = 0;
        s5_mb_done = 0;

        width = (UINT32)fifo_read_u16_blocking(&FIFO_S1_S5_CTRL);
        height = (UINT32)fifo_read_u16_blocking(&FIFO_S1_S5_CTRL);
        count = (UINT32)fifo_read_u16_blocking(&FIFO_S1_S5_CTRL);
        (void)fifo_read_u16_blocking(&FIFO_S1_S5_CTRL);
        total_macroblocks = count;

        fifo_perf_reset();
        perf_scope_begin(&image_scope, fifo_perf_get_stall_ticks());
        stage_set_active(1);

        write_markers(width, height);

        while (count > 0u) {
            huffman_luma();
            huffman_chroma_cb();
            huffman_chroma_cr();
            s5_mb_done++;
            count--;
            PIPELINE_MARK();
        }

        close_bitstream();
        FLUSH_BYTES();
        stage_set_active(0);

        print_stage5_perf(total_macroblocks, (uint32_t)s5_bytes_sent, &image_scope);
    }

    return 0;
}
