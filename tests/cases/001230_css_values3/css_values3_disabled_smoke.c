#include "../../support/render_test.h"

#define VALUE_DISABLED_CHECK(expression) \
    if (!(expression)) { printf("CSS Values disabled check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[65536];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_semantic_image_t image = {0};
    athena_css_value_t values[4];
    athena_css_value_t result;
    athena_css_value_context_t context = athena_css_value_context_create();
    athena_package_section_view_t view;
    uint16_t count = 0u;
    const athena_feature_set_t features = athena_get_compiled_feature_extensions();
    if (argc != 2) return 1;
    VALUE_DISABLED_CHECK(!athena_feature_set_contains_extension(&features, ATHENA_FEATURE_CSS_VALUES_3));
    VALUE_DISABLED_CHECK(athena_css_value_parse(athena_text_view_from_z("1px"), 0,
        values, 4u, &count) == ATHENA_STATUS_NOT_COMPILED);
    VALUE_DISABLED_CHECK(athena_css_value_evaluate(values, 1u, &context, &result) == ATHENA_STATUS_NOT_COMPILED);
    VALUE_DISABLED_CHECK(athena_css_values(&image, 0u, 0, &view) == ATHENA_STATUS_NOT_COMPILED);
    VALUE_DISABLED_CHECK(athena_css_value_at(&image, 0u, 0, values) == ATHENA_STATUS_NOT_COMPILED);
    VALUE_DISABLED_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    printf("CSS Values 3: compile-disabled feature 86 rejects evaluation and package: success\n");
    return 0;
}
