#include "../../support/render_test.h"

#define SIZING_DISABLED_CHECK(expression) \
    if (!(expression)) { printf("CSS3 sizing disabled check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[16384];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_semantic_image_t semantic = {0};
    athena_css3_sizing_t record;
    float used = 0.0f;
    const athena_feature_set_t compiled = athena_get_compiled_feature_extensions();
    if (argc != 2) return 1;
    SIZING_DISABLED_CHECK(!athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_SIZING_3));
    SIZING_DISABLED_CHECK(athena_css3_sizing_at(&semantic, 0u, 0, &record) == ATHENA_STATUS_NOT_COMPILED);
    SIZING_DISABLED_CHECK(athena_css3_sizing(&semantic, 0u, 0, &record) == ATHENA_STATUS_NOT_COMPILED);
    SIZING_DISABLED_CHECK(athena_css3_sizing_resolve(&record, 0u, 300.0f, 0.0f, &used) ==
        ATHENA_STATUS_NOT_COMPILED);
    SIZING_DISABLED_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    printf("CSS3 sizing: compile-disabled feature 99 rejects records, resolver and package: success\n");
    return 0;
}
