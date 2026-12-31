#include "../../support/render_test.h"

#define INLINE_DISABLED_CHECK(expression) \
    if (!(expression)) { printf("CSS3 inline disabled check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[32768];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_semantic_image_t semantic = {0};
    athena_css3_inline_t record;
    float height = 0.0f, over = 0.0f, under = 0.0f;
    const athena_feature_set_t compiled = athena_get_compiled_feature_extensions();
    if (argc != 2) return 1;
    INLINE_DISABLED_CHECK(!athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_INLINE_3));
    INLINE_DISABLED_CHECK(athena_css3_inline_at(&semantic, 0u, 0, &record) == ATHENA_STATUS_NOT_COMPILED);
    INLINE_DISABLED_CHECK(athena_css3_inline(&semantic, 0u, 0, &record) == ATHENA_STATUS_NOT_COMPILED);
    INLINE_DISABLED_CHECK(athena_css3_inline_metrics(&record, 16.0f, 12.8f, 3.2f, 11.2f, 8.0f,
        &height, &over, &under) == ATHENA_STATUS_NOT_COMPILED);
    INLINE_DISABLED_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    printf("CSS3 inline: compile-disabled feature 101 rejects records, metrics and package: success\n");
    return 0;
}
