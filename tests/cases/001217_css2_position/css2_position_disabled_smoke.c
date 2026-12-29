#include "../../support/render_test.h"

#define POSITION_DISABLED_CHECK(expression) \
    if (!(expression)) { printf("CSS2 disabled position check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[16384];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_semantic_image_t image = {0};
    athena_css2_position_t position;
    athena_css2_stacking_t stacking;
    const athena_feature_set_t features = athena_get_compiled_feature_extensions();
    if (argc != 2) return 1;
    POSITION_DISABLED_CHECK(!athena_feature_set_contains_extension(&features, ATHENA_FEATURE_CSS_2_POSITION));
    POSITION_DISABLED_CHECK(athena_css2_position(&image, 1u, &position) == ATHENA_STATUS_NOT_COMPILED);
    POSITION_DISABLED_CHECK(athena_css2_stacking(&image, 1u, &stacking) == ATHENA_STATUS_NOT_COMPILED);
    POSITION_DISABLED_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    printf("CSS2 positioning: compile-disabled feature 76 returns NOT_COMPILED and rejects layout: success\n");
    return 0;
}
