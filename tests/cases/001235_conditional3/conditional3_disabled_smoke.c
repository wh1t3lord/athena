#include "../../support/render_test.h"

#define CONDITION_DISABLED_CHECK(expression) \
    if (!(expression)) { printf("Conditional3 disabled check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[16384];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_semantic_image_t semantic = {0};
    athena_css3_condition_record_t record;
    uint8_t matches = 0u;
    const athena_feature_set_t compiled = athena_get_compiled_feature_extensions();
    if (argc != 2) return 1;
    CONDITION_DISABLED_CHECK(!athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_CONDITIONAL_3));
    CONDITION_DISABLED_CHECK(athena_css3_supports(athena_text_view_make("display", 7u),
        athena_text_view_make("block", 5u), 0, &matches) == ATHENA_STATUS_NOT_COMPILED);
    CONDITION_DISABLED_CHECK(athena_css3_condition_at(&semantic, 0u, 0, &record) == ATHENA_STATUS_NOT_COMPILED);
    CONDITION_DISABLED_CHECK(athena_css3_condition_evaluate(&semantic, 0u,
        athena_text_view_make("screen", 6u), 0, &matches) == ATHENA_STATUS_NOT_COMPILED);
    CONDITION_DISABLED_CHECK(athena_css3_condition_rule_active(&semantic, 0u,
        athena_text_view_make("screen", 6u), 0, &matches) == ATHENA_STATUS_NOT_COMPILED);
    CONDITION_DISABLED_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    printf("Conditional3: compile-disabled feature 91 rejects support, records and package: success\n");
    return 0;
}
