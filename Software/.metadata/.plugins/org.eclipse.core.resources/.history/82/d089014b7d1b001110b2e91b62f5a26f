#include <stdio.h>

#include "../common/datatype.h"
#include "../common/jdatatype.h"
#include "../common/config.h"
#include "../common/prototype.h"
#include "../common/readYUV.h"

#include "../common/nios_portqueue/portqueue6o_nios.h"
#include "../common/platform_config.h"
#include "../common/stage_debug.h"

UINT8  Lqt[BLOCK_SIZE];
UINT8  Cqt[BLOCK_SIZE];
UINT16 ILqt[BLOCK_SIZE];
UINT16 ICqt[BLOCK_SIZE];

INT16 Y1[BLOCK_SIZE];
INT16 Y2[BLOCK_SIZE];
INT16 Y3[BLOCK_SIZE];
INT16 Y4[BLOCK_SIZE];
INT16 CB[BLOCK_SIZE];
INT16 CR[BLOCK_SIZE];
INT16 Temp[BLOCK_SIZE];

UINT32 lcode = 0;
UINT16 bitindex = 0;

void (*read_format)(JPEG_ENCODER_STRUCTURE *jpeg_encoder_structure, UINT8 *input_ptr);

#define DBG_ENC_CTRL  0
#define DBG_MCU_LOOP  0

static void send_stage4_control(UINT32 macroblock_count, UINT32 quality_factor)
{
    SEND4((UINT16)macroblock_count);
    SEND4((UINT16)quality_factor);
}

static void send_stage5_control(UINT32 image_width, UINT32 image_height, UINT32 macroblock_count)
{
    SEND5((UINT16)image_width);
    SEND5((UINT16)image_height);
    SEND5((UINT16)macroblock_count);
    SEND5((UINT16)0);
}

void initialization(JPEG_ENCODER_STRUCTURE *jpeg, UINT32 image_format,
                    UINT32 image_width, UINT32 image_height)
{
    UINT16 mcu_width, mcu_height, bytes_per_pixel;

    jpeg->mcu_width = mcu_width = 8;
    jpeg->mcu_height = mcu_height = 8;

    jpeg->horizontal_mcus = (UINT16)((image_width + mcu_width - 1) >> 3);
    jpeg->vertical_mcus = (UINT16)((image_height + mcu_height - 1) >> 3);

    bytes_per_pixel = 3;
    read_format = read_444_format;

    jpeg->rows_in_bottom_mcus = (UINT16)(image_height - (jpeg->vertical_mcus - 1) * mcu_height);
    jpeg->cols_in_right_mcus = (UINT16)(image_width - (jpeg->horizontal_mcus - 1) * mcu_width);

    jpeg->length_minus_mcu_width = (UINT16)((image_width - mcu_width) * bytes_per_pixel);
    jpeg->length_minus_width = (UINT16)((image_width - jpeg->cols_in_right_mcus) * bytes_per_pixel);
    jpeg->mcu_width_size = (UINT16)(mcu_width * bytes_per_pixel);

    if (image_format != FOUR_TWO_ZERO) {
        jpeg->offset = (UINT16)((image_width * (mcu_height - 1)
                - (mcu_width - jpeg->cols_in_right_mcus)) * bytes_per_pixel);
    } else {
        jpeg->offset = (UINT16)((image_width * ((mcu_height >> 1) - 1)
                - (mcu_width - jpeg->cols_in_right_mcus)) * bytes_per_pixel);
    }

    jpeg->ldc1 = 0;
    jpeg->ldc2 = 0;
    jpeg->ldc3 = 0;
}

UINT8* encode_image(UINT8 *input_ptr, UINT8 *output_ptr, UINT32 quality_factor,
                    UINT32 image_format, UINT32 image_width, UINT32 image_height)
{
    UINT16 i, j;
    UINT32 macroblock_count;
    JPEG_ENCODER_STRUCTURE JpegStruct;
    JPEG_ENCODER_STRUCTURE *jpeg;

    jpeg = &JpegStruct;

    if (image_format == RGB) {
        image_format = FOUR_FOUR_FOUR;
    }

    initialization(jpeg, image_format, image_width, image_height);
    macroblock_count = (UINT32)jpeg->vertical_mcus * (UINT32)jpeg->horizontal_mcus;

#if DBG_ENC_CTRL
    stage_printf("CTRL image=%lu x %lu macroblocks=%lu quality=%lu\n",
                 (unsigned long)image_width,
                 (unsigned long)image_height,
                 (unsigned long)macroblock_count,
                 (unsigned long)quality_factor);
#endif

    send_stage4_control(macroblock_count, quality_factor);
    send_stage5_control(image_width, image_height, macroblock_count);
    PIPELINE_MARK();

    for (i = 1; i <= jpeg->vertical_mcus; i++) {
        if (i < jpeg->vertical_mcus) {
            jpeg->rows = jpeg->mcu_height;
        } else {
            jpeg->rows = jpeg->rows_in_bottom_mcus;
        }

        for (j = 1; j <= jpeg->horizontal_mcus; j++) {
            if (j < jpeg->horizontal_mcus) {
                jpeg->cols = jpeg->mcu_width;
                jpeg->incr = jpeg->length_minus_mcu_width;
            } else {
                jpeg->cols = jpeg->cols_in_right_mcus;
                jpeg->incr = jpeg->length_minus_width;
            }

#if DBG_MCU_LOOP
            stage_printf("MCU row=%u col=%u\n", (unsigned)i, (unsigned)j);
#endif
            read_format(jpeg, input_ptr);
            input_ptr += jpeg->mcu_width_size;
            PIPELINE_MARK();
        }

        input_ptr += jpeg->offset;
    }

    return output_ptr;
}

UINT8* encodeMCU(JPEG_ENCODER_STRUCTURE *jpeg_encoder_structure,
                 UINT32 image_format, UINT8 *output_ptr)
{
    (void)jpeg_encoder_structure;
    (void)image_format;
    return output_ptr;
}
