#include "../../support/render_test.h"

#define TEXT_CHECK(expression) \
    if (!(expression)) { printf("CSS3 text check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define TEXT_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

ATHENA_STATIC_ASSERT(sizeof(athena_css3_text_t) == 16u, "Text3 record stride changed");
ATHENA_STATIC_ASSERT(sizeof(athena_css3_text_break_t) == 8u, "Text3 break stride changed");

static void text_glyph(const athena_paint_frame_t* frame, uint16_t index, athena_layout_glyph_t* glyph)
{
    memcpy(glyph, frame->layout.glyphs.data + (size_t)index * sizeof(*glyph), sizeof(*glyph));
}

static uint16_t text_node_index(const athena_semantic_image_t* semantic,
    const athena_layout_image_t* layout, uint16_t text_index)
{
    athena_layout_text_t text;
    athena_dom_node_t node;
    if (!athena_layout_text(layout, text_index, &text) ||
        !athena_dom_node(semantic, text.node_index, &node)) return ATHENA_INVALID_ID16;
    return node.parent;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[16384];
    ATHENA_ALIGNAS(64) uint8_t storage[64];
    static const uint8_t expected[17][4] = {
        {0u, 1u, 3u, 0u}, {0u, 0u, 2u, 0u}, {0u, 1u, 3u, 0u}, {0u, 2u, 3u, 0u},
        {1u, 1u, 3u, 0u}, {0u, 1u, 4u, 0u}, {2u, 1u, 3u, 0u}, {0u, 0u, 0u, 0u},
        {0u, 1u, 3u, 0u}, {2u, 1u, 3u, 0u}, {0u, 3u, 3u, 0u}, {0u, 1u, 3u, 0u},
        {0u, 1u, 3u, 1u}, {0u, 1u, 3u, 0u}, {0u, 1u, 3u, 0u}, {0u, 1u, 3u, 0u},
        {0u, 1u, 3u, 1u}
    };
    static const float tabs[17] = {4.0f, 4.0f, 4.0f, 4.0f, 4.0f, 4.0f, 4.0f, 8.0f,
        4.0f, 4.0f, 4.0f, 4.0f, 20.0f, 0.0f, 4.0f, 4.0f, 32.0f};
    static const float tab_positions[6] = {32.0f, 20.0f, 8.0f, 32.0f, 32.0f, 32.0f};
    athena_package_t package;
    athena_semantic_image_t semantic = {0};
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_render_config_t config;
    athena_render_context_t context;
    athena_render_target_t target;
    athena_render_stats_t stats;
    athena_test_render_buffer_t pixels = {0, 0};
    const athena_feature_set_t compiled = athena_get_compiled_feature_extensions();
    if (argc < 2 || argc > 3) return 1;
    TEXT_CHECK(athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_TEXT_3));
    TEXT_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    TEXT_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    TEXT_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    {
        athena_package_section_t records, breaks;
        TEXT_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_TEXT_3, &records));
        TEXT_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_TEXT_BREAKS_3, &breaks));
        TEXT_CHECK(records.count == 17u && records.stride == 16u && breaks.count == 9u && breaks.stride == 8u);
        for (uint16_t index = 0u; index < records.count; ++index)
        {
            athena_css3_text_t record;
            TEXT_CHECK(athena_css3_text_at(&semantic, index, 0, &record) == ATHENA_STATUS_SUCCESS);
            TEXT_CHECK(record.node_index == (index == 0u ? 8u : (uint16_t)(10u + (index - 1u) * 3u)));
            TEXT_CHECK(athena_css3_text(&semantic, record.node_index, 0, &record) == ATHENA_STATUS_SUCCESS);
            TEXT_CHECK(record.overflow_wrap == expected[index][0] && record.word_break == expected[index][1] &&
                record.line_break == expected[index][2] && record.tab_kind == expected[index][3] &&
                record.tab_value == tabs[index] && record.flags == 0u);
        }
        for (uint16_t index = 0u; index < breaks.count; ++index)
        {
            athena_css3_text_break_t record;
            athena_layout_glyph_t glyph;
            TEXT_CHECK(athena_css3_text_break_at(&semantic, index, 0, &record) == ATHENA_STATUS_SUCCESS);
            TEXT_CHECK(record.kind == 0u && record.reserved == 0u);
            text_glyph(&frame, record.glyph_index, &glyph);
            TEXT_CHECK((glyph.flags & ATHENA_LAYOUT_GLYPH_LINE_BREAK) != 0u);
            TEXT_CHECK(text_node_index(&semantic, &frame.layout, glyph.text_index) == record.node_index);
        }
    }
    {
        athena_layout_glyph_t first, second, last;
        text_glyph(&frame, 3u, &first);
        text_glyph(&frame, 14u, &last);
        TEXT_CHECK(first.x == 0.0f && first.y == 16.0f && last.x == 88.0f && last.y == 16.0f);
        text_glyph(&frame, 39u, &first);
        text_glyph(&frame, 40u, &second);
        TEXT_CHECK(first.x == 72.0f && first.y == 64.0f && second.x == 0.0f && second.y == 80.0f);
        text_glyph(&frame, 51u, &first);
        text_glyph(&frame, 52u, &second);
        TEXT_CHECK(first.x == 72.0f && first.y == 96.0f && second.x == 0.0f && second.y == 112.0f);
        for (uint16_t index = 0u; index < frame.layout.texts.count; ++index)
        {
            athena_layout_text_t text;
            TEXT_CHECK(athena_layout_text(&frame.layout, index, &text));
            if (text_node_index(&semantic, &frame.layout, index) == 25u && text.glyph_count == 12u)
                for (uint16_t offset = 0u; offset < text.glyph_count; ++offset)
                {
                    text_glyph(&frame, (uint16_t)(text.first_glyph + offset), &first);
                    TEXT_CHECK(first.x == 24.0f + (float)offset * 8.0f && first.y == 160.0f &&
                        (first.flags & ATHENA_LAYOUT_GLYPH_LINE_BREAK) == 0u);
                }
        }
    }
    {
        uint16_t next_tab = 0u;
        for (uint16_t index = 0u; index < frame.layout.glyphs.count; ++index)
        {
            athena_layout_glyph_t tab, following;
            text_glyph(&frame, index, &tab);
            if (tab.codepoint != 0x09u) continue;
            TEXT_CHECK(next_tab < 6u && index + 1u < frame.layout.glyphs.count);
            text_glyph(&frame, (uint16_t)(index + 1u), &following);
            TEXT_CHECK(following.codepoint == 0x42u && following.x == tab_positions[next_tab]);
            ++next_tab;
        }
        TEXT_CHECK(next_tab == 6u);
    }
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        athena_css3_text_t record;
        athena_css3_text_break_t wrap;
        TEXT_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_TEXT_3, 0u) ==
            ATHENA_STATUS_SUCCESS);
        TEXT_CHECK(athena_css3_text_at(&semantic, 0u, &extension, &record) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
        TEXT_CHECK(athena_css3_text(&semantic, 8u, &extension, &record) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
        TEXT_CHECK(athena_css3_text_break_at(&semantic, 0u, &extension, &wrap) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    {
        athena_package_section_t section;
        athena_css3_text_t original, malformed, query;
        uint8_t* records;
        TEXT_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_TEXT_3, &section));
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&original, records, sizeof(original));
        malformed = original;
        malformed.tab_value = -1.0f;
        memcpy(records, &malformed, sizeof(malformed));
        TEXT_CHECK(athena_css3_text_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        TEXT_CHECK(athena_css3_text_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_SUCCESS);
    }
    {
        athena_package_section_t section;
        athena_css3_text_break_t original, malformed, query;
        uint8_t* records;
        TEXT_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_TEXT_BREAKS_3, &section));
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&original, records, sizeof(original));
        malformed = original;
        malformed.kind = 1u;
        memcpy(records, &malformed, sizeof(malformed));
        TEXT_CHECK(athena_css3_text_break_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        TEXT_CHECK(athena_css3_text_break_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_SUCCESS);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    TEXT_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) == ATHENA_STATUS_SUCCESS);
    TEXT_CHECK(athena_test_render_allocate(&pixels, TEXT_PIXEL_BYTES, 64u));
    TEXT_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        TEXT_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    TEXT_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    TEXT_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    TEXT_CHECK(stats.command_count == 46u && stats.batch_count == 1u && stats.draw_call_count == 1u);
    TEXT_CHECK(pixels.data[0] == 255u && pixels.data[1] == 255u &&
        pixels.data[2] == 255u && pixels.data[3] == 255u);
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        TEXT_CHECK(output != 0);
        TEXT_CHECK(fwrite(pixels.data, 1u, TEXT_PIXEL_BYTES, output) == TEXT_PIXEL_BYTES);
        TEXT_CHECK(fclose(output) == 0);
    }
    TEXT_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    TEXT_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS3 text: wrapping, tab stops and packed soft breaks: success\n");
    return 0;
}
