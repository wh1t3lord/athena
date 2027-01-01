#include "../../support/render_test.h"
#include <stdio.h>

#define TABLE_DISPLAY_CHECK(expression) \
    if (!(expression)) { printf("CSS3 table display check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

ATHENA_STATIC_ASSERT(sizeof(athena_css3_display_t) == 12u, "Display3 ABI changed");
ATHENA_STATIC_ASSERT(sizeof(athena_css2_table_t) == 32u, "CSS2 table ABI changed");

static uint8_t same_section(const athena_package_t* shared, const athena_package_t* legacy,
    uint16_t id)
{
    athena_package_section_t a, b;
    if (!athena_package_section_find(&shared->header, shared->payload, id, &a) ||
        !athena_package_section_find(&legacy->header, legacy->payload, id, &b) ||
        a.flags != b.flags || a.version != b.version || a.stride != b.stride ||
        a.count != b.count || a.size != b.size) return 0u;
    return (uint8_t)(memcmp(shared->payload + a.offset, legacy->payload + b.offset, a.size) == 0);
}

int main(int argc, char** argv)
{
    static const uint16_t equal_sections[] = {
        1u, 3u, 5u, 6u, 16u, 17u, 18u, 20u, 21u, 22u, 24u, 25u, 26u, 27u, 28u, 70u
    };
    ATHENA_ALIGNAS(64) uint8_t shared_bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    ATHENA_ALIGNAS(64) uint8_t legacy_bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    athena_package_t shared, legacy;
    athena_paint_frame_t shared_frame, legacy_frame;
    athena_test_render_io_t shared_io, legacy_io;
    athena_semantic_image_t semantic;
    uint16_t index;
    if (argc != 3) return 1;
    TABLE_DISPLAY_CHECK(athena_test_render_open(argv[1], shared_bytes,
        (uint32_t)sizeof(shared_bytes), &shared, &shared_frame, &shared_io) == ATHENA_STATUS_SUCCESS &&
        shared.read_calls == 2u);
    TABLE_DISPLAY_CHECK(athena_test_render_open(argv[2], legacy_bytes,
        (uint32_t)sizeof(legacy_bytes), &legacy, &legacy_frame, &legacy_io) == ATHENA_STATUS_SUCCESS &&
        legacy.read_calls == 2u);
    TABLE_DISPLAY_CHECK(athena_semantic_open(&shared, &semantic) == ATHENA_STATUS_SUCCESS);
    for (index = 0u; index < sizeof(equal_sections) / sizeof(equal_sections[0]); ++index)
    {
        if (!same_section(&shared, &legacy, equal_sections[index]))
        {
            printf("CSS3 table display cross-profile section mismatch: %u\n",
                (unsigned)equal_sections[index]);
            return 1;
        }
    }
    {
        athena_package_section_t display, tables;
        athena_package_feature_extensions_t requirements;
        TABLE_DISPLAY_CHECK(athena_package_section_find(&shared.header, shared.payload,
            ATHENA_PACKAGE_SECTION_DISPLAY_3, &display) != 0u);
        TABLE_DISPLAY_CHECK(athena_package_section_find(&shared.header, shared.payload,
            ATHENA_PACKAGE_SECTION_CSS_2_TABLE, &tables) != 0u);
        TABLE_DISPLAY_CHECK(display.count == 49u && display.stride == 12u &&
            tables.count == 42u && tables.stride == 32u);
        TABLE_DISPLAY_CHECK(athena_package_feature_extensions(&shared, &requirements) == ATHENA_STATUS_SUCCESS);
        for (index = 0u; index < ATHENA_FEATURE_EXTENSION_WORD_COUNT; ++index)
        {
            TABLE_DISPLAY_CHECK(requirements.required_features[index] == 0u);
            TABLE_DISPLAY_CHECK(requirements.optional_features[index] ==
                (index == 0u ? 16384u : index == 2u ? 16u : 0u));
        }
    }
    {
        athena_package_section_t section;
        athena_package_section_view_t view;
        TABLE_DISPLAY_CHECK(athena_package_section_find(&shared.header, shared.payload,
            ATHENA_PACKAGE_SECTION_DISPLAY_3, &section) != 0u);
        TABLE_DISPLAY_CHECK(athena_package_section_view(&shared.header, shared.payload, &section,
            &view) == ATHENA_STATUS_SUCCESS);
        for (index = 0u; index < view.count; ++index)
        {
            athena_css3_display_t current, previous;
            TABLE_DISPLAY_CHECK(athena_css3_display_at(&semantic, index, 0, &current) ==
                ATHENA_STATUS_SUCCESS);
            if (index != 0u)
            {
                TABLE_DISPLAY_CHECK(athena_css3_display_at(&semantic, (uint16_t)(index - 1u), 0,
                    &previous) == ATHENA_STATUS_SUCCESS);
                TABLE_DISPLAY_CHECK(previous.node_index < current.node_index);
            }
        }
    }
    {
        athena_package_section_t section;
        athena_package_section_view_t table_view;
        TABLE_DISPLAY_CHECK(athena_package_section_find(&shared.header, shared.payload,
            ATHENA_PACKAGE_SECTION_CSS_2_TABLE, &section) != 0u);
        TABLE_DISPLAY_CHECK(athena_package_section_view(&shared.header, shared.payload, &section,
            &table_view) == ATHENA_STATUS_SUCCESS);
        for (index = 0u; index < table_view.count; ++index)
        {
        athena_css2_table_t table, table_lookup;
        athena_css3_display_t display;
        uint16_t node;
        memcpy(&table, table_view.data + (size_t)index * sizeof(table), sizeof(table));
        node = table.node_index;
        TABLE_DISPLAY_CHECK(athena_css2_table(&semantic, node, &table_lookup) == ATHENA_STATUS_SUCCESS &&
            memcmp(&table, &table_lookup, sizeof(table)) == 0);
        TABLE_DISPLAY_CHECK(athena_css3_display(&semantic, node, 0, &display) == ATHENA_STATUS_SUCCESS);
        if (table.display == ATHENA_CSS2_TABLE_INLINE || table.display == ATHENA_CSS2_TABLE_BLOCK)
        {
            TABLE_DISPLAY_CHECK(display.outer == (table.display == ATHENA_CSS2_TABLE_INLINE ?
                ATHENA_CSS3_OUTER_INLINE : ATHENA_CSS3_OUTER_BLOCK));
            TABLE_DISPLAY_CHECK(display.inner == ATHENA_CSS3_INNER_TABLE &&
                (display.flags & ATHENA_CSS3_DISPLAY_INTERNAL) == 0u);
        }
        else
        {
            if (display.outer != ATHENA_CSS3_OUTER_BLOCK ||
                display.inner != ATHENA_CSS3_INNER_FLOW ||
                (display.flags & ATHENA_CSS3_DISPLAY_INTERNAL) == 0u ||
                display.internal != table.display - 2u)
                printf("CSS3 table display node=%u table=%u outer=%u inner=%u flags=%u internal=%u\n",
                    (unsigned)node, (unsigned)table.display, (unsigned)display.outer,
                    (unsigned)display.inner, (unsigned)display.flags, (unsigned)display.internal);
            TABLE_DISPLAY_CHECK(display.outer == ATHENA_CSS3_OUTER_BLOCK &&
                display.inner == ATHENA_CSS3_INNER_FLOW &&
                (display.flags & ATHENA_CSS3_DISPLAY_INTERNAL) != 0u &&
                display.internal == table.display - 2u);
        }
        TABLE_DISPLAY_CHECK(display.node_index == node && display.reserved == 0u);
        }
    }
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        athena_css3_display_t display;
        TABLE_DISPLAY_CHECK(athena_feature_extension_set_feature(&extension,
            ATHENA_FEATURE_DISPLAY_3, 0u) == ATHENA_STATUS_SUCCESS);
        TABLE_DISPLAY_CHECK(athena_css3_display_at(&semantic, 0u, &extension, &display) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    printf("CSS3 table display: 49 records, 42 mappings and byte-exact CSS2 layout/paint: success\n");
    return 0;
}
