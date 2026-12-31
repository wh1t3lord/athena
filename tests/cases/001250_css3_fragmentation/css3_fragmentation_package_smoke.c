#include "../../support/render_test.h"
#include <stdio.h>
#include <string.h>

#define PACKAGE_CHECK(expression) \
    if (!(expression)) { printf("CSS3 fragmentation package check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

typedef struct fragment_expected_t
{
    const char* id;
    uint8_t before;
    uint8_t after;
    uint8_t inside;
    uint8_t decoration;
    uint8_t orphans;
    uint8_t widows;
} fragment_expected_t;

static const fragment_expected_t expected[] = {
    {"before", 3u, 0u, 0u, 0u, 2u, 2u}, {"after", 0u, 5u, 0u, 0u, 2u, 2u},
    {"avoid", 0u, 0u, 2u, 0u, 2u, 2u}, {"column", 9u, 8u, 8u, 0u, 2u, 2u},
    {"region", 11u, 10u, 10u, 0u, 2u, 2u}, {"legacy", 3u, 1u, 1u, 0u, 2u, 2u},
    {"recto", 6u, 0u, 0u, 0u, 2u, 2u}, {"verso", 0u, 7u, 0u, 0u, 2u, 2u},
    {"decor", 2u, 0u, 1u, 1u, 3u, 4u}, {"inherit", 2u, 0u, 0u, 1u, 3u, 4u},
    {"invalid", 4u, 0u, 0u, 0u, 2u, 2u}, {"clone", 0u, 0u, 0u, 1u, 2u, 2u},
    {"slice", 0u, 0u, 0u, 0u, 2u, 2u}
};

static uint16_t fragment_id(const athena_semantic_image_t* semantic, const char* id)
{
    for (uint16_t index = 0u; index < semantic->nodes.count; ++index)
    {
        athena_dom_attribute_t attribute;
        athena_text_view_t value;
        if (athena_dom_attribute_find(semantic, index, athena_text_view_from_z("id"), &attribute) &&
            athena_semantic_string(semantic, attribute.value_id, &value) &&
            athena_text_view_equal(value, athena_text_view_make(id, (uint32_t)strlen(id)))) return index;
    }
    return ATHENA_INVALID_ID16;
}

static int check_main(const char* path)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[32768];
    athena_package_t package;
    athena_semantic_image_t semantic = {0};
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    PACKAGE_CHECK(athena_test_render_open(path, bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    PACKAGE_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    PACKAGE_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    {
        athena_package_section_t styles;
        athena_package_section_t fragments;
        PACKAGE_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_FRAGMENTATION_3, &styles));
        PACKAGE_CHECK(styles.count == 18u && styles.stride == 12u && styles.version == 1u);
        PACKAGE_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_INLINE_FRAGMENTS_3, &fragments));
        PACKAGE_CHECK(fragments.count == 4u && fragments.stride == 16u && fragments.version == 1u);
        for (uint16_t index = 0u; index < styles.count; ++index)
        {
            athena_css3_fragmentation_t record, lookup;
            PACKAGE_CHECK(athena_css3_fragmentation_at(&semantic, index, 0, &record) == ATHENA_STATUS_SUCCESS);
            PACKAGE_CHECK(athena_css3_fragmentation(&semantic, record.node_index, 0, &lookup) ==
                ATHENA_STATUS_SUCCESS && memcmp(&record, &lookup, sizeof(record)) == 0);
        }
        for (uint16_t index = 0u; index < fragments.count; ++index)
        {
            athena_css3_inline_fragment_t record, lookup;
            PACKAGE_CHECK(athena_css3_inline_fragment_at(&semantic, index, 0, &record) ==
                ATHENA_STATUS_SUCCESS && record.glyph_count != 0u);
            PACKAGE_CHECK(athena_css3_inline_fragment(&semantic, record.node_index,
                record.fragment_index, 0, &lookup) == ATHENA_STATUS_SUCCESS &&
                memcmp(&record, &lookup, sizeof(record)) == 0);
            {
                const uint16_t expected_glyphs[4] = {5u, 3u, 7u, 1u};
                PACKAGE_CHECK(record.glyph_count == expected_glyphs[index]);
            }
            if ((index & 1u) == 0u)
            {
                PACKAGE_CHECK((record.flags & ATHENA_CSS3_FRAGMENT_FIRST) != 0u &&
                    (record.flags & ATHENA_CSS3_FRAGMENT_LAST) == 0u);
            }
            else
            {
                PACKAGE_CHECK((record.flags & ATHENA_CSS3_FRAGMENT_LAST) != 0u);
            }
            PACKAGE_CHECK(record.line_height_q4 == 320u);
        }
        {
            athena_css3_inline_fragment_t record;
            uint16_t original;
            PACKAGE_CHECK(athena_css3_inline_fragment_at(&semantic, 0u, 0, &record) == ATHENA_STATUS_SUCCESS);
            PACKAGE_CHECK(athena_css3_inline_fragment(&semantic, record.node_index, 2u, 0, &record) ==
                ATHENA_STATUS_UNSUPPORTED_FEATURE);
            memcpy(&original, package.payload + fragments.offset + 12u, sizeof(original));
            original |= (uint16_t)ATHENA_CSS3_FRAGMENT_LAST;
            memcpy((void*)(package.payload + fragments.offset + 12u), &original, sizeof(original));
            PACKAGE_CHECK(athena_css3_inline_fragment_at(&semantic, 0u, 0, &record) ==
                ATHENA_STATUS_UNSUPPORTED_FORMAT);
            original &= (uint16_t)~ATHENA_CSS3_FRAGMENT_LAST;
            memcpy((void*)(package.payload + fragments.offset + 12u), &original, sizeof(original));
            PACKAGE_CHECK(athena_css3_inline_fragment_at(&semantic, 0u, 0, &record) == ATHENA_STATUS_SUCCESS);
        }
    }
    for (uint16_t index = 0u; index < sizeof(expected) / sizeof(expected[0]); ++index)
    {
        const fragment_expected_t* item = expected + index;
        athena_css3_fragmentation_t record;
        const uint16_t node = fragment_id(&semantic, item->id);
        PACKAGE_CHECK(node != ATHENA_INVALID_ID16);
        PACKAGE_CHECK(athena_css3_fragmentation(&semantic, node, 0, &record) == ATHENA_STATUS_SUCCESS);
        PACKAGE_CHECK(record.break_before == item->before && record.break_after == item->after &&
            record.break_inside == item->inside && record.decoration_break == item->decoration &&
            record.orphans == item->orphans && record.widows == item->widows && record.reserved == 0u);
    }
    printf("CSS3 fragmentation package: computed records, preorder and malformed rejection: success\n");
    return 0;
}

