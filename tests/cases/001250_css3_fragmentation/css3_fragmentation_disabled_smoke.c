#include "../../support/render_test.h"
#include <stdio.h>
#include <string.h>

#define DISABLED_CHECK(expression) \
    if (!(expression)) { printf("Fragmentation disabled check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

int main(int argc, char** argv)
{
    const athena_feature_set_t compiled = athena_get_compiled_feature_extensions();
    athena_css3_fragmentation_t record;
    athena_css3_inline_fragment_t fragment;
    uint8_t output = 0u;
    DISABLED_CHECK(!athena_feature_set_contains_extension(&compiled,
        ATHENA_FEATURE_FRAGMENTATION_3));
    memset(&record, 0, sizeof(record));
    memset(&fragment, 0, sizeof(fragment));
    DISABLED_CHECK(athena_css3_fragmentation_at(0, 0u, 0, &record) == ATHENA_STATUS_NOT_COMPILED);
    DISABLED_CHECK(athena_css3_fragmentation(0, 0u, 0, &record) == ATHENA_STATUS_NOT_COMPILED);
    DISABLED_CHECK(athena_css3_inline_fragment_at(0, 0u, 0, &fragment) == ATHENA_STATUS_NOT_COMPILED);
    DISABLED_CHECK(athena_css3_inline_fragment(0, 0u, 0u, 0, &fragment) == ATHENA_STATUS_NOT_COMPILED);
    DISABLED_CHECK(athena_css3_fragmentation_break(&record, 0u,
        ATHENA_CSS3_FRAGMENT_CONTEXT_PAGE, 0u, &output) == ATHENA_STATUS_NOT_COMPILED);
    DISABLED_CHECK(athena_css3_fragmentation_edges(&fragment, 0u, &output) ==
        ATHENA_STATUS_NOT_COMPILED);
    DISABLED_CHECK(athena_css3_fragmentation_rect(&fragment, 0, 0, 0u,
        0.0f, 0.0f, 0.0f, 0) == ATHENA_STATUS_NOT_COMPILED);
    if (argc == 2)
    {
        ATHENA_ALIGNAS(64) uint8_t bytes[32768];
        athena_package_t package;
        athena_paint_frame_t frame;
        athena_test_render_io_t io;
        const athena_status_t status = athena_test_render_open(argv[1], bytes,
            (uint32_t)sizeof(bytes), &package, &frame, &io);
        if (status != ATHENA_STATUS_UNSUPPORTED_FEATURE)
        {
            printf("Fragmentation disabled package returned status %d\n", (int)status);
            return 1;
        }
    }
    else DISABLED_CHECK(argc == 1);
    printf("CSS3 fragmentation: compile-disabled feature 104 rejects records and package: success\n");
    return 0;
}
