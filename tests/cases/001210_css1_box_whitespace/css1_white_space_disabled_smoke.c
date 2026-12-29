#include "../../support/render_test.h"

#define WHITE_DISABLED_CHECK(expression) \
    if (!(expression)) { printf("CSS1 disabled white-space check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[11200];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_semantic_image_t image = {0};
    athena_css1_white_space_t value;
    const athena_feature_set_t features = athena_get_compiled_feature_extensions();
    if (argc != 2) return 1;
    WHITE_DISABLED_CHECK(!athena_feature_set_contains_extension(&features, ATHENA_FEATURE_CSS_1_WHITE_SPACE));
    WHITE_DISABLED_CHECK(athena_feature_set_contains_extension(&features, ATHENA_FEATURE_CSS_1_BOX_SIZE));
    WHITE_DISABLED_CHECK(athena_css1_white_space(&image, 1u, &value) == ATHENA_STATUS_NOT_COMPILED);
    WHITE_DISABLED_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    printf("CSS1 white-space: compile-disabled feature 70 returns NOT_COMPILED and rejects layout: success\n");
    return 0;
}
