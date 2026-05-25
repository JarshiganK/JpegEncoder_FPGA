#include <stdint.h>
#include <sys/alt_stdio.h>

#include "system.h"
#include "io.h"

#include "../common/hw_map.h"
#include "../common/platform_config.h"
#include "../common/stage_debug.h"
#include "../common/sdram_layout.h"
#include "../common/jdatatype.h"
#include "../common/config.h"
#include "../common/perf.h"
#include "../common/nios_portqueue/portqueue6o_nios.h"
#include "../common/fifo_driver/fifo_avalon.h"
#include "../common/fifo_map.h"

extern uint8_t* encode_image(uint8_t *input_ptr, uint8_t *output_ptr,
                             uint32_t quality_factor, uint32_t image_format,
                             uint32_t image_width, uint32_t image_height);

static inline uint32_t sdram_base(void)
{
#ifdef SDRAM_CONTROLLER_BASE
    return (uint32_t)SDRAM_CONTROLLER_BASE;
#else
    return 0;
#endif
}

static uint32_t compute_macroblock_count(uint32_t width, uint32_t height)
{
    uint32_t h_mcus;
    uint32_t v_mcus;

    h_mcus = (width + 7u) >> 3;
    v_mcus = (height + 7u) >> 3;
    return h_mcus * v_mcus;
}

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

static void put_cstr(const char *s)
{
    while (*s != 0) {
        alt_putchar(*s++);
    }
}

static void set_default_out_name(char *dst, uint32_t dst_size)
{
    static const char fallback[] = "out.jpg";
    uint32_t i;

    if (dst_size == 0u) {
        return;
    }

    i = 0u;
    while ((i + 1u) < dst_size && fallback[i] != 0) {
        dst[i] = fallback[i];
        i++;
    }
    dst[i] = 0;
}

static int out_name_is_empty(const char *name)
{
    return (name[0] == 0);
}

static int wait_for_go_command(void)
{
    int state;
    int ch;

    state = 0;

    while (1) {
        ch = alt_getchar();

        if (ch < 0) {
            continue;
        }

        if (ch == '\r' || ch == '\n') {
            if (state == 2) {
                return 1;
            }
            state = 0;
            continue;
        }

        if (state == 0) {
            state = (ch == 'g') ? 1 : 0;
        } else if (state == 1) {
            state = (ch == 'o') ? 2 : ((ch == 'g') ? 1 : 0);
        } else {
            state = 3;
        }
    }
}

static void print_stage1_banner(void)
{
    alt_putstr("[S1] Stage1 ready. Type go + Enter to start.\n");
}

static void print_stage1_start(const sdram_jpeg_header_t *hdr, uint32_t macroblocks)
{
    alt_putstr("[S1] START w=");
    put_u32(hdr->width);
    alt_putstr(" h=");
    put_u32(hdr->height);
    alt_putstr(" q=");
    put_u32(hdr->quality);
    alt_putstr(" raw=");
    put_u32(hdr->raw_bytes);
    alt_putstr(" mb=");
    put_u32(macroblocks);
    alt_putstr(" out=");
    put_cstr(hdr->out_name);
    alt_putstr("\n");
}

static void print_stage1_perf(uint32_t width, uint32_t height, uint32_t raw_bytes,
                              uint32_t macroblocks, const perf_scope_t *scope)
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
    uint32_t symbolsps_x100;
    uint32_t total_symbols;

    stall_ticks_now = fifo_perf_get_stall_ticks();
    total_ticks = perf_scope_total_ticks(scope);
    stall_ticks = perf_scope_stall_ticks(scope, stall_ticks_now);
    busy_ticks = perf_scope_busy_ticks(scope, stall_ticks_now);

    total_ms = perf_ticks_to_ms(total_ticks);
    stall_ms = perf_ticks_to_ms(stall_ticks);
    busy_ms = perf_ticks_to_ms(busy_ticks);

    total_symbols = macroblocks * 192u;
    mbps_x100 = perf_rate_per_sec_x100(macroblocks, total_ticks);
    bytesps_x100 = perf_rate_per_sec_x100(raw_bytes, total_ticks);
    symbolsps_x100 = perf_rate_per_sec_x100(total_symbols, total_ticks);

    alt_putstr("[S1] PERF w=");
    put_u32(width);
    alt_putstr(" h=");
    put_u32(height);
    alt_putstr(" mb=");
    put_u32(macroblocks);
    alt_putstr(" raw=");
    put_u32(raw_bytes);
    alt_putstr(" total_ms=");
    put_u32(total_ms);
    alt_putstr(" stall_ms=");
    put_u32(stall_ms);
    alt_putstr(" busy_ms=");
    put_u32(busy_ms);
    alt_putstr(" mbps=");
    put_x100(mbps_x100);
    alt_putstr(" rawBps=");
    put_x100(bytesps_x100);
    alt_putstr(" fifoSymps=");
    put_x100(symbolsps_x100);
    alt_putstr("\n");
