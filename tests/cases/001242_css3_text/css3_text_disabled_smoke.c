#include "../../support/render_test.h"

#define TEXT_DISABLED_CHECK(expression) \
    if (!(expression)) { printf("CSS3 text disabled check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[16384];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_semantic_image_t semantic = {0};
    athena_css3_text_t record;
    athena_css3_text_break_t wrap;
    const athena_feature_set_t compiled = athena_get_compiled_feature_extensions();
    if (argc != 2) return 1;
    TEXT_DISABLED_CHECK(!athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_TEXT_3));
    TEXT_DISABLED_CHECK(athena_css3_text_at(&semantic, 0u, 0, &record) == ATHENA_STATUS_NOT_COMPILED);
    TEXT_DISABLED_CHECK(athena_css3_text(&semantic, 0u, 0, &record) == ATHENA_STATUS_NOT_COMPILED);
    TEXT_DISABLED_CHECK(athena_css3_text_break_at(&semantic, 0u, 0, &wrap) == ATHENA_STATUS_NOT_COMPILED);
    TEXT_DISABLED_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    printf("CSS3 text: compile-disabled feature 96 rejects records and package: success\n");
    return 0;
}
