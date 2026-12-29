#include "../../support/render_test.h"

#define DISPLAY_CHECK(expression) \
    if (!(expression)) { printf("CSS1 display check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define DISPLAY_PACKAGE_CAPACITY 16384u
#define DISPLAY_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 900u)

typedef struct display_case_t { const char* id; uint8_t display; } display_case_t;
static const display_case_t cases[] = {
    {"root", ATHENA_CSS1_DISPLAY_BLOCK}, {"case-block", ATHENA_CSS1_DISPLAY_BLOCK},
    {"display-block", ATHENA_CSS1_DISPLAY_BLOCK}, {"case-inline", ATHENA_CSS1_DISPLAY_BLOCK},
    {"display-inline", ATHENA_CSS1_DISPLAY_INLINE}, {"case-list-item", ATHENA_CSS1_DISPLAY_BLOCK},
    {"display-list-item", ATHENA_CSS1_DISPLAY_LIST_ITEM}, {"case-none", ATHENA_CSS1_DISPLAY_BLOCK},
    {"display-none", ATHENA_CSS1_DISPLAY_NONE}, {"display-none-child", ATHENA_CSS1_DISPLAY_INLINE},
    {"case-family", ATHENA_CSS1_DISPLAY_BLOCK}, {"display-parent", ATHENA_CSS1_DISPLAY_LIST_ITEM},
    {"display-inherit", ATHENA_CSS1_DISPLAY_LIST_ITEM}, {"display-default", ATHENA_CSS1_DISPLAY_BLOCK},
    {"case-invalid", ATHENA_CSS1_DISPLAY_BLOCK}, {"display-invalid", ATHENA_CSS1_DISPLAY_BLOCK},
    {"list-ul", ATHENA_CSS1_DISPLAY_BLOCK}, {"ul-first", ATHENA_CSS1_DISPLAY_LIST_ITEM},
    {"ul-second", ATHENA_CSS1_DISPLAY_LIST_ITEM}, {"list-ol", ATHENA_CSS1_DISPLAY_BLOCK},
    {"ol-first", ATHENA_CSS1_DISPLAY_LIST_ITEM}, {"ol-second", ATHENA_CSS1_DISPLAY_LIST_ITEM},
    {"ol-third", ATHENA_CSS1_DISPLAY_LIST_ITEM}, {"list-suppressed", ATHENA_CSS1_DISPLAY_BLOCK},
    {"suppressed-item", ATHENA_CSS1_DISPLAY_NONE}
};

typedef struct marker_case_t
{
    const char* owner;
    uint16_t count;
    uint32_t codepoints[2];
} marker_case_t;
static const marker_case_t markers[] = {
    {"display-list-item", 1u, {0x2022u, 0u}}, {"display-parent", 1u, {0x2022u, 0u}},
    {"display-inherit", 1u, {0x2022u, 0u}}, {"ul-first", 1u, {0x2022u, 0u}},
    {"ul-second", 1u, {0x2022u, 0u}}, {"ol-first", 2u, {49u, 46u}},
    {"ol-second", 2u, {50u, 46u}}, {"ol-third", 2u, {51u, 46u}}
};

static uint16_t display_node(const athena_semantic_image_t* image, const char* id)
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

static uint16_t display_box(const athena_layout_image_t* layout, uint16_t node,
    athena_layout_box_t* output)
{
    uint16_t index;
    for (index = 0u; index < layout->boxes.count; ++index)
        if (athena_layout_box(layout, index, output) && output->node_index == node) return 1u;
    return 0u;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[DISPLAY_PACKAGE_CAPACITY];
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
    DISPLAY_CHECK(athena_feature_set_contains_extension(&extensions, ATHENA_FEATURE_CSS_1_DISPLAY) != 0u);
    DISPLAY_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    DISPLAY_CHECK(package.read_calls == 2u);
    DISPLAY_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    DISPLAY_CHECK(frame.layout.texts.count == 19u && frame.layout.glyphs.count == 54u &&
        frame.layout.boxes.count == 23u && frame.commands.count == 19u && frame.batches.count == 1u);
    {
        athena_package_feature_extensions_t requirements;
        DISPLAY_CHECK(athena_package_feature_extensions(&package, &requirements) == ATHENA_STATUS_SUCCESS);
        for (index = 0u; index < ATHENA_FEATURE_EXTENSION_WORD_COUNT; ++index)
        {
            DISPLAY_CHECK(requirements.required_features[index] == 0u);
            DISPLAY_CHECK(requirements.optional_features[index] == (index == 0u ? 4u : 0u));
        }
    }
    for (index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index)
    {
        athena_css1_display_t display;
        const uint16_t node = display_node(&semantic, cases[index].id);
        DISPLAY_CHECK(node != ATHENA_INVALID_ID16);
        DISPLAY_CHECK(athena_css1_display(&semantic, node, &display) == ATHENA_STATUS_SUCCESS);
        DISPLAY_CHECK(display.node_index == node && display.display == cases[index].display && display.reserved == 0u);
    }
    athena_layout_box_t ignored;
    DISPLAY_CHECK(!display_box(&frame.layout, display_node(&semantic, "display-none"), &ignored));
    DISPLAY_CHECK(!display_box(&frame.layout, display_node(&semantic, "display-none-child"), &ignored));
    DISPLAY_CHECK(!display_box(&frame.layout, display_node(&semantic, "suppressed-item"), &ignored));
    for (index = 0u; index < sizeof(markers) / sizeof(markers[0]); ++index)
    {
        const uint16_t owner = display_node(&semantic, markers[index].owner);
        athena_layout_box_t box;
        athena_layout_text_t text;
        athena_layout_glyph_t glyph;
        uint16_t text_index;
        uint16_t found = 0u;
        DISPLAY_CHECK(owner != ATHENA_INVALID_ID16 && display_box(&frame.layout, owner, &box) != 0u);
        DISPLAY_CHECK((box.flags & ATHENA_LAYOUT_DISPLAY_LIST_ITEM) != 0u);
        for (text_index = 0u; text_index < frame.layout.texts.count; ++text_index)
        {
            DISPLAY_CHECK(athena_layout_text(&frame.layout, text_index, &text) != 0u);
            if (text.node_index != owner || (text.flags & ATHENA_LAYOUT_TEXT_LIST_MARKER) == 0u) continue;
            ++found;
            DISPLAY_CHECK(text.text_id == ATHENA_INVALID_ID16 && text.glyph_count == markers[index].count);
            DISPLAY_CHECK(text.first_glyph + text.glyph_count <= frame.layout.glyphs.count);
            DISPLAY_CHECK(text.x < box.x);
            memcpy(&glyph, frame.layout.glyphs.data + (size_t)text.first_glyph * sizeof(glyph), sizeof(glyph));
            DISPLAY_CHECK(glyph.codepoint == markers[index].codepoints[0] && glyph.text_index == text_index);
            if (markers[index].count == 2u)
            {
                memcpy(&glyph, frame.layout.glyphs.data + (size_t)(text.first_glyph + 1u) * sizeof(glyph), sizeof(glyph));
                DISPLAY_CHECK(glyph.codepoint == markers[index].codepoints[1]);
            }
        }
        DISPLAY_CHECK(found == 1u);
    }
    for (index = 0u; index < frame.layout.texts.count; ++index)
    {
        athena_layout_text_t text;
        DISPLAY_CHECK(athena_layout_text(&frame.layout, index, &text) != 0u);
        if ((text.flags & ATHENA_LAYOUT_TEXT_LIST_MARKER) == 0u)
        {
            DISPLAY_CHECK(text.node_index != display_node(&semantic, "display-default"));
        }
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    DISPLAY_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) == ATHENA_STATUS_SUCCESS);
    DISPLAY_CHECK(athena_test_render_allocate(&pixels, DISPLAY_PIXEL_BYTES, 64u));
    DISPLAY_CHECK(athena_render_target_init(&target, 640u, 900u, pixels.data,
        DISPLAY_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    DISPLAY_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    DISPLAY_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    DISPLAY_CHECK(stats.command_count == 19u && stats.batch_count == 1u && stats.draw_call_count == 1u);
    DISPLAY_CHECK(athena_test_render_pixel(&target, 639u, 899u, 0xFFFFFFFFu));
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        DISPLAY_CHECK(output != 0);
        DISPLAY_CHECK(fwrite(pixels.data, 1u, DISPLAY_PIXEL_BYTES, output) == DISPLAY_PIXEL_BYTES);
        DISPLAY_CHECK(fclose(output) == 0);
    }
    {
        athena_package_section_t section;
        athena_css1_display_t first;
        athena_css1_display_t original;
        athena_css1_display_t second;
        athena_css1_display_t query;
        uint8_t* records;
        DISPLAY_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_1_DISPLAY, &section) != 0u && section.count == 28u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&first, records, sizeof(first));
        memcpy(&original, &first, sizeof(original));
        memcpy(&second, records + sizeof(first), sizeof(second));
        first.reserved = 1u;
        memcpy(records, &first, sizeof(first));
        DISPLAY_CHECK(athena_css1_display(&semantic, 4u, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.display = (uint8_t)(ATHENA_CSS1_DISPLAY_MAX + 1u);
        memcpy(records, &first, sizeof(first));
        DISPLAY_CHECK(athena_css1_display(&semantic, 4u, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.node_index = second.node_index;
        memcpy(records, &first, sizeof(first));
        DISPLAY_CHECK(athena_css1_display(&semantic, second.node_index, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        DISPLAY_CHECK(athena_css1_display(&semantic, original.node_index, &first) == ATHENA_STATUS_SUCCESS);
    }
    session = athena_config_create();
    extension = athena_feature_extension_create();
    DISPLAY_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_1_DISPLAY, 0u) == ATHENA_STATUS_SUCCESS);
    DISPLAY_CHECK(athena_semantic_open_config_ex(&package, &session, &extension, &semantic) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE && semantic.struct_size == 0u);
    DISPLAY_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_1_DISPLAY, 1u) == ATHENA_STATUS_SUCCESS);
    DISPLAY_CHECK(athena_semantic_open_config_ex(&package, &session, &extension, &semantic) == ATHENA_STATUS_SUCCESS);
    DISPLAY_CHECK(athena_semantic_open_config(&package, &session, &semantic) == ATHENA_STATUS_SUCCESS);
    DISPLAY_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    DISPLAY_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS1 display: 25 IDs, 28 records, 8 markers, 19 commands, 54 glyphs, one draw call: success\n");
    return 0;
}
