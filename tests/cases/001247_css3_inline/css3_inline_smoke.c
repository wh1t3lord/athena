#include "../../support/render_test.h"

#define INLINE_CHECK(expression) \
    if (!(expression)) { printf("CSS3 inline check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define INLINE_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 1000u)

ATHENA_STATIC_ASSERT(sizeof(athena_css3_inline_t) == 16u, "Inline3 record stride changed");

typedef struct inline_expectation_t
{
    const char* id;
    uint16_t line_height_q4;
    uint16_t number_q8;
    uint8_t fit;
    uint8_t box;
    uint8_t flags;
    uint8_t size;
    uint8_t sink;
    uint8_t alignment;
} inline_expectation_t;

static const inline_expectation_t expectations[] = {
    {"parent", 384u, 384u, 100u, 101u, 86u, 32u, 2u, 6u},
    {"inherited", 384u, 384u, 100u, 101u, 18u, 0u, 0u, 6u},
    {"unset", 384u, 384u, 100u, 101u, 18u, 0u, 0u, 6u},
    {"trim-inherit", 384u, 384u, 100u, 101u, 22u, 0u, 0u, 6u},
    {"trim-unset", 384u, 384u, 100u, 101u, 18u, 0u, 0u, 6u},
    {"letter-inherit", 384u, 384u, 100u, 101u, 18u, 32u, 2u, 6u},
    {"baseline-inherit", 384u, 384u, 100u, 101u, 82u, 0u, 0u, 6u},
    {"line-length", 384u, 0u, 0u, 119u, 1u, 0u, 0u, 0u},
    {"line-number", 320u, 320u, 0u, 119u, 2u, 0u, 0u, 0u},
    {"line-percent", 384u, 0u, 0u, 119u, 1u, 0u, 0u, 0u},
    {"line-normal", 256u, 0u, 0u, 119u, 0u, 0u, 0u, 0u},
    {"line-zero", 0u, 0u, 0u, 119u, 2u, 0u, 0u, 0u},
    {"fit-text", 320u, 0u, 17u, 119u, 1u, 0u, 0u, 0u},
    {"fit-cap", 320u, 0u, 100u, 119u, 1u, 0u, 0u, 0u},
    {"fit-ideo", 320u, 0u, 50u, 119u, 1u, 0u, 0u, 0u},
    {"box-trim", 320u, 0u, 0u, 100u, 13u, 0u, 0u, 0u},
    {"box-normal", 320u, 0u, 0u, 119u, 1u, 0u, 0u, 0u},
    {"box-short", 320u, 0u, 0u, 119u, 5u, 0u, 0u, 0u},
    {"box-ex", 320u, 0u, 0u, 101u, 13u, 0u, 0u, 0u},
    {"inline-stretch", 320u, 0u, 0u, 119u, 17u, 0u, 0u, 0u},
    {"vertical-first", 320u, 0u, 0u, 119u, 33u, 0u, 0u, 0u},
    {"vertical-last", 320u, 0u, 0u, 119u, 65u, 0u, 0u, 0u},
    {"vertical-suffix", 320u, 0u, 0u, 119u, 33u, 0u, 0u, 0u},
    {"vertical-percent", 320u, 0u, 0u, 119u, 65u, 0u, 0u, 0u},
    {"baseline-first", 320u, 0u, 0u, 119u, 33u, 0u, 0u, 0u},
    {"baseline-last", 320u, 0u, 0u, 119u, 65u, 0u, 0u, 0u},
    {"initial-drop", 320u, 0u, 0u, 119u, 1u, 48u, 3u, 0u},
    {"initial-raise", 320u, 0u, 0u, 119u, 1u, 40u, 1u, 0u},
    {"initial-sink", 320u, 0u, 0u, 119u, 1u, 64u, 2u, 0u},
    {"initial-fraction", 320u, 0u, 0u, 119u, 1u, 36u, 2u, 0u},
    {"initial-align", 320u, 0u, 0u, 119u, 1u, 32u, 2u, 6u},
    {"initial-normal", 320u, 0u, 0u, 119u, 1u, 0u, 0u, 0u},
    {"invalid-values", 320u, 0u, 0u, 119u, 65u, 32u, 2u, 0u}
};

static uint16_t inline_id(const athena_semantic_image_t* semantic, const char* id)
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

static int inline_close(float left, float right)
{
    const float delta = left - right;
    return (delta < 0.0f ? -delta : delta) <= 0.001f;
}

static uint16_t inline_box(const athena_layout_image_t* layout, uint16_t node,
    athena_layout_box_t* output)
{
    for (uint16_t index = 0u; index < layout->boxes.count; ++index)
    {
        athena_layout_box_t box;
        if (athena_layout_box(layout, index, &box) && box.node_index == node)
        {
            *output = box;
            return index;
        }
    }
    return ATHENA_INVALID_ID16;
}

static uint16_t inline_text(const athena_layout_image_t* layout,
    const athena_semantic_image_t* semantic, uint16_t owner, uint16_t ordinal,
    athena_layout_text_t* output)
{
    uint16_t seen = 0u;
    for (uint16_t index = 0u; index < layout->texts.count; ++index)
    {
        athena_layout_text_t text;
        athena_dom_node_t node;
        if (!athena_layout_text(layout, index, &text) || !athena_dom_node(semantic, text.node_index, &node) ||
            node.parent != owner) continue;
        if (seen++ == ordinal)
        {
            *output = text;
            return index;
        }
    }
    return ATHENA_INVALID_ID16;
}

static int inline_initial(const athena_layout_image_t* layout,
    const athena_semantic_image_t* semantic, const char* id, uint16_t font_size,
    float y_delta, float next_x)
{
    athena_layout_text_t first, rest;
    const uint16_t owner = inline_id(semantic, id);
    if (inline_text(layout, semantic, owner, 0u, &first) == ATHENA_INVALID_ID16 ||
        inline_text(layout, semantic, owner, 1u, &rest) == ATHENA_INVALID_ID16) return 0;
    return first.font_size == font_size && rest.font_size == 16u && first.glyph_count == 1u &&
        rest.glyph_count == 2u && inline_close(first.y - rest.y, y_delta) && inline_close(rest.x, next_x);
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[32768];
    ATHENA_ALIGNAS(64) uint8_t storage[64];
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
    INLINE_CHECK(athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_INLINE_3));
    INLINE_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    INLINE_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    INLINE_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    {
        athena_package_section_t section;
        INLINE_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_INLINE_3, &section));
        INLINE_CHECK(section.count == 36u && section.stride == 16u &&
            section.version == ATHENA_PACKAGE_SECTION_VERSION && section.flags == 0u);
        for (uint16_t index = 0u; index < section.count; ++index)
        {
            athena_css3_inline_t record, lookup;
            INLINE_CHECK(athena_css3_inline_at(&semantic, index, 0, &record) == ATHENA_STATUS_SUCCESS);
            INLINE_CHECK(athena_css3_inline(&semantic, record.node_index, 0, &lookup) ==
                ATHENA_STATUS_SUCCESS);
            INLINE_CHECK(memcmp(&record, &lookup, sizeof(record)) == 0);
            if (index != 0u)
            {
                athena_css3_inline_t previous;
                INLINE_CHECK(athena_css3_inline_at(&semantic, (uint16_t)(index - 1u), 0, &previous) ==
                    ATHENA_STATUS_SUCCESS);
                INLINE_CHECK(previous.node_index < record.node_index);
            }
        }
        {
            athena_css3_inline_t record;
            INLINE_CHECK(athena_css3_inline_at(&semantic, section.count, 0, &record) ==
                ATHENA_STATUS_INVALID_ARGUMENT);
        }
    }
    for (uint16_t index = 0u; index < sizeof(expectations) / sizeof(expectations[0]); ++index)
    {
        const inline_expectation_t expected = expectations[index];
        const uint16_t node = inline_id(&semantic, expected.id);
        athena_css3_inline_t record;
        INLINE_CHECK(node != ATHENA_INVALID_ID16);
        INLINE_CHECK(athena_css3_inline(&semantic, node, 0, &record) == ATHENA_STATUS_SUCCESS);
        INLINE_CHECK(record.line_height_q4 == expected.line_height_q4 &&
            record.line_height_number_q8 == expected.number_q8 && record.line_fit_edges == expected.fit &&
            record.text_box_edges == expected.box && record.flags == expected.flags &&
            record.initial_letter_size_q4 == expected.size && record.initial_letter_sink == expected.sink &&
            record.initial_letter_alignment == expected.alignment && record.reserved == 0u);
    }
    {
        athena_css3_inline_t record;
        float height = 0.0f, over = 0.0f, under = 0.0f;
        INLINE_CHECK(athena_css3_inline(&semantic, inline_id(&semantic, "line-number"), 0, &record) ==
            ATHENA_STATUS_SUCCESS);
        INLINE_CHECK(athena_css3_inline_metrics(&record, 20.0f, 16.0f, 4.0f, 14.0f, 10.0f,
            &height, &over, &under) == ATHENA_STATUS_SUCCESS);
        INLINE_CHECK(inline_close(height, 25.0f) && inline_close(over, 18.5f) && inline_close(under, 6.5f));
        INLINE_CHECK(athena_css3_inline(&semantic, inline_id(&semantic, "fit-cap"), 0, &record) ==
            ATHENA_STATUS_SUCCESS);
        INLINE_CHECK(athena_css3_inline_metrics(&record, 20.0f, 16.0f, 4.0f, 14.0f, 10.0f,
            &height, &over, &under) == ATHENA_STATUS_SUCCESS && inline_close(over, 14.0f) &&
            inline_close(under, 0.0f));
        INLINE_CHECK(athena_css3_inline(&semantic, inline_id(&semantic, "box-ex"), 0, &record) ==
            ATHENA_STATUS_SUCCESS);
        INLINE_CHECK(athena_css3_inline_metrics(&record, 20.0f, 16.0f, 4.0f, 14.0f, 10.0f,
            &height, &over, &under) == ATHENA_STATUS_SUCCESS && inline_close(over, 10.0f) &&
            inline_close(under, 0.0f));
        record.reserved = 1u;
        INLINE_CHECK(athena_css3_inline_metrics(&record, 20.0f, 16.0f, 4.0f, 14.0f, 10.0f,
            &height, &over, &under) == ATHENA_STATUS_INVALID_ARGUMENT);
    }
    {
        athena_css1_vertical_align_t vertical;
        INLINE_CHECK(athena_css1_vertical_align(&semantic, inline_id(&semantic, "vertical-last"), &vertical) ==
            ATHENA_STATUS_SUCCESS);
        INLINE_CHECK(vertical.offset_q4 == 32 &&
            (vertical.kind & ATHENA_CSS1_VERTICAL_ALIGN_KIND_MASK) == ATHENA_CSS1_VERTICAL_ALIGN_LENGTH);
        INLINE_CHECK(athena_css1_vertical_align(&semantic, inline_id(&semantic, "vertical-percent"), &vertical) ==
            ATHENA_STATUS_SUCCESS);
        INLINE_CHECK(vertical.offset_q4 == 320 &&
            (vertical.kind & ATHENA_CSS1_VERTICAL_ALIGN_PERCENT) != 0u);
    }
    INLINE_CHECK(inline_initial(&frame.layout, &semantic, "initial-drop", 48u, 40.0f, 24.0f));
    INLINE_CHECK(inline_initial(&frame.layout, &semantic, "initial-raise", 40u, 0.0f, 20.0f));
    INLINE_CHECK(inline_initial(&frame.layout, &semantic, "initial-sink", 64u, 20.0f, 32.0f));
    INLINE_CHECK(inline_initial(&frame.layout, &semantic, "initial-fraction", 36u, 20.0f, 18.0f));
    INLINE_CHECK(inline_initial(&frame.layout, &semantic, "initial-align", 32u, 20.0f, 16.0f));
    {
        athena_layout_box_t normal, trim, short_box, ex, stretch;
        INLINE_CHECK(inline_box(&frame.layout, inline_id(&semantic, "box-normal"), &normal) != ATHENA_INVALID_ID16);
        INLINE_CHECK(inline_box(&frame.layout, inline_id(&semantic, "box-trim"), &trim) != ATHENA_INVALID_ID16);
        INLINE_CHECK(inline_box(&frame.layout, inline_id(&semantic, "box-short"), &short_box) != ATHENA_INVALID_ID16);
        INLINE_CHECK(inline_box(&frame.layout, inline_id(&semantic, "box-ex"), &ex) != ATHENA_INVALID_ID16);
        INLINE_CHECK(inline_box(&frame.layout, inline_id(&semantic, "inline-stretch"), &stretch) != ATHENA_INVALID_ID16);
        INLINE_CHECK(inline_close(trim.y, normal.y + 3.6f) && inline_close(trim.height, normal.height - 8.8f));
        INLINE_CHECK(inline_close(short_box.y, normal.y + 2.0f) &&
            inline_close(short_box.height, normal.height - 2.0f));
        INLINE_CHECK(inline_close(ex.y, normal.y + 6.8f) && inline_close(ex.height, normal.height - 12.0f));
        INLINE_CHECK(stretch.height >= 20.0f);
    }
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        athena_css3_inline_t record;
        INLINE_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_INLINE_3, 0u) ==
            ATHENA_STATUS_SUCCESS);
        INLINE_CHECK(athena_css3_inline_at(&semantic, 0u, &extension, &record) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        INLINE_CHECK(athena_css3_inline(&semantic, 1u, &extension, &record) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    {
        athena_package_section_t section;
        athena_css3_inline_t original, malformed, query;
        uint8_t* records;
        INLINE_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_INLINE_3, &section));
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&original, records, sizeof(original));
        malformed = original;
        malformed.flags = 0x80u;
        memcpy(records, &malformed, sizeof(malformed));
        INLINE_CHECK(athena_css3_inline_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        malformed = original;
        malformed.line_fit_edges = ATHENA_CSS3_TEXT_EDGE_AUTO |
            (ATHENA_CSS3_TEXT_EDGE_AUTO << 4u);
        memcpy(records, &malformed, sizeof(malformed));
        INLINE_CHECK(athena_css3_inline_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        malformed = original;
        malformed.initial_letter_size_q4 = 16u;
        malformed.initial_letter_sink = 0u;
        memcpy(records, &malformed, sizeof(malformed));
        INLINE_CHECK(athena_css3_inline_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        malformed = original;
        malformed.reserved = 1u;
        memcpy(records, &malformed, sizeof(malformed));
        INLINE_CHECK(athena_css3_inline_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        INLINE_CHECK(athena_css3_inline_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_SUCCESS);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    INLINE_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    INLINE_CHECK(athena_test_render_allocate(&pixels, INLINE_PIXEL_BYTES, 64u));
    INLINE_CHECK(athena_render_target_init(&target, 640u, 1000u, pixels.data,
        INLINE_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    INLINE_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    INLINE_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    INLINE_CHECK(stats.command_count == 37u && stats.batch_count == 1u && stats.draw_call_count == 1u);
    INLINE_CHECK(athena_test_render_pixel(&target, 639u, 999u, 0xFFFFFFFFu));
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        INLINE_CHECK(output != 0);
        INLINE_CHECK(fwrite(pixels.data, 1u, INLINE_PIXEL_BYTES, output) == INLINE_PIXEL_BYTES);
        INLINE_CHECK(fclose(output) == 0);
    }
    INLINE_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    INLINE_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS3 inline: metrics, trim/stretch, vertical-align and initial-letter: success\n");
    return 0;
}
