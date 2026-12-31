#include "../../../athena.h"
#include <stdio.h>
#include <string.h>

#define FRAGMENT_CHECK(expression) \
    if (!(expression)) { printf("CSS3 fragmentation check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

ATHENA_STATIC_ASSERT(sizeof(athena_css3_fragmentation_t) == 12u,
    "Fragmentation record size must remain 12 bytes");
ATHENA_STATIC_ASSERT(sizeof(athena_css3_inline_fragment_t) == 16u,
    "Inline fragment record size must remain 16 bytes");

int main(void)
{
    const athena_feature_set_t compiled = athena_get_compiled_feature_extensions();
    athena_css3_fragmentation_t record;
    athena_css3_fragmentation_t query;
    athena_css3_inline_fragment_t fragment;
    athena_feature_extension_t extension;
    uint8_t advance = 0u;
    uint8_t edges = 0u;
    FRAGMENT_CHECK(athena_feature_set_contains_extension(&compiled,
        ATHENA_FEATURE_FRAGMENTATION_3));
    memset(&record, 0, sizeof(record));
    record.orphans = 2u;
    record.widows = 2u;
    record.break_before = ATHENA_CSS3_BREAK_PAGE;
    FRAGMENT_CHECK(athena_css3_fragmentation_break(&record, ATHENA_CSS3_BREAK_AUTO,
        ATHENA_CSS3_FRAGMENT_CONTEXT_PAGE, 0u, &advance) == ATHENA_STATUS_SUCCESS && advance == 1u);
    record.break_before = ATHENA_CSS3_BREAK_LEFT;
    FRAGMENT_CHECK(athena_css3_fragmentation_break(&record, ATHENA_CSS3_BREAK_AUTO,
        ATHENA_CSS3_FRAGMENT_CONTEXT_PAGE, 0u, &advance) == ATHENA_STATUS_SUCCESS && advance == 1u);
    FRAGMENT_CHECK(athena_css3_fragmentation_break(&record, ATHENA_CSS3_BREAK_AUTO,
        ATHENA_CSS3_FRAGMENT_CONTEXT_PAGE, 1u, &advance) == ATHENA_STATUS_SUCCESS && advance == 2u);
    record.break_before = ATHENA_CSS3_BREAK_RIGHT;
    FRAGMENT_CHECK(athena_css3_fragmentation_break(&record, ATHENA_CSS3_BREAK_AUTO,
        ATHENA_CSS3_FRAGMENT_CONTEXT_PAGE, 0u, &advance) == ATHENA_STATUS_SUCCESS && advance == 2u);
    FRAGMENT_CHECK(athena_css3_fragmentation_break(&record, ATHENA_CSS3_BREAK_AUTO,
        ATHENA_CSS3_FRAGMENT_CONTEXT_PAGE, 1u, &advance) == ATHENA_STATUS_SUCCESS && advance == 1u);
    record.break_before = ATHENA_CSS3_BREAK_AUTO;
    FRAGMENT_CHECK(athena_css3_fragmentation_break(&record, ATHENA_CSS3_BREAK_PAGE,
        ATHENA_CSS3_FRAGMENT_CONTEXT_PAGE, 0u, &advance) == ATHENA_STATUS_SUCCESS && advance == 1u);
    record.break_before = ATHENA_CSS3_BREAK_COLUMN;
    FRAGMENT_CHECK(athena_css3_fragmentation_break(&record, ATHENA_CSS3_BREAK_AUTO,
        ATHENA_CSS3_FRAGMENT_CONTEXT_COLUMN, 0u, &advance) == ATHENA_STATUS_SUCCESS && advance == 1u);
    record.break_before = ATHENA_CSS3_BREAK_AUTO;
    FRAGMENT_CHECK(athena_css3_fragmentation_break(&record, ATHENA_CSS3_BREAK_PAGE,
        ATHENA_CSS3_FRAGMENT_CONTEXT_COLUMN, 0u, &advance) == ATHENA_STATUS_SUCCESS && advance == 0u);
    record.break_before = ATHENA_CSS3_BREAK_REGION;
    FRAGMENT_CHECK(athena_css3_fragmentation_break(&record, ATHENA_CSS3_BREAK_AUTO,
        ATHENA_CSS3_FRAGMENT_CONTEXT_REGION, 0u, &advance) == ATHENA_STATUS_SUCCESS && advance == 1u);
    record.break_inside = ATHENA_CSS3_BREAK_AVOID;
    FRAGMENT_CHECK(athena_css3_fragmentation_break(&record, ATHENA_CSS3_BREAK_AUTO,
        ATHENA_CSS3_FRAGMENT_CONTEXT_PAGE, 0u, &advance) == ATHENA_STATUS_SUCCESS && advance == 0u);
    record.break_inside = ATHENA_CSS3_BREAK_PAGE;
    FRAGMENT_CHECK(athena_css3_fragmentation_break(&record, ATHENA_CSS3_BREAK_AUTO,
        ATHENA_CSS3_FRAGMENT_CONTEXT_PAGE, 0u, &advance) == ATHENA_STATUS_INVALID_ARGUMENT);
    record.break_inside = ATHENA_CSS3_BREAK_AUTO;
    FRAGMENT_CHECK(athena_css3_fragmentation_break(&record, 255u,
        ATHENA_CSS3_FRAGMENT_CONTEXT_PAGE, 0u, &advance) == ATHENA_STATUS_INVALID_ARGUMENT);
    FRAGMENT_CHECK(athena_css3_fragmentation_break(&record, ATHENA_CSS3_BREAK_AUTO,
        0u, 0u, &advance) == ATHENA_STATUS_INVALID_ARGUMENT);
    memset(&fragment, 0, sizeof(fragment));
    fragment.glyph_count = 3u;
    fragment.line_height_q4 = 160u;
    fragment.flags = ATHENA_CSS3_FRAGMENT_FIRST | ATHENA_CSS3_FRAGMENT_LAST;
    FRAGMENT_CHECK(athena_css3_fragmentation_edges(&fragment, ATHENA_CSS3_DECORATION_CLONE,
        &edges) == ATHENA_STATUS_SUCCESS && edges == ATHENA_CSS3_FRAGMENT_EDGES_ALL);
    FRAGMENT_CHECK(athena_css3_fragmentation_edges(&fragment, ATHENA_CSS3_DECORATION_SLICE,
        &edges) == ATHENA_STATUS_SUCCESS && edges == ATHENA_CSS3_FRAGMENT_EDGES_ALL);
    fragment.flags = ATHENA_CSS3_FRAGMENT_FIRST;
    FRAGMENT_CHECK(athena_css3_fragmentation_edges(&fragment, ATHENA_CSS3_DECORATION_SLICE,
        &edges) == ATHENA_STATUS_SUCCESS &&
        (edges & ATHENA_CSS3_FRAGMENT_EDGE_RIGHT) == 0u &&
        (edges & ATHENA_CSS3_FRAGMENT_EDGE_LEFT) != 0u);
    fragment.flags = ATHENA_CSS3_FRAGMENT_LAST;
    FRAGMENT_CHECK(athena_css3_fragmentation_edges(&fragment, ATHENA_CSS3_DECORATION_SLICE,
        &edges) == ATHENA_STATUS_SUCCESS &&
        (edges & ATHENA_CSS3_FRAGMENT_EDGE_LEFT) == 0u &&
        (edges & ATHENA_CSS3_FRAGMENT_EDGE_RIGHT) != 0u);
    fragment.flags = 0u;
    FRAGMENT_CHECK(athena_css3_fragmentation_edges(&fragment, ATHENA_CSS3_DECORATION_CLONE,
        &edges) == ATHENA_STATUS_INVALID_ARGUMENT);
    fragment.flags = ATHENA_CSS3_FRAGMENT_FIRST;
    fragment.glyph_count = 0u;
    FRAGMENT_CHECK(athena_css3_fragmentation_edges(&fragment, ATHENA_CSS3_DECORATION_CLONE,
        &edges) == ATHENA_STATUS_INVALID_ARGUMENT);
    {
        const float padding[4] = {1.0f, 2.0f, 3.0f, 4.0f};
        const uint16_t widths[4] = {16u, 32u, 48u, 64u};
        float rect[4];
        fragment.flags = ATHENA_CSS3_FRAGMENT_FIRST;
        fragment.glyph_count = 1u;
        fragment.line_height_q4 = 160u;
        FRAGMENT_CHECK(athena_css3_fragmentation_rect(&fragment, padding, widths,
            ATHENA_CSS3_DECORATION_CLONE, 10.0f, 20.0f, 40.0f, rect) == ATHENA_STATUS_SUCCESS &&
            rect[0] == 2.0f && rect[1] == 18.0f && rect[2] == 52.0f && rect[3] == 18.0f);
        FRAGMENT_CHECK(athena_css3_fragmentation_rect(&fragment, padding, widths,
            ATHENA_CSS3_DECORATION_SLICE, 10.0f, 20.0f, 40.0f, rect) == ATHENA_STATUS_SUCCESS &&
            rect[0] == 2.0f && rect[1] == 18.0f && rect[2] == 50.0f && rect[3] == 18.0f);
        FRAGMENT_CHECK(athena_css3_fragmentation_rect(&fragment, padding, widths,
            ATHENA_CSS3_DECORATION_CLONE, 10.0f, 20.0f, -1.0f, rect) ==
            ATHENA_STATUS_INVALID_ARGUMENT);
    }
    extension = athena_feature_extension_create();
    FRAGMENT_CHECK(athena_feature_extension_set_feature(&extension,
        ATHENA_FEATURE_FRAGMENTATION_3, 0u) == ATHENA_STATUS_SUCCESS);
    FRAGMENT_CHECK(athena_css3_fragmentation_at(0, 0u, &extension, &query) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE);
    FRAGMENT_CHECK(athena_css3_fragmentation(0, 0u, &extension, &query) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE);
    FRAGMENT_CHECK(athena_css3_inline_fragment_at(0, 0u, &extension, &fragment) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE);
    FRAGMENT_CHECK(athena_css3_inline_fragment(0, 0u, 0u, &extension, &fragment) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE);
    printf("CSS3 fragmentation: compact records, break resolution and decoration edges: success\n");
    return 0;
}
