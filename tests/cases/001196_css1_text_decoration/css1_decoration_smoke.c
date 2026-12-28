#include "../../support/render_test.h"

#define DECORATION_CHECK(expression) \
    if (!(expression)) { printf("CSS1 decoration check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define DECORATION_PACKAGE_CAPACITY 16384u
#define DECORATION_BLACK 0x000000FFu
#define DECORATION_PARENT 0x204080FFu

typedef struct decoration_case_t
{
    const char* id;
    uint16_t flags;
    uint16_t lines;
    uint32_t colors[3];
} decoration_case_t;

static const decoration_case_t cases[] = {
    {"root", 0u, 0u, {0u, 0u, 0u}},
    {"decoration-none", 0u, 0u, {0u, 0u, 0u}},
    {"decoration-underline", 1u, 1u, {DECORATION_BLACK, 0u, 0u}},
    {"decoration-overline", 2u, 2u, {0u, DECORATION_BLACK, 0u}},
    {"decoration-line-through", 4u, 4u, {0u, 0u, DECORATION_BLACK}},
    {"decoration-combined", 7u, 7u, {DECORATION_BLACK, DECORATION_BLACK, DECORATION_BLACK}},
    {"decoration-duplicates", 0u, 0u, {0u, 0u, 0u}},
    {"decoration-parent", 1u, 1u, {DECORATION_PARENT, 0u, 0u}},
    {"decoration-child-default", 0u, 1u, {DECORATION_PARENT, 0u, 0u}},
    {"decoration-child-none", 0u, 1u, {DECORATION_PARENT, 0u, 0u}},
    {"decoration-child-inherit", 1u, 1u, {DECORATION_BLACK, 0u, 0u}},
    {"decoration-child-overline", 2u, 3u, {DECORATION_PARENT, DECORATION_BLACK, 0u}},
    {"decoration-invalid", 1u, 1u, {DECORATION_BLACK, 0u, 0u}},
    {"decoration-none-invalid", 1u, 1u, {DECORATION_BLACK, 0u, 0u}},
    {"decoration-blink", 8u, 0u, {0u, 0u, 0u}},
    {"decoration-blink-combined", 9u, 1u, {DECORATION_BLACK, 0u, 0u}},
    {"decoration-important", 1u, 1u, {DECORATION_BLACK, 0u, 0u}}
};

static uint16_t decoration_index(const athena_semantic_image_t* image, const char* id)
{
    const size_t size = strlen(id);
    uint16_t index;
    for (index = 0u; index < image->nodes.count; ++index)
    {
        athena_dom_attribute_t attribute;
        athena_text_view_t text;
        if (!athena_dom_attribute_find(image, index, athena_text_view_make("id", 2u), &attribute))
            continue;
        if (athena_semantic_string(image, attribute.value_id, &text) &&
            text.size == size && memcmp(text.data, id, size) == 0) return index;
    }
    return ATHENA_INVALID_ID16;
}

static int decoration_visible(const athena_render_target_t* target, const athena_layout_glyph_t* glyph)
{
    const uint16_t left = (uint16_t)(glyph->x + 0.5f);
    const uint16_t top = (uint16_t)(glyph->y + 0.5f);
    uint16_t row;
    for (row = 0u; row < 14u; ++row)
    {
        uint16_t column;
        for (column = 0u; column < 10u; ++column)
        {
            const uint8_t* pixel = target->pixels + (size_t)(top + row) * target->stride_bytes +
                (size_t)(left + column) * 4u;
            if (pixel[0] != 255u || pixel[1] != 255u || pixel[2] != 255u || pixel[3] != 255u)
                return 1;
        }
    }
    return 0;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[DECORATION_PACKAGE_CAPACITY];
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
    const athena_feature_set_t features = athena_get_compiled_features();
    uint16_t visible = 0u;
    uint16_t lines = 0u;
    uint16_t index;
    if (argc < 2 || argc > 3) return 1;
    DECORATION_CHECK(athena_feature_set_contains(&features, ATHENA_FEATURE_CSS_1_DECORATION) != 0u);
    DECORATION_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    DECORATION_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    DECORATION_CHECK(semantic.nodes.count == 50u && frame.layout.texts.count == 17u &&
        frame.layout.glyphs.count == 68u && frame.commands.count == 33u);
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    DECORATION_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    DECORATION_CHECK(athena_test_render_allocate(&pixels, ATHENA_TEST_RENDER_PIXEL_BYTES, 64u));
    DECORATION_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        ATHENA_TEST_RENDER_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    DECORATION_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    DECORATION_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    DECORATION_CHECK(stats.command_count == 33u && stats.batch_count == 26u && stats.draw_call_count == 26u);
    for (index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index)
    {
        athena_css1_text_decoration_t decoration;
        athena_layout_text_t text;
        athena_package_section_view_t glyphs;
        athena_dom_node_t source;
        const uint16_t node = decoration_index(&semantic, cases[index].id);
        uint16_t text_index;
        uint16_t found = ATHENA_INVALID_ID16;
        DECORATION_CHECK(node != ATHENA_INVALID_ID16);
        DECORATION_CHECK(athena_css1_text_decoration(&semantic, node, &decoration) ==
            ATHENA_STATUS_SUCCESS);
        DECORATION_CHECK(decoration.node_index == node && decoration.flags == cases[index].flags &&
            decoration.reserved[0] == 0u && decoration.reserved[1] == 0u);
        for (text_index = 0u; text_index < frame.layout.texts.count; ++text_index)
        {
            DECORATION_CHECK(athena_layout_text(&frame.layout, text_index, &text) != 0u);
            DECORATION_CHECK(athena_dom_node(&semantic, text.node_index, &source) != 0u);
            if (source.parent == node)
            {
                DECORATION_CHECK(found == ATHENA_INVALID_ID16);
                found = text_index;
            }
        }
        DECORATION_CHECK(found != ATHENA_INVALID_ID16);
        DECORATION_CHECK(athena_layout_text(&frame.layout, found, &text) != 0u &&
            text.glyph_count == 4u && text.flags == 0u);
        DECORATION_CHECK(athena_layout_glyphs(&frame.layout, found, &glyphs) ==
            ATHENA_STATUS_SUCCESS && glyphs.count == 4u);
        {
            uint16_t glyph_index;
            for (glyph_index = 0u; glyph_index < glyphs.count; ++glyph_index)
            {
                athena_layout_glyph_t glyph;
                memcpy(&glyph, glyphs.data + (size_t)glyph_index * sizeof(glyph), sizeof(glyph));
                DECORATION_CHECK(glyph.codepoint == 97u && decoration_visible(&target, &glyph) != 0);
                ++visible;
            }
        }
        {
            uint16_t command_index;
            uint16_t seen = 0u;
            for (command_index = 0u; command_index < frame.commands.count; ++command_index)
            {
                athena_paint_command_t command;
                DECORATION_CHECK(athena_paint_command(&frame, command_index, &command) != 0u);
                if (command.source_index != found || command.kind != ATHENA_PAINT_RECT) continue;
                {
                    uint8_t part;
                    DECORATION_CHECK(command.x == text.x && command.width == 32.0f &&
                        command.height == 1.0f);
                    for (part = 0u; part < 3u; ++part)
                    {
                        const uint16_t flag = (uint16_t)((uint16_t)1u << part);
                        const float y = part == 0u ? text.y + (float)text.font_size : part == 1u ?
                            text.y - 1.0f : text.y + (float)(text.font_size * 9u) / 16.0f;
                        if (command.y != y) continue;
                        DECORATION_CHECK((cases[index].lines & flag) != 0u && (seen & flag) == 0u &&
                            command.color == cases[index].colors[part]);
                        DECORATION_CHECK(athena_test_render_pixel(&target,
                            (uint16_t)(command.x + 1.0f), (uint16_t)command.y, command.color));
                        seen = (uint16_t)(seen | flag);
                        ++lines;
                    }
                }
            }
            DECORATION_CHECK(seen == cases[index].lines);
        }
        if ((cases[index].flags & ATHENA_CSS1_TEXT_DECORATION_BLINK) != 0u)
        {
            DECORATION_CHECK(athena_css1_text_decoration_visible(&decoration, 0u) == 1u &&
                athena_css1_text_decoration_visible(&decoration, 499u) == 1u &&
                athena_css1_text_decoration_visible(&decoration, 500u) == 0u &&
                athena_css1_text_decoration_visible(&decoration, 999u) == 0u &&
                athena_css1_text_decoration_visible(&decoration, 1000u) == 1u);
        }
        else
        {
            DECORATION_CHECK(athena_css1_text_decoration_visible(&decoration, 500u) == 1u);
        }
    }
    DECORATION_CHECK(visible == 68u && lines == 16u);
    DECORATION_CHECK(athena_test_render_pixel(&target, 639u, 479u, 0xFFFFFFFFu));
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        DECORATION_CHECK(output != 0);
        DECORATION_CHECK(fwrite(pixels.data, 1u, ATHENA_TEST_RENDER_PIXEL_BYTES, output) ==
            ATHENA_TEST_RENDER_PIXEL_BYTES);
        DECORATION_CHECK(fclose(output) == 0);
    }
    {
        athena_package_section_t section;
        athena_css1_text_decoration_t first;
        athena_css1_text_decoration_t original;
        athena_css1_text_decoration_t second;
        athena_css1_text_decoration_t query;
        uint8_t* records;
        DECORATION_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_1_TEXT_DECORATION, &section) != 0u && section.count == 19u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&first, records, sizeof(first));
        memcpy(&original, &first, sizeof(original));
        memcpy(&second, records + sizeof(first), sizeof(second));
        first.reserved[0] = 1u;
        memcpy(records, &first, sizeof(first));
        DECORATION_CHECK(athena_css1_text_decoration(&semantic, 4u, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.flags = 0x8000u;
        memcpy(records, &first, sizeof(first));
        DECORATION_CHECK(athena_css1_text_decoration(&semantic, 4u, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.node_index = second.node_index;
        memcpy(records, &first, sizeof(first));
        DECORATION_CHECK(athena_css1_text_decoration(&semantic, second.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first.node_index = 0u;
        memcpy(records, &first, sizeof(first));
        DECORATION_CHECK(athena_css1_text_decoration(&semantic, 4u, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        DECORATION_CHECK(athena_css1_text_decoration(&semantic, original.node_index, &first) ==
            ATHENA_STATUS_SUCCESS);
        first.flags = 0x8000u;
        DECORATION_CHECK(athena_css1_text_decoration_visible(&first, 0u) == 0u);
        DECORATION_CHECK(athena_css1_text_decoration(0, 0u, &first) == ATHENA_STATUS_INVALID_ARGUMENT);
    }
    session = athena_config_create();
    DECORATION_CHECK(athena_config_set_feature(&session, ATHENA_FEATURE_CSS_1_DECORATION, 0u) ==
        ATHENA_STATUS_SUCCESS);
    DECORATION_CHECK(athena_semantic_open_config(&package, &session, &semantic) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE && semantic.struct_size == 0u);
    DECORATION_CHECK(athena_config_set_feature(&session, ATHENA_FEATURE_CSS_1_DECORATION, 1u) ==
        ATHENA_STATUS_SUCCESS);
    DECORATION_CHECK(athena_semantic_open_config(&package, &session, &semantic) == ATHENA_STATUS_SUCCESS);
    DECORATION_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    DECORATION_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS1 decoration: 17 runs, 16 lines, 68 visible glyphs, 33 commands, 26 draw calls: success\n");
    return 0;
}
