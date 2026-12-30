#include "../../support/render_test.h"

#define RANGE_CHECK(expression) \
    if (!(expression)) { printf("CSS2.1 list/font check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define RANGE_COUNT 54u
#define SYSTEM_COUNT 12u

typedef struct range_expected_t
{
    const char* id;
    uint8_t type;
    uint8_t count;
    uint32_t glyphs[12];
} range_expected_t;

static const range_expected_t expected_ranges[RANGE_COUNT] = {
    {"dz08", 9u, 3u, {'0', '8', '.'}}, {"dz09", 9u, 3u, {'0', '9', '.'}},
    {"dz10", 9u, 3u, {'1', '0', '.'}}, {"dz98", 9u, 3u, {'9', '8', '.'}},
    {"dz99", 9u, 3u, {'9', '9', '.'}}, {"dz100", 9u, 4u, {'1', '0', '0', '.'}},
    {"dz101", 9u, 4u, {'1', '0', '1', '.'}}, {"bad-start", 9u, 3u, {'0', '1', '.'}},
    {"g16", 10u, 2u, {0x03C0u, '.'}}, {"g17", 10u, 2u, {0x03C1u, '.'}},
    {"g23", 10u, 2u, {0x03C8u, '.'}}, {"g24", 10u, 2u, {0x03C9u, '.'}},
    {"g25", 10u, 3u, {0x03B1u, 0x03B1u, '.'}},
    {"arm08", 11u, 2u, {0x0538u, '.'}}, {"arm09", 11u, 2u, {0x0539u, '.'}},
    {"arm98", 11u, 3u, {0x0542u, 0x0538u, '.'}}, {"arm99", 11u, 3u, {0x0542u, 0x0539u, '.'}},
    {"arm100", 11u, 2u, {0x0543u, '.'}},
    {"arm9998", 11u, 5u, {0x0554u, 0x054Bu, 0x0542u, 0x0538u, '.'}},
    {"arm9999", 11u, 5u, {0x0554u, 0x054Bu, 0x0542u, 0x0539u, '.'}},
    {"arm10000", 11u, 6u, {'1', '0', '0', '0', '0', '.'}},
    {"arm999", 11u, 4u, {0x054Bu, 0x0542u, 0x0539u, '.'}},
    {"arm1000", 11u, 2u, {0x054Cu, '.'}},
    {"geo08", 12u, 2u, {0x10D7u, '.'}}, {"geo09", 12u, 2u, {0x10D8u, '.'}},
    {"geo98", 12u, 3u, {0x10E1u, 0x10D7u, '.'}}, {"geo99", 12u, 3u, {0x10E1u, 0x10D8u, '.'}},
    {"geo100", 12u, 2u, {0x10E2u, '.'}},
    {"geo9998", 12u, 5u, {0x10F3u, 0x10EAu, 0x10E1u, 0x10D7u, '.'}},
    {"geo9999", 12u, 5u, {0x10F3u, 0x10EAu, 0x10E1u, 0x10D8u, '.'}},
    {"geo10000", 12u, 6u, {'1', '0', '0', '0', '0', '.'}},
    {"geo999", 12u, 4u, {0x10EAu, 0x10E1u, 0x10D8u, '.'}},
    {"geo1000", 12u, 2u, {0x10EBu, '.'}},
    {"lr3998", 4u, 12u, {'m', 'm', 'm', 'c', 'm', 'x', 'c', 'v', 'i', 'i', 'i', '.'}},
    {"lr3999", 4u, 10u, {'m', 'm', 'm', 'c', 'm', 'x', 'c', 'i', 'x', '.'}},
    {"lr4000", 4u, 5u, {'4', '0', '0', '0', '.'}},
    {"ur98", 5u, 7u, {'X', 'C', 'V', 'I', 'I', 'I', '.'}},
    {"ur99", 5u, 5u, {'X', 'C', 'I', 'X', '.'}}, {"ur100", 5u, 2u, {'C', '.'}},
    {"ll24", 13u, 2u, {'x', '.'}}, {"ll25", 13u, 2u, {'y', '.'}},
    {"ll26", 13u, 2u, {'z', '.'}}, {"ll27", 13u, 3u, {'a', 'a', '.'}},
    {"ll701", 13u, 3u, {'z', 'y', '.'}}, {"ll702", 13u, 3u, {'z', 'z', '.'}},
    {"ll703", 13u, 4u, {'a', 'a', 'a', '.'}},
    {"ul24", 14u, 2u, {'X', '.'}}, {"ul25", 14u, 2u, {'Y', '.'}},
    {"ul26", 14u, 2u, {'Z', '.'}}, {"ul27", 14u, 3u, {'A', 'A', '.'}},
    {"la24", 6u, 2u, {'x', '.'}}, {"la25", 6u, 2u, {'y', '.'}},
    {"la26", 6u, 2u, {'z', '.'}}, {"la27", 6u, 3u, {'a', 'a', '.'}}
};

static const char* const system_ids[SYSTEM_COUNT] = {
    "sys-caption", "sys-inherit", "sys-reset", "sys-priority", "sys-source", "sys-longhand",
    "sys-shorthand", "sys-icon", "sys-message", "sys-small-caption", "sys-status", "sys-invalid"
};
static const char* const system_fonts[SYSTEM_COUNT] = {
    "caption", "caption", 0, "menu", "menu", 0, "caption", "icon", "message-box",
    "small-caption", "status-bar", "caption"
};

static uint16_t range_node(const athena_semantic_image_t* image, const char* id)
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

static uint16_t range_string(const athena_semantic_image_t* image, const char* id)
{
    const size_t size = strlen(id);
    uint16_t index;
    for (index = 0u; index < image->string_table.count; ++index)
    {
        athena_text_view_t text;
        if (athena_semantic_string(image, index, &text) && text.size == size &&
            memcmp(text.data, id, size) == 0) return index;
    }
    return ATHENA_INVALID_ID16;
}

static int range_marker(const athena_semantic_image_t* semantic,
    const athena_layout_image_t* layout, const range_expected_t* expected)
{
    const uint16_t node = range_node(semantic, expected->id);
    athena_css21_delta_t delta;
    uint16_t index;
    uint16_t found = 0u;
    if (node == ATHENA_INVALID_ID16 || athena_css21_delta(semantic, node, &delta) != ATHENA_STATUS_SUCCESS ||
        delta.list_type != expected->type || (delta.flags & ATHENA_CSS21_LIST_ITEM) == 0u) return 0;
    for (index = 0u; index < layout->texts.count; ++index)
    {
        athena_layout_text_t text;
        athena_package_section_view_t glyphs;
        uint16_t glyph_index;
        if (!athena_layout_text(layout, index, &text) || text.node_index != node ||
            (text.flags & ATHENA_LAYOUT_TEXT_LIST_MARKER) == 0u) continue;
        ++found;
        if (text.glyph_count != expected->count || athena_layout_glyphs(layout, index, &glyphs) !=
            ATHENA_STATUS_SUCCESS) return 0;
        for (glyph_index = 0u; glyph_index < expected->count; ++glyph_index)
        {
            athena_layout_glyph_t glyph;
            memcpy(&glyph, glyphs.data + (size_t)glyph_index * sizeof(glyph), sizeof(glyph));
            if (glyph.codepoint != expected->glyphs[glyph_index]) return 0;
        }
    }
    return found == 1u;
}

static int range_system(const athena_semantic_image_t* image, uint16_t index)
{
    const uint16_t node = range_node(image, system_ids[index]);
    athena_css21_delta_t delta;
    const uint16_t expected = system_fonts[index] != 0 ? range_string(image, system_fonts[index]) : ATHENA_INVALID_ID16;
    if (node == ATHENA_INVALID_ID16 ||
        (system_fonts[index] != 0 && expected == ATHENA_INVALID_ID16)) return 0;
    return athena_css21_delta(image, node, &delta) == ATHENA_STATUS_SUCCESS &&
        delta.font_family_id == expected;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[65536];
    ATHENA_ALIGNAS(64) uint8_t storage[64];
    athena_package_t package;
    athena_semantic_image_t semantic = {0};
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_render_config_t config;
    athena_render_context_t render;
    athena_render_target_t target;
    athena_render_stats_t stats;
    athena_test_render_buffer_t pixels = {0, 0};
    uint16_t index;
    if (argc < 2 || argc > 3) return 1;
    RANGE_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    RANGE_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    RANGE_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    {
        athena_package_section_t section;
        RANGE_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_2_1, &section) != 0u);
        RANGE_CHECK(section.stride == 12u && section.version == 1u && section.flags == 0u);
    }
    for (index = 0u; index < RANGE_COUNT; ++index)
        if (!range_marker(&semantic, &frame.layout, &expected_ranges[index]))
        {
            printf("CSS2.1 marker mismatch: %s\n", expected_ranges[index].id);
            return 1;
        }
    for (index = 0u; index < SYSTEM_COUNT; ++index)
        if (!range_system(&semantic, index))
        {
            printf("CSS2.1 system-font mismatch: %s\n", system_ids[index]);
            return 1;
        }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    RANGE_CHECK(athena_render_init(&render, storage, (uint32_t)sizeof(storage), &config) == ATHENA_STATUS_SUCCESS);
    RANGE_CHECK(athena_test_render_allocate(&pixels, 640u * 900u * 4u, 64u));
    RANGE_CHECK(athena_render_target_init(&target, 640u, 900u, pixels.data,
        640u * 900u * 4u, 640u * 4u) == ATHENA_STATUS_SUCCESS);
    RANGE_CHECK(athena_render_draw(&render, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    RANGE_CHECK(athena_render_readback(&render, &target) == ATHENA_STATUS_SUCCESS);
    RANGE_CHECK(stats.command_count != 0u && stats.draw_call_count != 0u);
    if (argc == 3u)
    {
        FILE* output = fopen(argv[2], "wb");
        RANGE_CHECK(output != 0);
        RANGE_CHECK(fwrite(pixels.data, 1u, 640u * 900u * 4u, output) == 640u * 900u * 4u);
        RANGE_CHECK(fclose(output) == 0);
    }
    RANGE_CHECK(athena_render_target_release(&render, &target) == ATHENA_STATUS_SUCCESS);
    RANGE_CHECK(athena_render_release(&render) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS2.1 list/font: 54 marker ranges, 12 system-font cascade cases and RGBA: success\n");
    return 0;
}
