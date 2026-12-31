#include "../../support/render_test.h"
#include <stdio.h>

#define CONTENT_CHECK(expression) \
    if (!(expression)) { printf("CSS3 content check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

ATHENA_STATIC_ASSERT(sizeof(athena_css3_named_string_t) == 16u, "Named string ABI changed");
ATHENA_STATIC_ASSERT(sizeof(athena_css3_content_t) == 16u, "Content operation ABI changed");

static uint16_t content_node(const athena_semantic_image_t* semantic, const char* id)
{
    const size_t size = strlen(id);
    uint16_t index;
    for (index = 0u; index < semantic->nodes.count; ++index)
    {
        athena_dom_attribute_t attribute;
        athena_text_view_t text;
        if (!athena_dom_attribute_find(semantic, index, athena_text_view_make("id", 2u),
            &attribute) || !athena_semantic_string(semantic, attribute.value_id, &text)) continue;
        if (text.size == size && memcmp(text.data, id, size) == 0) return index;
    }
    return ATHENA_INVALID_ID16;
}

static int expect_named(const athena_semantic_image_t* semantic, uint16_t node,
    const char* name, const char* expected)
{
    athena_css3_named_string_t record;
    athena_text_view_t text;
    CONTENT_CHECK(athena_css3_named_string(semantic, node, athena_text_view_from_z(name), 0,
        &record) == ATHENA_STATUS_SUCCESS);
    CONTENT_CHECK(athena_css3_named_string_text(semantic, &record, &text) == ATHENA_STATUS_SUCCESS);
    CONTENT_CHECK(athena_text_view_equal(text, athena_text_view_from_z(expected)) != 0u);
    return 0;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_semantic_image_t semantic;
    static const char expected[] =
        "Chapter 1LoomingsChapter 1: Loomings!IntroMetaI"
        "Chapter 1: Loomings/SecondOverride/SecondROut";
    uint16_t index;
    if (argc != 2) return 1;
    CONTENT_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS && package.read_calls == 2u);
    CONTENT_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    {
        athena_package_section_t named;
        athena_package_section_t operations;
        athena_package_section_t pool;
        CONTENT_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_NAMED_STRINGS_3, &named) != 0u);
        CONTENT_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CONTENT_3, &operations) != 0u);
        CONTENT_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CONTENT_STRINGS_3, &pool) != 0u);
        CONTENT_CHECK(named.count == 3u && named.stride == 16u && operations.stride == 16u &&
            operations.count == 7u && pool.size == 37u);
    }
    CONTENT_CHECK(expect_named(&semantic, content_node(&semantic, "chapter"), "heading",
        "Chapter 1: Loomings") == 0);
    CONTENT_CHECK(expect_named(&semantic, content_node(&semantic, "second"), "heading",
        "SecondOverride") == 0);
    CONTENT_CHECK(expect_named(&semantic, content_node(&semantic, "intro"), "intro-name", "Meta") == 0);
    CONTENT_CHECK(expect_named(&semantic, content_node(&semantic, "intro"), "heading",
        "Chapter 1: Loomings") == 0);
    CONTENT_CHECK(expect_named(&semantic, content_node(&semantic, "output"), "heading",
        "SecondOverride") == 0);
    CONTENT_CHECK(frame.layout.glyphs.count == sizeof(expected) - 1u);
    for (index = 0u; index < frame.layout.glyphs.count; ++index)
    {
        athena_layout_glyph_t glyph;
        memcpy(&glyph, frame.layout.glyphs.data + (size_t)index * sizeof(glyph), sizeof(glyph));
        if (glyph.codepoint != (uint8_t)expected[index])
        {
            uint16_t dump;
            printf("Content glyph %u: %08x/%02x; nearby:", (unsigned)index,
                (unsigned)glyph.codepoint, (unsigned)(uint8_t)expected[index]);
            for (dump = index > 4u ? index - 4u : 0u; dump < index + 8u &&
                dump < frame.layout.glyphs.count; ++dump)
            {
                memcpy(&glyph, frame.layout.glyphs.data + (size_t)dump * sizeof(glyph), sizeof(glyph));
                printf(" %u:%08x", (unsigned)dump, (unsigned)glyph.codepoint);
            }
            printf("\n");
            return 1;
        }
    }
    {
        static const uint8_t kinds[7] = {
            ATHENA_CSS3_CONTENT_BEFORE, ATHENA_CSS3_CONTENT_TEXT,
            ATHENA_CSS3_STRING_FIRST_EXCEPT, ATHENA_CSS3_STRING_LAST,
            ATHENA_CSS3_CONTENT_FIRST_LETTER, ATHENA_CSS3_STRING_FIRST,
            ATHENA_CSS3_STRING_LAST
        };
        static const uint16_t glyph_counts[7] = {0u, 0u, 19u, 4u, 1u, 19u, 14u};
        static const uint16_t box_nodes[4] = {6u, 9u, 12u, 15u};
        static const float box_positions[4] = {0.0f, 16.0f, 32.0f, 48.0f};
        const uint16_t intro = content_node(&semantic, "intro");
        CONTENT_CHECK(frame.layout.texts.count == 15u);
        for (index = 0u; index < 7u; ++index)
        {
            athena_css3_content_t operation;
            CONTENT_CHECK(athena_css3_content_at(&semantic, index, 0, &operation) ==
                ATHENA_STATUS_SUCCESS);
            CONTENT_CHECK(operation.kind == kinds[index] && operation.glyph_count == glyph_counts[index]);
            if (operation.glyph_count != 0u)
            {
                CONTENT_CHECK(operation.first_glyph < frame.layout.glyphs.count &&
                    operation.first_glyph + operation.glyph_count <= frame.layout.glyphs.count &&
                    operation.text_count == 1u && operation.first_text < frame.layout.texts.count);
            }
            else
            {
                CONTENT_CHECK(operation.first_glyph == ATHENA_INVALID_ID16 &&
                    operation.first_text == ATHENA_INVALID_ID16 && operation.text_count == 0u);
            }
        }
        for (index = 0u; index < frame.layout.texts.count; ++index)
        {
            athena_layout_text_t text;
            memcpy(&text, frame.layout.texts.data + (size_t)index * sizeof(text), sizeof(text));
            if (text.first_glyph == 42u)
            {
                CONTENT_CHECK(text.node_index == intro && text.y == 16.0f && text.glyph_count == 4u &&
                    (text.flags & ATHENA_LAYOUT_TEXT_GENERATED) != 0u);
            }
            if (text.first_glyph == 46u)
            {
                CONTENT_CHECK(text.node_index == intro && text.y == 16.0f && text.glyph_count == 1u &&
                    (text.flags & ATHENA_LAYOUT_TEXT_GENERATED) != 0u);
            }
            CONTENT_CHECK(text.y != 32.0f || text.node_index != 11u);
        }
        for (index = 0u; index < frame.layout.boxes.count; ++index)
        {
            athena_layout_box_t box;
            memcpy(&box, frame.layout.boxes.data + (size_t)index * sizeof(box), sizeof(box));
            if (box.node_index == box_nodes[0] || box.node_index == box_nodes[1] ||
                box.node_index == box_nodes[2] || box.node_index == box_nodes[3])
            {
                const uint16_t part = (uint16_t)((box.node_index - 6u) / 3u);
                CONTENT_CHECK(box.y == box_positions[part] && box.height == 16.0f && box.width == 640.0f);
            }
        }
    }
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        athena_css3_named_string_t named;
        CONTENT_CHECK(athena_feature_extension_set_feature(&extension,
            ATHENA_FEATURE_CONTENT_3, 0u) == ATHENA_STATUS_SUCCESS);
        CONTENT_CHECK(athena_css3_named_string_at(&semantic, 0u, &extension, &named) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        CONTENT_CHECK(athena_css3_content_at(&semantic, 0u, &extension,
            (athena_css3_content_t*)&named) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    printf("CSS3 content: named strings, content(), string() and linear UTF-8 records: success\n");
    return 0;
}
