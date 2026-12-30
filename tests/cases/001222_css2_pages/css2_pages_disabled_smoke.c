#include "../../support/render_test.h"

#define PAGE_DISABLED_CHECK(expression) \
    if (!(expression)) { printf("CSS2 disabled page check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[16384];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_semantic_image_t image = {0};
    athena_css2_page_style_t style;
    athena_css2_page_t page;
    const athena_feature_set_t features = athena_get_compiled_feature_extensions();
    uint16_t count = 0u;
    if (argc != 2) return 1;
    PAGE_DISABLED_CHECK(!athena_feature_set_contains_extension(&features, ATHENA_FEATURE_CSS_2_PAGE));
    PAGE_DISABLED_CHECK(athena_css2_page_style(&image, 1u, &style) == ATHENA_STATUS_NOT_COMPILED);
    PAGE_DISABLED_CHECK(athena_css2_page(&image, 0u, &page) == ATHENA_STATUS_NOT_COMPILED);
    PAGE_DISABLED_CHECK(athena_css2_page_count(&image, &count) == ATHENA_STATUS_NOT_COMPILED);
    PAGE_DISABLED_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    printf("CSS2 pages: compile-disabled feature 82 rejects lookup and layout: success\n");
    return 0;
}