#else
    (void)width;
    (void)height;
    (void)raw_bytes;
    (void)macroblocks;
    (void)scope;
#endif
}

static void print_header_error(const char *msg, uint32_t value)
{
    alt_putstr("[S1] ERROR ");
    alt_putstr(msg);
    if (value != 0xFFFFFFFFu) {
        alt_putstr(": ");
        put_u32(value);
    }
    alt_putstr("\n");
}

static void print_header_warn(const char *msg, uint32_t value)
{
    alt_putstr("[S1] WARN ");
    alt_putstr(msg);
    alt_putstr(": ");
    put_u32(value);
    alt_putstr("\n");
}

static void send_filename_to_stage6(const char *name)
{
    unsigned int i;
    uint8_t c;

    i = 0;
    for (;;) {
        c = (uint8_t)name[i];
        SEND6((uint16_t)c);
        if (c == 0u) {
            break;
        }
        i++;
    }

    fifo_flush_u16_writer(&FIFO_S1_S6_NAME);
}

static int wait_for_header_and_start(sdram_jpeg_header_t *hdr)
{
    stage_set_active(0);
    print_stage1_banner();
    wait_for_go_command();

    if (hdr->magic != SDRAM_HDR_MAGIC) {
        print_header_error("header magic mismatch", hdr->magic);
        return 0;
    }

    if (hdr->width == 0u) {
        print_header_error("width is zero", 0xFFFFFFFFu);
        return 0;
    }

    if (hdr->height == 0u) {
        print_header_error("height is zero", 0xFFFFFFFFu);
        return 0;
    }

    if (hdr->raw_bytes == 0u) {
        print_header_error("raw_bytes is zero", 0xFFFFFFFFu);
        return 0;
    }

    if (hdr->quality < 1u || hdr->quality > 100u) {
        print_header_warn("forcing quality to 75 from", hdr->quality);
        hdr->quality = 75u;
    }

    if (out_name_is_empty(hdr->out_name)) {
        set_default_out_name(hdr->out_name, (uint32_t)sizeof(hdr->out_name));
    }

    return 1;
}

int main(void)
{
#if ENABLE_SDRAM_IO
#ifndef SDRAM_CONTROLLER_BASE
    alt_putstr("[S1] ERROR: SDRAM controller not present in system.h\n");
    while (1) {}
#endif
    uint32_t base;
    sdram_jpeg_header_t *hdr;
    uint8_t *rgb;
    perf_scope_t image_scope;
    uint32_t macroblocks;

    base = sdram_base();
    hdr = (sdram_jpeg_header_t *)(base + SDRAM_HDR_OFFSET);
    rgb = (uint8_t *)(base + SDRAM_RAW_OFFSET);

    stage_debug_init(1, STAGE1_ACTIVE_PIO_BASE, SHIFT_PIO_BASE);
    stage_set_active(0);

    while (1) {
        if (!wait_for_header_and_start(hdr)) {
            continue;
        }

        hdr->jpeg_bytes = 0u;
        macroblocks = compute_macroblock_count(hdr->width, hdr->height);

        print_stage1_start(hdr, macroblocks);

        fifo_perf_reset();
        perf_scope_begin(&image_scope, fifo_perf_get_stall_ticks());

        send_filename_to_stage6(hdr->out_name);
        stage_set_active(1);
        (void)encode_image(rgb, (uint8_t *)0, hdr->quality, RGB, hdr->width, hdr->height);
        stage_set_active(0);

        print_stage1_perf(hdr->width, hdr->height, hdr->raw_bytes, macroblocks, &image_scope);
        alt_putstr("[S1] DONE\n");
    }
#else
    alt_putstr("[S1] ERROR: ENABLE_SDRAM_IO=0, no input method enabled.\n");
    while (1) {}
#endif
    return 0;
}
