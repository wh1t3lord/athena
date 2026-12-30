#include "../../support/render_test.h"

#define SYNTAX_DISABLED_CHECK(expression) \
    if (!(expression)) { printf("CSS Syntax disabled check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[65536];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_semantic_image_t image = {0};
    athena_css_syntax_cursor_t cursor;
    athena_css_syntax_token_t token;
    athena_package_section_view_t tokens;
    const athena_feature_set_t features = athena_get_compiled_feature_extensions();
    if (argc != 2) return 1;
    SYNTAX_DISABLED_CHECK(!athena_feature_set_contains_extension(&features, ATHENA_FEATURE_CSS_SYNTAX_3));
    SYNTAX_DISABLED_CHECK(athena_css_syntax_cursor_init(&cursor, athena_text_view_from_z("x"), 0) ==
        ATHENA_STATUS_NOT_COMPILED);
    SYNTAX_DISABLED_CHECK(athena_css_syntax_next(&cursor, &token) == ATHENA_STATUS_NOT_COMPILED);
    SYNTAX_DISABLED_CHECK(athena_css_syntax_tokens(&image, 0u, &tokens) == ATHENA_STATUS_NOT_COMPILED);
    SYNTAX_DISABLED_CHECK(athena_css_syntax_token_at(&image, 0u, &token) == ATHENA_STATUS_NOT_COMPILED);
    SYNTAX_DISABLED_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    printf("CSS Syntax 3: compile-disabled feature 85 rejects cursor and package: success\n");
    return 0;
}
