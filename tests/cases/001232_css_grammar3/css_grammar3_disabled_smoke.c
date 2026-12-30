#include "../../support/render_test.h"

#define GRAMMAR_DISABLED_CHECK(expression) \
    if (!(expression)) { printf("CSS Grammar disabled check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[65536];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_semantic_image_t image = {0};
    athena_css_parse_node_t nodes[4];
    athena_package_section_view_t view;
    uint16_t count = 0u;
    const athena_feature_set_t features = athena_get_compiled_feature_extensions();
    if (argc != 2) return 1;
    GRAMMAR_DISABLED_CHECK(!athena_feature_set_contains_extension(&features, ATHENA_FEATURE_CSS_GRAMMAR_3));
    GRAMMAR_DISABLED_CHECK(athena_css_parse(athena_text_view_from_z("main {}"),
        ATHENA_CSS_PARSE_MODE_STYLESHEET, 0, nodes, 4u, &count) == ATHENA_STATUS_NOT_COMPILED);
    GRAMMAR_DISABLED_CHECK(athena_css_parse_nodes(&image, 0u, 0, &view) == ATHENA_STATUS_NOT_COMPILED);
    GRAMMAR_DISABLED_CHECK(athena_css_parse_node_at(&image, 0u, 0, nodes) == ATHENA_STATUS_NOT_COMPILED);
    GRAMMAR_DISABLED_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    printf("CSS Grammar 3: compile-disabled feature 88 rejects parse and package: success\n");
    return 0;
}
