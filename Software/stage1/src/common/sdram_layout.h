#ifndef SDRAM_LAYOUT_H
#define SDRAM_LAYOUT_H

#include <stdint.h>

/*
 * Keep the SDRAM I/O area away from linked .rodata/.rwdata/.bss.
 *
 * SDRAM_BASE + 0x0010_0000 -> input header
 * SDRAM_BASE + 0x0010_1000 -> raw RGB input
 * SDRAM_BASE + 0x0200_0000 -> JPEG output
 */

#define SDRAM_HDR_OFFSET      0x00100000u
#define SDRAM_RAW_OFFSET      0x00101000u
#define SDRAM_JPEG_OFFSET     0x02000000u

#define SDRAM_HDR_MAGIC       0x4A504547u /* 'JPEG' */

typedef struct __attribute__((packed)) {
    uint32_t magic;
    uint32_t width;
    uint32_t height;
    uint32_t format;
    uint32_t quality;
    uint32_t raw_bytes;

    uint32_t jpeg_bytes;
    char out_name[32];
} sdram_jpeg_header_t;

#endif /* SDRAM_LAYOUT_H */
