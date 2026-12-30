#include "../../support/render_test.h"

#define CASCADE_DISABLED_CHECK(expression) \
    if (!(expression)) { printf("CSS3 cascade disabled check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[16384];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_semantic_image_t semantic = {0};
    athena_css3_cascade_t winner;
    const athena_feature_set_t compiled = athena_get_compiled_feature_extensions();
    if (argc != 2) return 1;
    CASCADE_DISABLED_CHECK(!athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_CSS_CASCADE_3));
    CASCADE_DISABLED_CHECK(athena_css3_cascade_color(&semantic, 0u, 0, &winner) ==
        ATHENA_STATUS_NOT_COMPILED);
    CASCADE_DISABLED_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    printf("CSS3 cascade: compile-disabled feature 89 rejects lookup and package: success\n");
    return 0;
}
