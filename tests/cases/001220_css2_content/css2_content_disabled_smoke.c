#include "../../support/render_test.h"

#define CONTENT_DISABLED_CHECK(expression) \
    if (!(expression)) { printf("CSS2 disabled content check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[32768];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_semantic_image_t image = {0};
    athena_css2_content_t content;
    athena_css2_counter_t counter;
    const athena_feature_set_t features = athena_get_compiled_feature_extensions();
    if (argc != 2) return 1;
    CONTENT_DISABLED_CHECK(!athena_feature_set_contains_extension(&features, ATHENA_FEATURE_CSS_2_CONTENT));
    CONTENT_DISABLED_CHECK(athena_css2_content(&image, 1u, ATHENA_CSS2_CONTENT_BEFORE, &content) ==
        ATHENA_STATUS_NOT_COMPILED);
    CONTENT_DISABLED_CHECK(athena_css2_counter(&image, 1u, athena_text_view_make("item", 4u), &counter) ==
        ATHENA_STATUS_NOT_COMPILED);
    CONTENT_DISABLED_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    printf("CSS2 content: compile-disabled feature 79 returns NOT_COMPILED and rejects layout: success\n");
    return 0;
}
