#include "../../support/render_test.h"

#define NAMESPACE_DISABLED_CHECK(expression) \
    if (!(expression)) { printf("CSS Namespaces disabled check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[65536];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_semantic_image_t image = {0};
    athena_css_namespace_t value;
    athena_package_section_view_t selectors;
    athena_text_view_t uri;
    const athena_feature_set_t features = athena_get_compiled_feature_extensions();
    if (argc != 2) return 1;
    NAMESPACE_DISABLED_CHECK(!athena_feature_set_contains_extension(&features, ATHENA_FEATURE_CSS_NAMESPACES_3));
    NAMESPACE_DISABLED_CHECK(athena_css_namespace(&image, athena_text_view_make(0, 0u), 0, &value) ==
        ATHENA_STATUS_NOT_COMPILED);
    NAMESPACE_DISABLED_CHECK(athena_css_namespace_uri(&image, 0u, 0, &uri) == ATHENA_STATUS_NOT_COMPILED);
    NAMESPACE_DISABLED_CHECK(athena_css_namespace_selectors(&image, 0u, 0, &selectors) ==
        ATHENA_STATUS_NOT_COMPILED);
    NAMESPACE_DISABLED_CHECK(athena_css_namespace_match(&image, 0u,
        athena_text_view_from_z("rect"), 0, &value) == ATHENA_STATUS_NOT_COMPILED);
    NAMESPACE_DISABLED_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    printf("CSS Namespaces 3: compile-disabled feature 87 rejects lookup and package: success\n");
    return 0;
}
