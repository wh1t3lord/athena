#include "../../support/render_test.h"

#define TEXT_DISABLED_CHECK(expression) \
    if (!(expression)) { printf("CSS2 disabled text check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[16384];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_semantic_image_t image = {0};
    athena_css2_text_style_t style;
    athena_css2_text_shadow_t shadow;
    const athena_feature_set_t features = athena_get_compiled_feature_extensions();
    if (argc != 2) return 1;
    TEXT_DISABLED_CHECK(!athena_feature_set_contains_extension(&features, ATHENA_FEATURE_CSS_2_TEXT));
    TEXT_DISABLED_CHECK(athena_css2_text_style(&image, 1u, &style) == ATHENA_STATUS_NOT_COMPILED);
    TEXT_DISABLED_CHECK(athena_css2_text_shadow(&image, 1u, 0u, &shadow) == ATHENA_STATUS_NOT_COMPILED);
    TEXT_DISABLED_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    printf("CSS2 text: compile-disabled feature 75 returns NOT_COMPILED and rejects layout: success\n");
    return 0;
}
