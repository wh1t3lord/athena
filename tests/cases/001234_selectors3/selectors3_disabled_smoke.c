#include "../../support/render_test.h"

#define SELECTOR_DISABLED_CHECK(expression) \
    if (!(expression)) { printf("Selectors3 disabled check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[16384];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_semantic_image_t semantic = {0};
    athena_css3_selector_record_t record;
    athena_package_section_view_t view;
    const athena_feature_set_t compiled = athena_get_compiled_feature_extensions();
    if (argc != 2) return 1;
    SELECTOR_DISABLED_CHECK(!athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_SELECTORS_3));
    SELECTOR_DISABLED_CHECK(athena_css3_selector_records(&semantic, 0u, 0u, 0, &view) ==
        ATHENA_STATUS_NOT_COMPILED);
    SELECTOR_DISABLED_CHECK(athena_css3_selector_record_at(&semantic, 0u, 0, &record) ==
        ATHENA_STATUS_NOT_COMPILED);
    SELECTOR_DISABLED_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    printf("Selectors3: compile-disabled feature 90 rejects records and package: success\n");
    return 0;
}
