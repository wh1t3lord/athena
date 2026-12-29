#include "../../support/render_test.h"

#define LIST_CHECK(expression) \
    if (!(expression)) { printf("CSS1 list-style check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define LIST_PACKAGE_CAPACITY 20480u
#define LIST_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 900u)

ATHENA_STATIC_ASSERT(ATHENA_FEATURE_WORD_COUNT == 4u, "legacy feature ABI changed");
ATHENA_STATIC_ASSERT(ATHENA_FEATURE_EXTENSION_WORD_COUNT == 4u, "extended feature ABI changed");

typedef struct list_case_t
{
    const char* id;
    uint8_t type;
    uint8_t position;
    uint8_t image;
} list_case_t;
static const list_case_t cases[] = {
    {"root", 0u, 0u, 0u}, {"disc", 0u, 0u, 0u}, {"disc-item", 0u, 0u, 0u},
    {"circle", 1u, 0u, 0u}, {"circle-item", 1u, 0u, 0u},
    {"square", 2u, 0u, 0u}, {"square-item", 2u, 0u, 0u},
    {"decimal", 3u, 0u, 0u}, {"decimal-first", 3u, 0u, 0u}, {"decimal-second", 3u, 0u, 0u},
    {"lower-roman", 4u, 0u, 0u}, {"lr-1", 4u, 0u, 0u}, {"lr-2", 4u, 0u, 0u},
    {"lr-3", 4u, 0u, 0u}, {"lr-4", 4u, 0u, 0u},
    {"upper-roman", 5u, 0u, 0u}, {"ur-1", 5u, 0u, 0u}, {"ur-2", 5u, 0u, 0u},
    {"ur-3", 5u, 0u, 0u}, {"ur-4", 5u, 0u, 0u},
    {"lower-alpha", 6u, 0u, 0u}, {"la-1", 6u, 0u, 0u}, {"la-2", 6u, 0u, 0u},
    {"upper-alpha", 7u, 0u, 0u}, {"ua-1", 7u, 0u, 0u}, {"ua-2", 7u, 0u, 0u},
    {"none", 8u, 0u, 0u}, {"none-item", 8u, 0u, 0u},
    {"image", 0u, 0u, 1u}, {"image-item", 0u, 0u, 1u},
    {"image-inside", 0u, 1u, 1u}, {"image-inside-item", 0u, 1u, 1u},
    {"image-fallback", 2u, 0u, 2u}, {"image-fallback-item", 2u, 0u, 2u},
    {"image-none", 8u, 0u, 1u}, {"image-none-item", 8u, 0u, 1u},
    {"image-missing-none", 8u, 0u, 2u}, {"image-missing-none-item", 8u, 0u, 2u},
    {"inside", 2u, 1u, 0u}, {"inside-item", 2u, 1u, 0u},
    {"outside", 1u, 0u, 0u}, {"outside-item", 1u, 0u, 0u},
    {"shorthand-reset", 6u, 0u, 0u}, {"shorthand-reset-item", 6u, 0u, 0u},
    {"shorthand-invalid", 2u, 1u, 0u}, {"shorthand-invalid-item", 2u, 1u, 0u},
    {"longhand-invalid", 2u, 1u, 0u}, {"longhand-invalid-item", 2u, 1u, 0u},
    {"shorthand-none", 8u, 1u, 0u}, {"shorthand-none-item", 8u, 1u, 0u},
    {"shorthand-double-none", 8u, 0u, 0u}, {"shorthand-double-none-item", 8u, 0u, 0u},
    {"inherit-all", 6u, 1u, 0u}, {"inherit-all-item", 6u, 1u, 0u},
    {"inherit-longhand", 4u, 1u, 1u}, {"inherit-longhand-item", 4u, 1u, 1u},
    {"inherit-default", 2u, 1u, 0u}, {"inherit-default-item", 2u, 1u, 0u}
};

typedef struct list_marker_t
{
    const char* owner;
    uint16_t count;
    uint32_t codepoints[4];
} list_marker_t;
static const list_marker_t markers[] = {
    {"disc-item", 1u, {0x2022u}}, {"circle-item", 1u, {0x25E6u}},
    {"square-item", 1u, {0x25AAu}}, {"decimal-first", 2u, {49u, 46u}},
    {"decimal-second", 2u, {50u, 46u}}, {"lr-1", 2u, {105u, 46u}},
    {"lr-2", 3u, {105u, 105u, 46u}}, {"lr-3", 4u, {105u, 105u, 105u, 46u}},
    {"lr-4", 3u, {105u, 118u, 46u}}, {"ur-1", 2u, {73u, 46u}},
    {"ur-2", 3u, {73u, 73u, 46u}}, {"ur-3", 4u, {73u, 73u, 73u, 46u}},
    {"ur-4", 3u, {73u, 86u, 46u}}, {"la-1", 2u, {97u, 46u}},
    {"la-2", 2u, {98u, 46u}}, {"ua-1", 2u, {65u, 46u}},
    {"ua-2", 2u, {66u, 46u}}, {"image-fallback-item", 1u, {0x25AAu}},
    {"inside-item", 2u, {0x25AAu, 32u}}, {"outside-item", 1u, {0x25E6u}},
    {"shorthand-reset-item", 2u, {97u, 46u}},
    {"shorthand-invalid-item", 2u, {0x25AAu, 32u}},
    {"longhand-invalid-item", 2u, {0x25AAu, 32u}},
    {"inherit-all-item", 3u, {97u, 46u, 32u}},
    {"inherit-default-item", 2u, {0x25AAu, 32u}}
};

typedef struct list_image_t { const char* owner; float x; float y; } list_image_t;
static const list_image_t images[] = {
    {"image-item", 32.0f, 374.0f}, {"image-inside-item", 40.0f, 394.0f},
    {"image-none-item", 32.0f, 434.0f}, {"inherit-longhand-item", 40.0f, 634.0f}
};

static uint16_t list_node(const athena_semantic_image_t* image, const char* id)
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

static uint16_t list_box(const athena_layout_image_t* layout, uint16_t node,
    athena_layout_box_t* output)
{
    uint16_t index;
    for (index = 0u; index < layout->boxes.count; ++index)
        if (athena_layout_box(layout, index, output) && output->node_index == node) return 1u;
    return 0u;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[LIST_PACKAGE_CAPACITY];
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
    LIST_CHECK(athena_feature_set_contains_extension(&extensions, ATHENA_FEATURE_CSS_1_LIST_STYLE) != 0u);
    LIST_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    LIST_CHECK(package.read_calls == 2u);
    LIST_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    LIST_CHECK(frame.layout.texts.count == 58u && frame.layout.glyphs.count == 87u &&
        frame.layout.boxes.count == 59u && frame.commands.count == 62u && frame.batches.count == 9u);
    {
        athena_package_feature_extensions_t requirements;
        LIST_CHECK(athena_package_feature_extensions(&package, &requirements) == ATHENA_STATUS_SUCCESS);
        for (index = 0u; index < ATHENA_FEATURE_EXTENSION_WORD_COUNT; ++index)
        {
            LIST_CHECK(requirements.required_features[index] == 0u);
            LIST_CHECK(requirements.optional_features[index] == (index == 0u ? 20u : 0u));
        }
    }
    for (index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index)
    {
        athena_css1_list_style_t value;
        const uint16_t node = list_node(&semantic, cases[index].id);
        LIST_CHECK(node != ATHENA_INVALID_ID16);
        LIST_CHECK(athena_css1_list_style(&semantic, node, &value) == ATHENA_STATUS_SUCCESS);
        LIST_CHECK(value.node_index == node && value.type == cases[index].type &&
            value.position == cases[index].position);
        if (cases[index].image == 0u)
        {
            LIST_CHECK(value.image_id == ATHENA_INVALID_ID16 &&
                value.image_resource == ATHENA_INVALID_ID16);
        }
        else
        {
            athena_text_view_t text;
            LIST_CHECK(value.image_id != ATHENA_INVALID_ID16);
            LIST_CHECK(athena_semantic_string(&semantic, value.image_id, &text));
            if (cases[index].image == 1u)
            {
                LIST_CHECK(value.image_resource != ATHENA_INVALID_ID16);
                LIST_CHECK(text.size == 14u && memcmp(text.data, "url(pixel.bmp)", 14u) == 0);
            }
            else
            {
                LIST_CHECK(value.image_resource == ATHENA_INVALID_ID16);
                LIST_CHECK(text.size == 16u && memcmp(text.data, "url(missing.bmp)", 16u) == 0);
            }
        }
    }
    for (index = 0u; index < sizeof(markers) / sizeof(markers[0]); ++index)
    {
        const uint16_t owner = list_node(&semantic, markers[index].owner);
        athena_layout_box_t box;
        athena_layout_text_t text;
        athena_layout_glyph_t glyph;
        uint16_t text_index;
        uint16_t found = 0u;
        uint16_t glyph_index;
        LIST_CHECK(owner != ATHENA_INVALID_ID16 && list_box(&frame.layout, owner, &box) != 0u);
        LIST_CHECK((box.flags & ATHENA_LAYOUT_DISPLAY_LIST_ITEM) != 0u);
        for (text_index = 0u; text_index < frame.layout.texts.count; ++text_index)
        {
            LIST_CHECK(athena_layout_text(&frame.layout, text_index, &text) != 0u);
            if (text.node_index != owner || (text.flags & ATHENA_LAYOUT_TEXT_LIST_MARKER) == 0u)
                continue;
            ++found;
            LIST_CHECK(text.text_id == ATHENA_INVALID_ID16 && text.glyph_count == markers[index].count);
            LIST_CHECK(text.first_glyph + text.glyph_count <= frame.layout.glyphs.count);
            LIST_CHECK(text.y == box.y);
            if (text.x == box.x)
            {
                LIST_CHECK(text.x == 40.0f);
            }
            else
            {
                LIST_CHECK(text.x == box.x - (float)text.glyph_count * 8.0f);
            }
            for (glyph_index = 0u; glyph_index < text.glyph_count; ++glyph_index)
            {
                memcpy(&glyph, frame.layout.glyphs.data +
                    (size_t)(text.first_glyph + glyph_index) * sizeof(glyph), sizeof(glyph));
                LIST_CHECK(glyph.codepoint == markers[index].codepoints[glyph_index] &&
                    glyph.text_index == text_index && glyph.y == box.y);
            }
        }
        LIST_CHECK(found == 1u);
    }
    for (index = 0u; index < sizeof(images) / sizeof(images[0]); ++index)
    {
        const uint16_t owner = list_node(&semantic, images[index].owner);
        athena_css1_list_style_t value;
        uint16_t command_index;
        uint16_t found = 0u;
        LIST_CHECK(athena_css1_list_style(&semantic, owner, &value) == ATHENA_STATUS_SUCCESS);
        for (command_index = 0u; command_index < frame.commands.count; ++command_index)
        {
            athena_paint_command_t command;
            athena_layout_box_t box;
            LIST_CHECK(athena_paint_command(&frame, command_index, &command) != 0u);
            if (command.kind != ATHENA_PAINT_IMAGE) continue;
            LIST_CHECK(athena_layout_box(&frame.layout, command.box_index, &box));
            if (box.node_index != owner) continue;
            ++found;
            LIST_CHECK(command.source_index == value.image_resource &&
                command.x == images[index].x && command.y == images[index].y &&
                command.width == 1.0f && command.height == 1.0f && command.color == 0xFFFFFFFFu);
        }
        LIST_CHECK(found == 1u);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    LIST_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) == ATHENA_STATUS_SUCCESS);
    LIST_CHECK(athena_test_render_allocate(&pixels, LIST_PIXEL_BYTES, 64u));
    LIST_CHECK(athena_render_target_init(&target, 640u, 900u, pixels.data,
        LIST_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    LIST_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    LIST_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    LIST_CHECK(stats.command_count == 62u && stats.batch_count == 9u && stats.draw_call_count == 9u);
    LIST_CHECK(athena_test_render_pixel(&target, 639u, 899u, 0xFFFFFFFFu));
    for (index = 0u; index < sizeof(images) / sizeof(images[0]); ++index)
        LIST_CHECK(athena_test_render_pixel(&target, (uint16_t)images[index].x,
            (uint16_t)images[index].y, 0x40C080FFu));
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        LIST_CHECK(output != 0);
        LIST_CHECK(fwrite(pixels.data, 1u, LIST_PIXEL_BYTES, output) == LIST_PIXEL_BYTES);
        LIST_CHECK(fclose(output) == 0);
    }
    {
        athena_package_section_t section;
        athena_css1_list_style_t first;
        athena_css1_list_style_t original;
        athena_css1_list_style_t second;
        athena_css1_list_style_t query;
        uint8_t* records;
        LIST_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_1_LIST_STYLE, &section) != 0u && section.count == 61u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&first, records, sizeof(first));
        memcpy(&original, &first, sizeof(original));
        memcpy(&second, records + sizeof(first), sizeof(second));
        first.type = (uint8_t)(ATHENA_CSS1_LIST_TYPE_MAX + 1u);
        memcpy(records, &first, sizeof(first));
        LIST_CHECK(athena_css1_list_style(&semantic, original.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.image_resource = 0u;
        memcpy(records, &first, sizeof(first));
        LIST_CHECK(athena_css1_list_style(&semantic, original.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.node_index = second.node_index;
        memcpy(records, &first, sizeof(first));
        LIST_CHECK(athena_css1_list_style(&semantic, second.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        LIST_CHECK(athena_css1_list_style(&semantic, original.node_index, &first) == ATHENA_STATUS_SUCCESS);
    }
    session = athena_config_create();
    extension = athena_feature_extension_create();
    LIST_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_1_LIST_STYLE, 0u) ==
        ATHENA_STATUS_SUCCESS);
    LIST_CHECK(athena_semantic_open_config_ex(&package, &session, &extension, &semantic) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE && semantic.struct_size == 0u);
    LIST_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_1_LIST_STYLE, 1u) ==
        ATHENA_STATUS_SUCCESS);
    LIST_CHECK(athena_semantic_open_config_ex(&package, &session, &extension, &semantic) ==
        ATHENA_STATUS_SUCCESS);
    LIST_CHECK(athena_semantic_open_config(&package, &session, &semantic) == ATHENA_STATUS_SUCCESS);
    LIST_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    LIST_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS1 list-style: 58 IDs, 61 records, 25 text and 4 image markers, 62 commands, 9 draw calls: success\n");
    return 0;
}
