#include "../../support/render_test.h"
#include <stdio.h>
#include <string.h>

int main(int argc, char** argv)
{
    const athena_feature_set_t compiled = athena_get_compiled_feature_extensions();
    athena_css3_overflow_t record;
    float clip[4];
    float x = 0.0f, y = 0.0f;
    uint8_t axes = 0u;
    memset(&record, 0, sizeof(record));
    if (athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_OVERFLOW_3)) return 1;
    if (athena_css3_overflow_at(0, 0u, 0, &record) != ATHENA_STATUS_NOT_COMPILED) return 2;
    if (athena_css3_overflow(0, 0u, 0, &record) != ATHENA_STATUS_NOT_COMPILED) return 3;
    if (athena_css3_overflow_clip(&record, 0, 0, 0, &axes, clip) != ATHENA_STATUS_NOT_COMPILED) return 4;
    if (athena_css3_overflow_scroll(&record, 0.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 0.0f, &x, &y) != ATHENA_STATUS_NOT_COMPILED) return 5;
    if (argc == 2)
    {
        ATHENA_ALIGNAS(64) uint8_t bytes[32768];
        athena_package_t package;
        athena_paint_frame_t frame;
        athena_test_render_io_t io;
        if (athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes), &package, &frame, &io) !=
            ATHENA_STATUS_UNSUPPORTED_FEATURE) return 6;
    }
    else if (argc != 1) return 7;
    printf("CSS3 overflow: compile-disabled feature 103 rejects records, resolvers and package: success\n");
    return 0;
}
