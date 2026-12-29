#include "../../support/render_test.h"

#define BORDER_STYLE_DISABLED_CHECK(expression) \
    if (!(expression)) { printf("CSS1 disabled border style check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[32768];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_semantic_image_t image = {0};
    athena_css1_border_style_t border;
    athena_layout_box_t box;
    athena_paint_command_t command;
    uint16_t widths[4] = {64u, 64u, 64u, 64u};
    const athena_feature_set_t features = athena_get_compiled_feature_extensions();
    athena_feature_extension_t extension = athena_feature_extension_create();
    if (argc != 2) return 1;
    memset(&box, 0, sizeof(box));
    BORDER_STYLE_DISABLED_CHECK(!athena_feature_set_contains_extension(&features,
        ATHENA_FEATURE_CSS_1_BORDER_STYLE));
    BORDER_STYLE_DISABLED_CHECK(athena_feature_extension_set_feature(&extension,
        ATHENA_FEATURE_CSS_1_BORDER_STYLE, 1u) == ATHENA_STATUS_SUCCESS);
    BORDER_STYLE_DISABLED_CHECK(athena_feature_extension_validate(&extension) ==
        ATHENA_STATUS_NOT_COMPILED);
    BORDER_STYLE_DISABLED_CHECK(athena_css1_border_style(&image, 1u, &border) ==
        ATHENA_STATUS_NOT_COMPILED);
    BORDER_STYLE_DISABLED_CHECK(!athena_css1_border_style_rect(&box, widths,
        ATHENA_CSS1_BORDER_STYLE_SOLID, 0xFFFFFFFFu, 0u, 0u, &command));
    BORDER_STYLE_DISABLED_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    printf("CSS1 border-style: compile-disabled feature 64 returns NOT_COMPILED and rejects layout: success\n");
    return 0;
}
