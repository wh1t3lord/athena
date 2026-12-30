#include "../../support/render_test.h"

#define DELTA_CHECK(expression) \
    if (!(expression)) { printf("CSS2.1 delta check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

ATHENA_STATIC_ASSERT(sizeof(athena_css21_delta_t) == 12u, "CSS2.1 delta stride changed");
ATHENA_STATIC_ASSERT(ATHENA_LAYOUT_DISPLAY_INLINE_BLOCK == 0x0080, "inline-block flag changed");

static uint16_t delta_node(const athena_semantic_image_t* image, const char* id)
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

static uint16_t delta_string(const athena_semantic_image_t* image, const char* text)
{
    const size_t size = strlen(text);
    uint16_t index;
    for (index = 0u; index < image->string_table.count; ++index)
    {
        athena_text_view_t value;
        if (athena_semantic_string(image, index, &value) && value.size == size &&
            memcmp(value.data, text, size) == 0) return index;
    }
    return ATHENA_INVALID_ID16;
}

static int delta_record(const athena_semantic_image_t* image, const char* id,
    const char* font, uint8_t display, uint8_t white_space, uint8_t list_type,
    uint8_t volume, uint8_t azimuth, uint8_t flags)
{
    athena_css21_delta_t expected;
    athena_css21_delta_t actual;
    const uint16_t node = delta_node(image, id);
    memset(&expected, 0, sizeof(expected));
    expected.node_index = node;
    expected.font_family_id = font != 0 ? delta_string(image, font) : ATHENA_INVALID_ID16;
    expected.display = display;
    expected.white_space = white_space;
    expected.list_type = list_type;
    expected.volume_keyword = volume;
    expected.azimuth_keyword = azimuth;
    expected.flags = flags;
    if (node == ATHENA_INVALID_ID16 ||
        (font != 0 && expected.font_family_id == ATHENA_INVALID_ID16) ||
        athena_css21_delta(image, node, &actual) != ATHENA_STATUS_SUCCESS) return 0;
    if (memcmp(&actual, &expected, sizeof(actual)) != 0)
    {
        printf("CSS2.1 delta record mismatch: %s\n", id);
        return 0;
    }
    return 1;
}

static uint16_t delta_box(const athena_layout_image_t* image, uint16_t node)
{
    uint16_t index;
    for (index = 0u; index < image->boxes.count; ++index)
    {
        athena_layout_box_t box;
        if (athena_layout_box(image, index, &box) && box.node_index == node) return index;
    }
    return ATHENA_INVALID_ID16;
}

static int delta_rect(const athena_semantic_image_t* semantic,
    const athena_layout_image_t* image, const char* id,
    float x, float y, float width, float height, uint16_t display)
{
    const uint16_t node = delta_node(semantic, id);
    const uint16_t index = delta_box(image, node);
    athena_layout_box_t box;
    return index != ATHENA_INVALID_ID16 && athena_layout_box(image, index, &box) &&
        box.x == x && box.y == y && box.width == width && box.height == height &&
        (box.flags & ATHENA_LAYOUT_DISPLAY_MASK) == display;
}

static int delta_marker(const athena_semantic_image_t* semantic,
    const athena_layout_image_t* image, const char* id,
    const uint32_t* expected, uint16_t count)
{
    const uint16_t node = delta_node(semantic, id);
    uint16_t index;
    uint16_t found = 0u;
    for (index = 0u; index < image->texts.count; ++index)
    {
        athena_layout_text_t text;
        uint16_t glyph_index;
        if (!athena_layout_text(image, index, &text) || text.node_index != node ||
            (text.flags & ATHENA_LAYOUT_TEXT_LIST_MARKER) == 0u) continue;
        athena_package_section_view_t glyphs;
        ++found;
        if (text.glyph_count != count || athena_layout_glyphs(image, index, &glyphs) !=
            ATHENA_STATUS_SUCCESS) return 0;
        for (glyph_index = 0u; glyph_index < count; ++glyph_index)
        {
            athena_layout_glyph_t glyph;
            memcpy(&glyph, glyphs.data + (size_t)glyph_index * sizeof(glyph), sizeof(glyph));
            if (glyph.codepoint != expected[glyph_index]) return 0;
        }
    }
    return found == 1u;
}

static int delta_text(const athena_semantic_image_t* semantic,
    const athena_layout_image_t* layout, const char* id,
    const uint32_t* expected, const float* y, uint16_t count)
{
    const uint16_t parent = delta_node(semantic, id);
    uint16_t text_index;
    uint16_t found = 0u;
    for (text_index = 0u; text_index < layout->texts.count; ++text_index)
    {
        athena_layout_text_t text;
        athena_dom_node_t owner;
        uint16_t glyph_index;
        if (!athena_layout_text(layout, text_index, &text) ||
            !athena_dom_node(semantic, text.node_index, &owner) || owner.parent != parent ||
            (owner.flags & ATHENA_DOM_NODE_KIND_MASK) != ATHENA_DOM_NODE_TEXT) continue;
        {
            athena_package_section_view_t glyphs;
            if (athena_layout_glyphs(layout, text_index, &glyphs) != ATHENA_STATUS_SUCCESS) return 0;
            for (glyph_index = 0u; glyph_index < text.glyph_count; ++glyph_index)
            {
                athena_layout_glyph_t glyph;
                memcpy(&glyph, glyphs.data + (size_t)glyph_index * sizeof(glyph), sizeof(glyph));
                if (found >= count || glyph.codepoint != expected[found] || glyph.y != y[found]) return 0;
                ++found;
            }
        }
    }
    return found == count;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[32768];
    ATHENA_ALIGNAS(64) uint8_t storage[64];
    athena_package_t package;
    athena_semantic_image_t semantic = {0};
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_render_config_t render_config;
    athena_render_context_t render;
    athena_render_target_t target;
    athena_render_stats_t stats;
    athena_test_render_buffer_t pixels = {0, 0};
    athena_config_t session;
    athena_feature_extension_t extension;
    const athena_feature_set_t extensions = athena_get_compiled_feature_extensions();
    uint16_t index;
    static const char* const font_ids[6] = {
        "font-caption", "font-icon", "font-menu", "font-message", "font-small-caption", "font-status-bar"
    };
    static const char* const font_names[6] = {
        "caption", "icon", "menu", "message-box", "small-caption", "status-bar"
    };
    static const char* const list_ids[6] = {
        "decimal-second", "greek-second", "armenian-second", "georgian-second",
        "lower-latin-second", "upper-latin-second"
    };
    static const uint32_t marker_glyphs[6][3] = {
        {'0', '2', '.'}, {0x03B2u, '.', 0u}, {0x0532u, '.', 0u},
        {0x10D1u, '.', 0u}, {'b', '.', 0u}, {'B', '.', 0u}
    };
    static const uint16_t marker_counts[6] = {3u, 2u, 2u, 2u, 2u, 2u};
    static const uint32_t pre_wrap_glyphs[5] = {'A', ' ', ' ', 'B', 'C'};
    static const uint32_t pre_line_glyphs[4] = {'A', ' ', 'B', 'C'};
    static const float pre_wrap_y[5] = {48.0f, 48.0f, 48.0f, 48.0f, 64.0f};
    static const float pre_line_y[4] = {80.0f, 80.0f, 80.0f, 96.0f};
    if (argc < 2 || argc > 3) return 1;
    DELTA_CHECK(athena_feature_set_contains_extension(&extensions, ATHENA_FEATURE_CSS_2_1) != 0u);
    {
        const athena_status_t open_status = athena_test_render_open(argv[1], bytes,
            (uint32_t)sizeof(bytes), &package, &frame, &io);
        if (open_status != ATHENA_STATUS_SUCCESS)
        {
            const athena_status_t layout_status = athena_layout_open(&package, 0, &frame.layout);
            printf("CSS2.1 open failed: status=%d layout=%d\n", (int)open_status, (int)layout_status);
            return 1;
        }
    }
    DELTA_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    DELTA_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    {
        athena_package_section_t section;
        DELTA_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_2_1, &section) != 0u);
        DELTA_CHECK(section.count == 46u && section.stride == 12u &&
            section.version == 1u && section.flags == 0u);
    }
    DELTA_CHECK(delta_record(&semantic, "pre-wrap", 0, 0u, ATHENA_CSS1_WHITE_SPACE_PRE_WRAP,
        ATHENA_CSS1_LIST_DISC, 0u, 0u, 0u));
    DELTA_CHECK(delta_record(&semantic, "pre-line", 0, 0u, ATHENA_CSS1_WHITE_SPACE_PRE_LINE,
        ATHENA_CSS1_LIST_DISC, 0u, 0u, 0u));
    DELTA_CHECK(delta_text(&semantic, &frame.layout, "pre-wrap", pre_wrap_glyphs, pre_wrap_y, 5u));
    DELTA_CHECK(delta_text(&semantic, &frame.layout, "pre-line", pre_line_glyphs, pre_line_y, 4u));
    DELTA_CHECK(delta_record(&semantic, "inline-a", 0, ATHENA_LAYOUT_DISPLAY_INLINE_BLOCK,
        0u, 0u, 0u, 0u, 0u));
    DELTA_CHECK(delta_record(&semantic, "inline-b", 0, ATHENA_LAYOUT_DISPLAY_INLINE_BLOCK,
        0u, 0u, 0u, 0u, 0u));
    DELTA_CHECK(delta_rect(&semantic, &frame.layout, "inline-a", 64.0f, 112.0f, 40.0f, 24.0f,
        ATHENA_LAYOUT_DISPLAY_INLINE_BLOCK));
    DELTA_CHECK(delta_rect(&semantic, &frame.layout, "inline-b", 104.0f, 112.0f, 40.0f, 24.0f,
        ATHENA_LAYOUT_DISPLAY_INLINE_BLOCK));
    DELTA_CHECK(delta_rect(&semantic, &frame.layout, "after-inline", 64.0f, 139.0f, 448.0f, 16.0f,
        ATHENA_LAYOUT_DISPLAY_BLOCK));
    for (index = 0u; index < 6u; ++index)
    {
        DELTA_CHECK(delta_record(&semantic, list_ids[index], 0, 0u, 0u,
            (uint8_t)(ATHENA_CSS1_LIST_DECIMAL_LEADING_ZERO + index), 0u, 0u,
            ATHENA_CSS21_LIST_ITEM));
        DELTA_CHECK(delta_marker(&semantic, &frame.layout, list_ids[index], marker_glyphs[index], marker_counts[index]));
    }
    for (index = 0u; index < 6u; ++index)
        DELTA_CHECK(delta_record(&semantic, font_ids[index], font_names[index], 0u, 0u,
            ATHENA_CSS1_LIST_DISC, 0u, 0u, 0u));
    DELTA_CHECK(delta_record(&semantic, "azimuth-leftwards", 0, 0u, 0u, 0u, 0u,
        ATHENA_CSS2_AURAL_AZIMUTH_LEFTWARDS, 0u));
    DELTA_CHECK(delta_record(&semantic, "azimuth-rightwards", 0, 0u, 0u, 0u, 0u,
        ATHENA_CSS2_AURAL_AZIMUTH_RIGHTWARDS, 0u));
    for (index = 0u; index < 2u; ++index)
    {
        athena_css2_aural_t aural;
        const uint16_t node = delta_node(&semantic, index == 0u ? "azimuth-leftwards" : "azimuth-rightwards");
        DELTA_CHECK(athena_css2_aural(&semantic, node, &aural) == ATHENA_STATUS_SUCCESS);
        DELTA_CHECK((aural.value_flags & ATHENA_CSS2_AURAL_AZIMUTH_KEYWORD) != 0u &&
            ((aural.keyword_values & ATHENA_CSS2_AURAL_AZIMUTH_MASK) >> ATHENA_CSS2_AURAL_AZIMUTH_SHIFT) ==
                (index == 0u ? ATHENA_CSS2_AURAL_AZIMUTH_LEFTWARDS : ATHENA_CSS2_AURAL_AZIMUTH_RIGHTWARDS));
    }
    for (index = 0u; index < 5u; ++index)
    {
        static const char* const ids[5] = {"volume-x-soft", "volume-soft", "volume-medium", "volume-loud", "volume-x-loud"};
        athena_css2_aural_t aural;
        const uint16_t node = delta_node(&semantic, ids[index]);
        DELTA_CHECK(delta_record(&semantic, ids[index], 0, 0u, 0u, 0u,
            (uint8_t)(index + 1u), 0u, 0u));
        DELTA_CHECK(athena_css2_aural(&semantic, node, &aural) == ATHENA_STATUS_SUCCESS);
        DELTA_CHECK((aural.value_flags & ATHENA_CSS2_AURAL_VOLUME_KEYWORD) != 0u &&
            (aural.value_flags & (ATHENA_CSS2_AURAL_VOLUME_PERCENT | ATHENA_CSS2_AURAL_VOLUME_SILENT)) == 0u &&
            aural.reserved == index + 1u && aural.volume_q4 == 0u);
    }
    for (index = 0u; index < 3u; ++index)
    {
        static const char* const ids[3] = {"speak-digits", "speak-literal", "speak-none"};
        athena_css2_aural_t aural;
        DELTA_CHECK(athena_css2_aural(&semantic, delta_node(&semantic, ids[index]), &aural) ==
            ATHENA_STATUS_SUCCESS);
        DELTA_CHECK(aural.speak == (index == 2u ? ATHENA_CSS2_AURAL_SPEAK_NONE : ATHENA_CSS2_AURAL_SPEAK_NORMAL));
    }
    DELTA_CHECK(delta_record(&semantic, "caption-removed", 0, 0u, 0u, 0u, 0u, 0u,
        ATHENA_CSS21_CAPTION_SUPPRESSED));
    {
        athena_css2_table_t table;
        athena_css2_text_style_t text;
        athena_css2_text_shadow_t shadow;
        DELTA_CHECK(athena_css2_table(&semantic, delta_node(&semantic, "caption-removed"), &table) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        DELTA_CHECK(athena_css2_text_style(&semantic, delta_node(&semantic, "removed"), &text) ==
            ATHENA_STATUS_SUCCESS && text.font_size_adjust_q8 == ATHENA_INVALID_ID16 &&
            text.font_stretch == ATHENA_CSS2_FONT_STRETCH_NORMAL);
        DELTA_CHECK(athena_css2_text_shadow(&semantic, delta_node(&semantic, "removed"), 0u, &shadow) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    DELTA_CHECK(delta_rect(&semantic, &frame.layout, "page-first", 64.0f, 395.0f, 448.0f, 20.0f,
        ATHENA_LAYOUT_DISPLAY_BLOCK));
    DELTA_CHECK(delta_rect(&semantic, &frame.layout, "page-second", 0.0f, 0.0f, 640.0f, 20.0f,
        ATHENA_LAYOUT_DISPLAY_BLOCK));
    {
        athena_package_section_t section;
        uint16_t count = 0u;
        DELTA_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_2_PAGES, &section) != 0u);
        for (index = 0u; index < section.count; ++index)
        {
            athena_css2_page_t page;
            DELTA_CHECK(athena_css2_page(&semantic, index, &page) == ATHENA_STATUS_SUCCESS);
            ++count;
            DELTA_CHECK(page.viewport_width == 640u && page.viewport_height == 480u && page.marks == 0u);
        }
        DELTA_CHECK(count == 2u);
    }
    render_config = athena_render_config_create();
    render_config.clear_color = 0xFFFFFFFFu;
    DELTA_CHECK(athena_render_init(&render, storage, (uint32_t)sizeof(storage), &render_config) ==
        ATHENA_STATUS_SUCCESS);
    DELTA_CHECK(athena_test_render_allocate(&pixels, ATHENA_TEST_RENDER_PIXEL_BYTES, 64u));
    DELTA_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        ATHENA_TEST_RENDER_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    DELTA_CHECK(athena_render_draw(&render, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    DELTA_CHECK(athena_render_readback(&render, &target) == ATHENA_STATUS_SUCCESS);
    DELTA_CHECK(athena_test_render_pixel(&target, 70u, 120u, 0xFF0000FFu));
    DELTA_CHECK(athena_test_render_pixel(&target, 110u, 120u, 0x00FF00FFu));
    if (argc == 3u)
    {
        FILE* output = fopen(argv[2], "wb");
        DELTA_CHECK(output != 0);
        DELTA_CHECK(fwrite(pixels.data, 1u, ATHENA_TEST_RENDER_PIXEL_BYTES, output) ==
            ATHENA_TEST_RENDER_PIXEL_BYTES);
        DELTA_CHECK(fclose(output) == 0);
    }
    DELTA_CHECK(athena_render_target_release(&render, &target) == ATHENA_STATUS_SUCCESS);
    DELTA_CHECK(athena_render_release(&render) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    {
        athena_package_section_t section;
        athena_css21_delta_t original;
        athena_css21_delta_t changed;
        athena_css21_delta_t query;
        uint8_t* records;
        DELTA_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_2_1, &section) != 0u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&original, records, sizeof(original));
        changed = original;
        changed.reserved = 1u;
        memcpy(records, &changed, sizeof(changed));
        DELTA_CHECK(athena_css21_delta(&semantic, original.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        changed = original;
        changed.display = 1u;
        memcpy(records, &changed, sizeof(changed));
        DELTA_CHECK(athena_css21_delta(&semantic, original.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        memcpy(&original, records + sizeof(original), sizeof(original));
        changed = original;
        changed.node_index = 0u;
        memcpy(records + sizeof(changed), &changed, sizeof(changed));
        DELTA_CHECK(athena_css21_delta(&semantic, original.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records + sizeof(original), &original, sizeof(original));
        DELTA_CHECK(athena_css21_delta(&semantic, original.node_index, &query) == ATHENA_STATUS_SUCCESS);
    }
    session = athena_config_create();
    extension = athena_feature_extension_create();
    DELTA_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_2_1, 0u) ==
        ATHENA_STATUS_SUCCESS);
    DELTA_CHECK(athena_semantic_open_config_ex(&package, &session, &extension, &semantic) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE && semantic.struct_size == 0u);
    DELTA_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_2_1, 1u) ==
        ATHENA_STATUS_SUCCESS);
    DELTA_CHECK(athena_semantic_open_config_ex(&package, &session, &extension, &semantic) ==
        ATHENA_STATUS_SUCCESS);
    DELTA_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    DELTA_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    DELTA_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    DELTA_CHECK(delta_record(&semantic, "pre-line", 0, 0u, ATHENA_CSS1_WHITE_SPACE_PRE_LINE,
        ATHENA_CSS1_LIST_DISC, 0u, 0u, 0u));
    printf("CSS2.1 delta: layout, list markers, aural, pages, malformed records and switches: success\n");
    return 0;
}
