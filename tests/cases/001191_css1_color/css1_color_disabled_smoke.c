#include "../../support/render_test.h"

#define COLOR_DISABLED_CHECK(expression) \
    if (!(expression)) { printf("CSS1 disabled color check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

int main(int argc, char** argv)
{
    athena_semantic_image_t image = {0};
    athena_css1_color_t color;
    const athena_feature_set_t features = athena_get_compiled_features();
    if (argc != 2) return 1;
    (void)argv;
    printf("CSS1 disabled compile flag=%d, feature words[3]=0x%04X\n",
        ATHENA_CSS1_COLOR_ENABLED, (unsigned int)features.words[3]);
    COLOR_DISABLED_CHECK(athena_feature_set_contains(&features, ATHENA_FEATURE_CSS_1_COLOR) == 0u);
    COLOR_DISABLED_CHECK(athena_css1_color(&image, 1u, &color) == ATHENA_STATUS_NOT_COMPILED);
    printf("CSS1 color: compile-disabled feature 52 returns NOT_COMPILED: success\n");
    return 0;
}
