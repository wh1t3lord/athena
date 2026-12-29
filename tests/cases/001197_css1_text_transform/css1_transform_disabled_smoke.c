#include "../../support/render_test.h"

#define TRANSFORM_DISABLED_CHECK(expression) \
    if (!(expression)) { printf("CSS1 disabled transform check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[16384];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_semantic_image_t image = {0};
    athena_css1_text_transform_t transform;
    const athena_feature_set_t features = athena_get_compiled_features();
    if (argc != 2) return 1;
    TRANSFORM_DISABLED_CHECK(athena_feature_set_contains(&features,
        ATHENA_FEATURE_CSS_1_TRANSFORM) == 0u);
    TRANSFORM_DISABLED_CHECK(athena_css1_text_transform(&image, 1u, &transform) ==
        ATHENA_STATUS_NOT_COMPILED);
    TRANSFORM_DISABLED_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    printf("CSS1 transform: compile-disabled feature 56 returns NOT_COMPILED and rejects transformed layout: success\n");
    return 0;
}
