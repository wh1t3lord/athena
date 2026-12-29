#include "../../support/render_test.h"

#define BORDER_DISABLED_CHECK(expression) \
    if (!(expression)) { printf("CSS1 disabled border check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[20480];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_semantic_image_t image = {0};
    athena_css1_border_width_t border;
    const athena_feature_set_t features = athena_get_compiled_features();
    if (argc != 2) return 1;
    BORDER_DISABLED_CHECK(athena_feature_set_contains(&features,
        ATHENA_FEATURE_CSS_1_BORDER_WIDTH) == 0u);
    BORDER_DISABLED_CHECK(athena_css1_border_width(&image, 1u, &border) == ATHENA_STATUS_NOT_COMPILED);
    BORDER_DISABLED_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    printf("CSS1 border-width: compile-disabled feature 62 returns NOT_COMPILED and rejects layout: success\n");
    return 0;
}
