#include "../../support/render_test.h"

#define POSITION_DISABLED_CHECK(expression) \
    if (!(expression)) { printf("CSS3 position disabled check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[32768];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_semantic_image_t semantic = {0};
    athena_css3_position_t record;
    float used = 0.0f, x = 0.0f, y = 0.0f;
    const athena_feature_set_t compiled = athena_get_compiled_feature_extensions();
    if (argc != 2) return 1;
    POSITION_DISABLED_CHECK(!athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_POSITION_3));
    POSITION_DISABLED_CHECK(athena_css3_position_at(&semantic, 0u, 0, &record) == ATHENA_STATUS_NOT_COMPILED);
    POSITION_DISABLED_CHECK(athena_css3_position(&semantic, 0u, 0, &record) == ATHENA_STATUS_NOT_COMPILED);
    POSITION_DISABLED_CHECK(athena_css3_position_inset(&record, 0u, 100.0f, 0.0f, &used) ==
        ATHENA_STATUS_NOT_COMPILED);
    POSITION_DISABLED_CHECK(athena_css3_position_sticky(&record, 0.0f, 0.0f, 0.0f, 0.0f,
        50.0f, 20.0f, 640.0f, 480.0f, &x, &y) == ATHENA_STATUS_NOT_COMPILED);
    POSITION_DISABLED_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    printf("CSS3 position: compile-disabled feature 102 rejects records, resolvers and package: success\n");
    return 0;
}
