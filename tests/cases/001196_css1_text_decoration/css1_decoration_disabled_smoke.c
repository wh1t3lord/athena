#include "../../support/render_test.h"

#define DECORATION_DISABLED_CHECK(expression) \
    if (!(expression)) { printf("CSS1 disabled decoration check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[16384];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_semantic_image_t image = {0};
    athena_css1_text_decoration_t decoration;
    const athena_feature_set_t features = athena_get_compiled_features();
    if (argc != 2) return 1;
    DECORATION_DISABLED_CHECK(athena_feature_set_contains(&features,
        ATHENA_FEATURE_CSS_1_DECORATION) == 0u);
    DECORATION_DISABLED_CHECK(athena_css1_text_decoration(&image, 1u, &decoration) ==
        ATHENA_STATUS_NOT_COMPILED);
    decoration.node_index = 1u;
    decoration.flags = ATHENA_CSS1_TEXT_DECORATION_BLINK;
    decoration.reserved[0] = 0u;
    decoration.reserved[1] = 0u;
    DECORATION_DISABLED_CHECK(athena_css1_text_decoration_visible(&decoration, 0u) == 0u);
    DECORATION_DISABLED_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
    printf("CSS1 decoration: compile-disabled feature 55 returns NOT_COMPILED and rejects decoration paint: success\n");
    return 0;
}