static int check_pages(const char* path)
{
    static const uint16_t ranges[6][8] = {
        {0u, 3u, 0u, 1u, 0u, 1u, 0u, 2u}, {3u, 2u, 1u, 2u, 1u, 2u, 2u, 4u},
        {65535u, 0u, 65535u, 0u, 65535u, 0u, 65535u, 0u},
        {5u, 1u, 3u, 1u, 3u, 1u, 6u, 2u},
        {65535u, 0u, 65535u, 0u, 65535u, 0u, 65535u, 0u},
        {6u, 2u, 4u, 2u, 4u, 2u, 8u, 4u}
    };
    ATHENA_ALIGNAS(64) uint8_t bytes[16384];
    athena_package_t package;
    athena_semantic_image_t semantic = {0};
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    uint16_t count = 0u;
    PACKAGE_CHECK(athena_test_render_open(path, bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    PACKAGE_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    PACKAGE_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    PACKAGE_CHECK(athena_css2_page_count(&semantic, &count) == ATHENA_STATUS_SUCCESS && count == 6u);
    for (uint16_t index = 0u; index < count; ++index)
    {
        athena_css2_page_t page;
        PACKAGE_CHECK(athena_css2_page(&semantic, index, &page) == ATHENA_STATUS_SUCCESS);
        PACKAGE_CHECK(page.page_index == index && page.viewport_width == 320u &&
            page.viewport_height == 100u && page.first_box == ranges[index][0] &&
            page.box_count == ranges[index][1] && page.first_text == ranges[index][2] &&
            page.text_count == ranges[index][3] && page.first_glyph == ranges[index][4] &&
            page.glyph_count == ranges[index][5] && page.first_command == ranges[index][6] &&
            page.command_count == ranges[index][7]);
    }
    {
        athena_css2_page_t page;
        athena_css2_page_style_t style;
        athena_css3_fragmentation_t record;
        uint8_t advance = 0u;
        PACKAGE_CHECK(athena_css2_page(&semantic, 6u, &page) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        PACKAGE_CHECK(athena_css2_page_style(&semantic, fragment_id(&semantic, "forced"), &style) ==
            ATHENA_STATUS_SUCCESS && style.page_index == 1u);
        PACKAGE_CHECK(athena_css2_page_style(&semantic, fragment_id(&semantic, "after"), &style) ==
            ATHENA_STATUS_SUCCESS && style.page_index == 1u);
        PACKAGE_CHECK(athena_css2_page_style(&semantic, fragment_id(&semantic, "avoid"), &style) ==
            ATHENA_STATUS_SUCCESS && style.page_index == 3u);
        PACKAGE_CHECK(athena_css2_page_style(&semantic, fragment_id(&semantic, "left"), &style) ==
            ATHENA_STATUS_SUCCESS && style.page_index == 5u);
        PACKAGE_CHECK(athena_css3_fragmentation(&semantic, fragment_id(&semantic, "after"), 0, &record) ==
            ATHENA_STATUS_SUCCESS && record.break_after == ATHENA_CSS3_BREAK_LEFT);
        record.break_before = ATHENA_CSS3_BREAK_AUTO;
        PACKAGE_CHECK(athena_css3_fragmentation_break(&record, ATHENA_CSS3_BREAK_LEFT,
            ATHENA_CSS3_FRAGMENT_CONTEXT_PAGE, 1u, &advance) == ATHENA_STATUS_SUCCESS && advance == 2u);
        PACKAGE_CHECK(athena_css3_fragmentation(&semantic, fragment_id(&semantic, "left"), 0, &record) ==
            ATHENA_STATUS_SUCCESS);
        PACKAGE_CHECK(athena_css3_fragmentation_break(&record, ATHENA_CSS3_BREAK_AUTO,
            ATHENA_CSS3_FRAGMENT_CONTEXT_PAGE, 3u, &advance) == ATHENA_STATUS_SUCCESS && advance == 2u);
    }
    printf("CSS3 fragmentation pages: six bounded ranges and two blank parity pages: success\n");
    return 0;
}

int main(int argc, char** argv)
{
    if (argc != 3) return 1;
    if (check_main(argv[1]) != 0) return 1;
    return check_pages(argv[2]);
}
