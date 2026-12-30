#include "../../support/render_test.h"

#define BACKGROUND_DISABLED_CHECK(expression) \
    if (!(expression)) { printf("CSS3 background disabled check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[16384];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_semantic_image_t semantic = {0};
    athena_css3_background_layer_t layer;
    athena_package_section_view_t layers;
    const athena_feature_set_t compiled = athena_get_compiled_feature_extensions();
    if (argc != 2) return 1;
    BACKGROUND_DISABLED_CHECK(!athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_BACKGROUND_3));
    BACKGROUND_DISABLED_CHECK(athena_css3_background_layer_at(&semantic, 0u, 0, &layer) ==
        ATHENA_STATUS_NOT_COMPILED);
    BACKGROUND_DISABLED_CHECK(athena_css3_background_layers(&semantic, 0u, 0, &layers) ==
        ATHENA_STATUS_NOT_COMPILED);
    BACKGROUND_DISABLED_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    printf("CSS3 background: compile-disabled feature 93 rejects records and package: success\n");
    return 0;
}
