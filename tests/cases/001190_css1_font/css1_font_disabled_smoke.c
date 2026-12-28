#include "../../support/render_test.h"

#define FONT_DISABLED_CHECK(expression) \
    if (!(expression)) { printf("CSS1 disabled font check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

int main(int argc, char** argv)
{
    athena_semantic_image_t image = {0};
    athena_css1_font_t font;
    athena_text_view_t family;
    const athena_feature_set_t features = athena_get_compiled_features();
    if (argc != 2) return 1;
    (void)argv;
    FONT_DISABLED_CHECK(athena_feature_set_contains(&features, ATHENA_FEATURE_CSS_1_FONT) == 0u);
    FONT_DISABLED_CHECK(athena_css1_font(&image, 1u, &font) == ATHENA_STATUS_NOT_COMPILED);
    FONT_DISABLED_CHECK(athena_css1_font_family(&image, 1u, &family) == ATHENA_STATUS_NOT_COMPILED);
    {
        athena_css1_font_size_t size;
        FONT_DISABLED_CHECK(athena_css1_font_size(&image, 1u, &size) == ATHENA_STATUS_NOT_COMPILED);
    }
    {
        uint16_t style, variant;
        FONT_DISABLED_CHECK(athena_css1_font_style(&image, 1u, &style, &variant) ==
            ATHENA_STATUS_NOT_COMPILED);
    }
    {
        athena_css1_line_height_t height;
        FONT_DISABLED_CHECK(athena_css1_line_height(&image, 1u, &height) ==
            ATHENA_STATUS_NOT_COMPILED);
    }
    printf("CSS1 font: compile-disabled feature 51 returns NOT_COMPILED: success\n");
    return 0;
}
