#include "../../support/render_test.h"

#define BORDER_DISABLED_CHECK(expression) \
    if (!(expression)) { printf("CSS3 borders disabled check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[16384];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_semantic_image_t semantic = {0};
    athena_css3_border_radius_t radius;
    athena_css3_box_shadow_t shadow;
    athena_package_section_view_t layers;
    const athena_feature_set_t compiled = athena_get_compiled_feature_extensions();
    if (argc != 2) return 1;
    BORDER_DISABLED_CHECK(!athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_BORDER_3));
    BORDER_DISABLED_CHECK(athena_css3_border_radius_at(&semantic, 0u, 0, &radius) == ATHENA_STATUS_NOT_COMPILED);
    BORDER_DISABLED_CHECK(athena_css3_border_radius(&semantic, 0u, 0, &radius) == ATHENA_STATUS_NOT_COMPILED);
    BORDER_DISABLED_CHECK(athena_css3_box_shadow_at(&semantic, 0u, 0, &shadow) == ATHENA_STATUS_NOT_COMPILED);
    BORDER_DISABLED_CHECK(athena_css3_box_shadow_layers(&semantic, 0u, 0, &layers) == ATHENA_STATUS_NOT_COMPILED);
    BORDER_DISABLED_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    printf("CSS3 borders: compile-disabled feature 94 rejects records and package: success\n");
    return 0;
}
