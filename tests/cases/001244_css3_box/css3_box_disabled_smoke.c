#include "../../support/render_test.h"

#define BOX_DISABLED_CHECK(expression) \
    if (!(expression)) { printf("CSS3 box disabled check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[16384];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_semantic_image_t semantic = {0};
    athena_css3_box_edges_t record;
    float used = 0.0f;
    const athena_feature_set_t compiled = athena_get_compiled_feature_extensions();
    if (argc != 2) return 1;
    BOX_DISABLED_CHECK(!athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_BOX_3));
    BOX_DISABLED_CHECK(athena_css3_box_at(&semantic, 0u, 0, &record) == ATHENA_STATUS_NOT_COMPILED);
    BOX_DISABLED_CHECK(athena_css3_box(&semantic, 0u, ATHENA_CSS3_BOX_MARGIN, 0, &record) ==
        ATHENA_STATUS_NOT_COMPILED);
    BOX_DISABLED_CHECK(athena_css3_box_side(&record, 0u, 200.0f, &used) == ATHENA_STATUS_NOT_COMPILED);
    BOX_DISABLED_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    printf("CSS3 box: compile-disabled feature 98 rejects records, lookup and package: success\n");
    return 0;
}
