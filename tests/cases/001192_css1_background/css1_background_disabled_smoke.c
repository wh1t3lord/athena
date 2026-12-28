#include "../../support/render_test.h"

#define BACKGROUND_DISABLED_CHECK(expression) \
    if (!(expression)) { printf("CSS1 disabled background check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

int main(int argc, char** argv)
{
    athena_semantic_image_t image = {0};
    athena_css1_background_t background;
    const athena_feature_set_t features = athena_get_compiled_features();
    if (argc != 2) return 1;
    (void)argv;
    BACKGROUND_DISABLED_CHECK(athena_feature_set_contains(&features,
        ATHENA_FEATURE_CSS_1_BACKGROUND) == 0u);
    BACKGROUND_DISABLED_CHECK(athena_css1_background(&image, 1u, &background) ==
        ATHENA_STATUS_NOT_COMPILED);
    printf("CSS1 background: compile-disabled feature 53 returns NOT_COMPILED: success\n");
    return 0;
}
