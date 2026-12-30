#include "../../support/render_test.h"

#define CONTENT_CHECK(expression) \
    if (!(expression)) { printf("CSS2 content check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define CONTENT_PACKAGE_CAPACITY 32768u
#define CONTENT_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

ATHENA_STATIC_ASSERT(ATHENA_FEATURE_WORD_COUNT == 4u, "legacy feature ABI changed");
ATHENA_STATIC_ASSERT(ATHENA_FEATURE_EXTENSION_WORD_COUNT == 4u, "extended feature ABI changed");
ATHENA_STATIC_ASSERT(sizeof(athena_css2_content_t) == 20u, "CSS2 content stride changed");
ATHENA_STATIC_ASSERT(sizeof(athena_css2_counter_t) == 16u, "CSS2 counter stride changed");

static uint16_t content_node(const athena_semantic_image_t* image, const char* id)
{
    const size_t size = strlen(id);
    uint16_t index;
    for (index = 0u; index < image->nodes.count; ++index)
    {
        athena_dom_attribute_t attribute;
        athena_text_view_t text;
        if (!athena_dom_attribute_find(image, index, athena_text_view_make("id", 2u), &attribute))
            continue;
        if (athena_semantic_string(image, attribute.value_id, &text) && text.size == size &&
            memcmp(text.data, id, size) == 0) return index;
    }
    return ATHENA_INVALID_ID16;
}

static int content_expect(const athena_semantic_image_t* semantic, const char* id,
    uint8_t placement, uint16_t flags, uint16_t first_text, uint16_t text_count,
    uint16_t first_glyph, uint16_t glyph_count, int16_t marker_offset)
{
    const uint16_t node = content_node(semantic, id);
    athena_css2_content_t value;
    CONTENT_CHECK(node != ATHENA_INVALID_ID16);
    CONTENT_CHECK(athena_css2_content(semantic, node, placement, &value) == ATHENA_STATUS_SUCCESS);
    CONTENT_CHECK(value.node_index == node && value.flags == flags &&
        value.first_text == first_text && value.text_count == text_count &&
        value.first_glyph == first_glyph && value.glyph_count == glyph_count &&
        value.marker_offset_q4 == marker_offset && value.reserved == 0u);
    return 0;
}

static int content_counter(const athena_semantic_image_t* semantic, const char* id,
    const char* name, int16_t expected, uint16_t scope)
{
    athena_css2_counter_t value;
    const athena_status_t status = athena_css2_counter(semantic, content_node(semantic, id),
        athena_text_view_from_z(name), &value);
    CONTENT_CHECK(status == ATHENA_STATUS_SUCCESS);
    if (value.value != expected || value.scope_node != scope ||
        value.name_size != strlen(name) || value.flags != 0u || value.reserved != 0u)
        printf("counter mismatch %s/%s value=%d/%d scope=%u/%u name=%u flags=%u reserved=%u\n",
            id, name, (int)value.value, (int)expected, (unsigned)value.scope_node,
            (unsigned)scope, (unsigned)value.name_size, (unsigned)value.flags,
            (unsigned)value.reserved);
    CONTENT_CHECK(value.value == expected && value.scope_node == scope &&
        value.name_size == strlen(name) && value.flags == 0u && value.reserved == 0u);
    return 0;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[CONTENT_PACKAGE_CAPACITY];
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
    athena_config_t session;
    athena_feature_extension_t extension;
    const athena_feature_set_t extensions = athena_get_compiled_feature_extensions();
    uint16_t index;
    if (argc < 2 || argc > 3) return 1;
    CONTENT_CHECK(athena_feature_set_contains_extension(&extensions, ATHENA_FEATURE_CSS_2_CONTENT) != 0u);
    CONTENT_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    CONTENT_CHECK(package.read_calls == 2u);
    CONTENT_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    CONTENT_CHECK(semantic.nodes.count == 33u && semantic.rules.count == 17u &&
        frame.layout.boxes.count == 13u && frame.layout.texts.count == 43u &&
        frame.layout.glyphs.count == 63u && frame.commands.count == 43u &&
        frame.batches.count == 1u && frame.clips.count == 0u);
    {
        athena_package_feature_extensions_t requirements;
        CONTENT_CHECK(athena_package_feature_extensions(&package, &requirements) == ATHENA_STATUS_SUCCESS);
        for (index = 0u; index < ATHENA_FEATURE_EXTENSION_WORD_COUNT; ++index)
        {
            CONTENT_CHECK(requirements.required_features[index] == 0u);
            CONTENT_CHECK(requirements.optional_features[index] == (index == 0u ? 32768u : 0u));
        }
    }
    {
        athena_package_section_t content_section;
        athena_package_section_t counter_section;
        CONTENT_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_2_CONTENT, &content_section) != 0u);
        CONTENT_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_2_COUNTERS, &counter_section) != 0u);
        CONTENT_CHECK(content_section.count == 13u && content_section.stride == 20u &&
            content_section.version == 1u && counter_section.count == 9u &&
            counter_section.stride == 16u && counter_section.version == 1u);
    }
    content_expect(&semantic, "first", ATHENA_CSS2_CONTENT_BEFORE, 1u, 0u, 8u, 0u, 15u, 0);
    content_expect(&semantic, "second", ATHENA_CSS2_CONTENT_BEFORE, 1u, 10u, 8u, 17u, 14u, 0);
    content_expect(&semantic, "third", ATHENA_CSS2_CONTENT_BEFORE, 1u, 20u, 8u, 33u, 13u, 0);
    content_expect(&semantic, "quotes", ATHENA_CSS2_CONTENT_BEFORE, 1u, 30u, 6u, 48u, 8u, 0);
    content_expect(&semantic, "suppressed", ATHENA_CSS2_CONTENT_BEFORE, 9u,
        ATHENA_INVALID_ID16, 0u, ATHENA_INVALID_ID16, 0u, 0);
    content_expect(&semantic, "inherit-parent", ATHENA_CSS2_CONTENT_BEFORE, 1u, 38u, 1u, 58u, 1u, 0);
    content_expect(&semantic, "inherit-child", ATHENA_CSS2_CONTENT_BEFORE, 9u,
        ATHENA_INVALID_ID16, 0u, ATHENA_INVALID_ID16, 0u, 0);
    content_expect(&semantic, "marker-one", ATHENA_CSS2_CONTENT_BEFORE, 5u, 40u, 1u, 60u, 1u, 128);
    content_expect(&semantic, "first", ATHENA_CSS2_CONTENT_AFTER, 2u, 9u, 1u, 16u, 1u, 0);
    content_expect(&semantic, "second", ATHENA_CSS2_CONTENT_AFTER, 2u, 19u, 1u, 32u, 1u, 0);
    content_expect(&semantic, "third", ATHENA_CSS2_CONTENT_AFTER, 2u, 29u, 1u, 47u, 1u, 0);
    content_expect(&semantic, "suppressed", ATHENA_CSS2_CONTENT_AFTER, 10u,
        ATHENA_INVALID_ID16, 0u, ATHENA_INVALID_ID16, 0u, 0);
    content_expect(&semantic, "marker-one", ATHENA_CSS2_CONTENT_AFTER, 2u, 42u, 1u, 62u, 1u, 0);
    {
        athena_css2_content_t value;
        CONTENT_CHECK(athena_css2_content(&semantic, content_node(&semantic, "quotes"),
            ATHENA_CSS2_CONTENT_AFTER, &value) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        CONTENT_CHECK(athena_css2_content(&semantic, content_node(&semantic, "inherit-parent"),
            ATHENA_CSS2_CONTENT_AFTER, &value) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        CONTENT_CHECK(athena_css2_content(&semantic, content_node(&semantic, "inherit-child"),
            ATHENA_CSS2_CONTENT_AFTER, &value) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
    }
    content_counter(&semantic, "first", "item", 2, content_node(&semantic, "list"));
    content_counter(&semantic, "second", "item", 3, content_node(&semantic, "list"));
    content_counter(&semantic, "third", "item", 4, content_node(&semantic, "list"));
    content_counter(&semantic, "marker-one", "item", 1, content_node(&semantic, "marker-one"));
    content_counter(&semantic, "first", "nested", 2, content_node(&semantic, "first"));
    content_counter(&semantic, "second", "nested", 4, content_node(&semantic, "list"));
    content_counter(&semantic, "third", "nested", 4, content_node(&semantic, "list"));
    content_counter(&semantic, "first", "negative", -2, content_node(&semantic, "list"));
    {
        athena_css2_counter_t value;
        CONTENT_CHECK(athena_css2_counter(&semantic, content_node(&semantic, "quotes"),
            athena_text_view_make("nested", 6u), &value) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        CONTENT_CHECK(athena_css2_counter(&semantic, content_node(&semantic, "first"),
            athena_text_view_make("missing", 7u), &value) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
    }
    {
        static const char expected[] =
            "1:-2:First[4.2]A!3:-2:Second[4]B!4:-2:Third[4]C!<Q<<N>>>QSPI*M!";
        CONTENT_CHECK(sizeof(expected) - 1u == frame.layout.glyphs.count);
        for (index = 0u; index < frame.layout.glyphs.count; ++index)
        {
            athena_layout_glyph_t glyph;
            memcpy(&glyph, frame.layout.glyphs.data + (size_t)index * sizeof(glyph), sizeof(glyph));
            if (glyph.codepoint != (uint8_t)expected[index])
                printf("glyph mismatch index=%u actual=%08X expected=%02X\n", (unsigned)index,
                    (unsigned)glyph.codepoint, (unsigned)(uint8_t)expected[index]);
            CONTENT_CHECK(glyph.codepoint == (uint8_t)expected[index]);
        }
        {
            athena_layout_glyph_t marker;
            athena_layout_glyph_t text;
            athena_layout_glyph_t after;
            memcpy(&marker, frame.layout.glyphs.data + 60u * sizeof(marker), sizeof(marker));
            memcpy(&text, frame.layout.glyphs.data + 61u * sizeof(text), sizeof(text));
            memcpy(&after, frame.layout.glyphs.data + 62u * sizeof(after), sizeof(after));
            CONTENT_CHECK(marker.x == -16.0f && text.x == 0.0f && after.x == 8.0f);
        }
    }
    {
        athena_package_section_t section;
        athena_css2_content_t first;
        athena_css2_content_t original;
        athena_css2_content_t query;
        uint8_t* records;
        CONTENT_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_2_CONTENT, &section) != 0u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&first, records, sizeof(first));
        memcpy(&original, &first, sizeof(original));
        first.flags = 0u;
        memcpy(records, &first, sizeof(first));
        CONTENT_CHECK(athena_css2_content(&semantic, original.node_index,
            ATHENA_CSS2_CONTENT_BEFORE, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        CONTENT_CHECK(athena_css2_content(&semantic, original.node_index,
            ATHENA_CSS2_CONTENT_BEFORE, &query) == ATHENA_STATUS_SUCCESS);
    }
    {
        athena_package_section_t section;
        athena_css2_counter_t first;
        athena_css2_counter_t original;
        athena_css2_counter_t query;
        uint8_t* records;
        CONTENT_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_2_COUNTERS, &section) != 0u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&first, records, sizeof(first));
        memcpy(&original, &first, sizeof(original));
        first.name_size = 0u;
        memcpy(records, &first, sizeof(first));
        CONTENT_CHECK(athena_css2_counter(&semantic, original.node_index,
            athena_text_view_make("item", 4u), &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        CONTENT_CHECK(athena_css2_counter(&semantic, original.node_index,
            athena_text_view_make("item", 4u), &query) == ATHENA_STATUS_SUCCESS);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    CONTENT_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    CONTENT_CHECK(athena_test_render_allocate(&pixels, CONTENT_PIXEL_BYTES, 64u));
    CONTENT_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        CONTENT_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    CONTENT_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    CONTENT_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    CONTENT_CHECK(stats.command_count == 43u && stats.batch_count == 1u && stats.draw_call_count == 1u);
    CONTENT_CHECK(athena_test_render_pixel(&target, 639u, 479u, 0xFFFFFFFFu));
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        CONTENT_CHECK(output != 0);
        CONTENT_CHECK(fwrite(pixels.data, 1u, CONTENT_PIXEL_BYTES, output) == CONTENT_PIXEL_BYTES);
        CONTENT_CHECK(fclose(output) == 0);
    }
    session = athena_config_create();
    extension = athena_feature_extension_create();
    CONTENT_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_2_CONTENT, 0u) ==
        ATHENA_STATUS_SUCCESS);
    CONTENT_CHECK(athena_semantic_open_config_ex(&package, &session, &extension, &semantic) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE && semantic.struct_size == 0u);
    CONTENT_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_2_CONTENT, 1u) ==
        ATHENA_STATUS_SUCCESS);
    CONTENT_CHECK(athena_semantic_open_config_ex(&package, &session, &extension, &semantic) ==
        ATHENA_STATUS_SUCCESS);
    CONTENT_CHECK(athena_semantic_open_config(&package, &session, &semantic) == ATHENA_STATUS_SUCCESS);
    CONTENT_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    CONTENT_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS2 content: before/after, attr/counter/counters, scopes, quotes, inherit and marker: success\n");
    return 0;
}
