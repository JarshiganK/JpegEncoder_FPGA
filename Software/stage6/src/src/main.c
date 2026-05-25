#include <stdint.h>
#include <io.h>
#include <sys/alt_cache.h>
#include <stddef.h>
#include <sys/alt_stdio.h>

#include "system.h"

#include "../common/hw_map.h"
#include "../common/platform_config.h"
#include "../common/stage_debug.h"
#include "../common/sdram_layout.h"
#include "../common/perf.h"
#include "../common/nios_portqueue/portqueue3i_nios.h"
#include "../common/fifo_driver/fifo_avalon.h"
#include "../common/fifo_map.h"

#define MAX_JPEG_BYTES (8u * 1024u * 1024u)
#define HDR_JPEG_BYTES_OFFSET ((uint32_t)offsetof(sdram_jpeg_header_t, jpeg_bytes))

static void read_filename(char *out, unsigned int out_sz)
{
    unsigned int idx = 0;

    while (1) {
        uint8_t c = (uint8_t)(RECV1() & 0xFFu);
        if (idx + 1u < out_sz) {
            out[idx++] = (char)c;
        }
        if (c == 0u) {
            break;
        }
    }

    if (out_sz > 0u) {
        out[out_sz - 1u] = 0;
    }
}

static uint8_t recv_byte(void)
{
    uint16_t sym = (uint16_t)RECV2();
    return (uint8_t)(sym & 0xFFu);
}

static void put_u32(uint32_t v)
{
    char buf[10];
    int i = 0;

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

static void print_stage6_perf(uint32_t jpeg_bytes, const perf_scope_t *scope)
{
#if PERF_ENABLE
    uint64_t total_ticks;
    uint64_t stall_ticks_now;
    uint32_t total_ms;
    uint32_t stall_ms;
    uint32_t busy_ms;
    uint32_t bytesps_x100;

    total_ticks = perf_scope_total_ticks(scope);
    stall_ticks_now = fifo_perf_get_stall_ticks();
    total_ms = perf_ticks_to_ms(total_ticks);
    stall_ms = perf_ticks_to_ms(perf_scope_stall_ticks(scope, stall_ticks_now));
    busy_ms = perf_ticks_to_ms(perf_scope_busy_ticks(scope, stall_ticks_now));
    bytesps_x100 = perf_rate_per_sec_x100(jpeg_bytes, total_ticks);

    alt_putstr("[S6] PERF bytes=");
    put_u32(jpeg_bytes);
    alt_putstr(" total_ms=");
    put_u32(total_ms);
    alt_putstr(" stall_ms=");
    put_u32(stall_ms);
    alt_putstr(" busy_ms=");
    put_u32(busy_ms);
    alt_putstr(" Bps=");
    put_u32(bytesps_x100 / 100u);
    alt_putchar('.');
    alt_putchar((char)('0' + ((bytesps_x100 / 10u) % 10u)));
    alt_putchar((char)('0' + (bytesps_x100 % 10u)));
    alt_putstr("\n");
#else
    (void)jpeg_bytes;
    (void)scope;
#endif
}

int main(void)
{
    uint32_t base;
    uint8_t *jpeg_out;

    stage_debug_init(6, STAGE6_ACTIVE_PIO_BASE, SHIFT_PIO_BASE);
    stage_set_active(0);
    alt_putstr("[S6] Stage6 ready.\n");

#if ENABLE_SDRAM_OUTPUT
    base = (uint32_t)SDRAM_CONTROLLER_BASE;
    jpeg_out = (uint8_t *)(base + SDRAM_JPEG_OFFSET);
#else
    base = 0u;
    jpeg_out = (uint8_t *)0;
#endif

    while (1) {
        char fname[64];
        uint8_t prev;
        uint8_t cur;
        uint32_t out_len;
        perf_scope_t image_scope;

        stage_set_active(0);
        read_filename(fname, sizeof(fname));
        (void)fname;

#if ENABLE_SDRAM_OUTPUT
        IOWR_32DIRECT(base, SDRAM_HDR_OFFSET + HDR_JPEG_BYTES_OFFSET, 0);
#endif

        fifo_perf_reset();
        perf_scope_begin(&image_scope, fifo_perf_get_stall_ticks());
        stage_set_active(1);

        prev = 0x00u;
        cur = 0x00u;

        while (1) {
            cur = recv_byte();
            if (prev == 0xFFu && cur == 0xD8u) {
                break;
            }
            prev = cur;
        }

        out_len = 0u;

        if (jpeg_out != (uint8_t *)0) {
            jpeg_out[out_len++] = 0xFFu;
            jpeg_out[out_len++] = 0xD8u;
        } else {
            out_len = 2u;
        }

        prev = 0xD8u;

        while (1) {
            uint8_t b = recv_byte();

            if (out_len < MAX_JPEG_BYTES) {
                if (jpeg_out != (uint8_t *)0) {
                    jpeg_out[out_len] = b;
                }
                out_len++;
            }

            if (prev == 0xFFu && b == 0xD9u) {
                break;
            }

            if (out_len >= MAX_JPEG_BYTES) {
                break;
            }

            prev = b;
        }

        stage_set_active(0);

#if ENABLE_SDRAM_OUTPUT
        alt_dcache_flush(jpeg_out, out_len);
        IOWR_32DIRECT(base, SDRAM_HDR_OFFSET + HDR_JPEG_BYTES_OFFSET, out_len);
        alt_dcache_flush((void *)(base + SDRAM_HDR_OFFSET), 64);
#endif

        print_stage6_perf(out_len, &image_scope);
    }

    return 0;
}
