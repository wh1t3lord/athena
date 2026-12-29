#include "../../support/render_test.h"

#define TEXT_CHECK(expression) \
    if (!(expression)) { printf("CSS2 text check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define TEXT_PACKAGE_CAPACITY 16384u
#define TEXT_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)
#define TEXT_TARGET_COUNT 17u

ATHENA_STATIC_ASSERT(ATHENA_FEATURE_WORD_COUNT == 4u, "legacy feature ABI changed");
ATHENA_STATIC_ASSERT(ATHENA_FEATURE_EXTENSION_WORD_COUNT == 4u, "extended feature ABI changed");
ATHENA_STATIC_ASSERT(sizeof(athena_css2_text_style_t) == 8u, "CSS2 text style stride changed");
ATHENA_STATIC_ASSERT(sizeof(athena_css2_text_shadow_t) == 16u, "CSS2 text shadow stride changed");

static const char* const target_ids[TEXT_TARGET_COUNT] = {
    "adjust", "font-inherit", "stretch-narrower", "stretch", "stretch-wider", "shadow",
    "shadow-blur", "shadow-multi", "shadow-parent", "shadow-inherit", "rtl-override",
    "bidi-default", "bidi-inherit", "rtl-embed", "none", "normal-narrower", "normal-wider"
};
static const char* const target_text[TEXT_TARGET_COUNT] = {
    "a", "f", "q", "b", "w", "x", "y", "z", "p", "c", "cba", "u", "u", "def", "n", "v", "j"
};
static const uint16_t expected_adjust[TEXT_TARGET_COUNT] = {
    128u, 128u, 128u, 0xFFFFu, 0xFFFFu, 0xFFFFu, 0xFFFFu, 0xFFFFu, 0xFFFFu,
    0xFFFFu, 0xFFFFu, 0xFFFFu, 0xFFFFu, 0xFFFFu, 0xFFFFu, 0xFFFFu, 0xFFFFu
};
static const uint8_t expected_stretch[TEXT_TARGET_COUNT] = {
    6u, 6u, 5u, 1u, 2u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 4u, 5u
};
static const uint8_t expected_direction[TEXT_TARGET_COUNT] = {
    1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 2u, 2u, 2u, 2u, 1u, 1u, 1u
};
static const uint8_t expected_bidi[TEXT_TARGET_COUNT] = {
    0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 2u, 0u, 2u, 1u, 0u, 0u, 0u
};
static const uint8_t expected_shadows[TEXT_TARGET_COUNT] = {
    0u, 0u, 0u, 0u, 0u, 1u, 1u, 2u, 1u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u
};
static const uint32_t expected_shadow_colors[2] = {0x0A0B0CFFu, 0x0D0E0FFFu};

static uint16_t text_node(const athena_semantic_image_t* image, const char* id)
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

static uint16_t text_owner(const athena_semantic_image_t* image,
    const athena_layout_text_t* text)
{
    athena_dom_node_t node;
    if (!athena_dom_node(image, text->node_index, &node)) return ATHENA_INVALID_ID16;
    return node.parent;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[TEXT_PACKAGE_CAPACITY];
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
    uint16_t command_index = 0u;
    if (argc < 2 || argc > 3) return 1;
    TEXT_CHECK(athena_feature_set_contains_extension(&extensions, ATHENA_FEATURE_CSS_2_TEXT) != 0u);
    {
        const athena_status_t open_status = athena_test_render_open(argv[1], bytes,
            (uint32_t)sizeof(bytes), &package, &frame, &io);
        if (open_status != ATHENA_STATUS_SUCCESS) printf("CSS2 text open status: %d\n", (int)open_status);
        TEXT_CHECK(open_status == ATHENA_STATUS_SUCCESS);
    }
    TEXT_CHECK(package.read_calls == 2u);
    TEXT_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    TEXT_CHECK(semantic.nodes.count == 54u && semantic.rules.count == 18u &&
        frame.layout.boxes.count == 20u && frame.layout.texts.count == TEXT_TARGET_COUNT &&
        frame.layout.glyphs.count == 21u && frame.commands.count == 31u && frame.batches.count == 1u);
    {
        athena_package_feature_extensions_t requirements;
        TEXT_CHECK(athena_package_feature_extensions(&package, &requirements) == ATHENA_STATUS_SUCCESS);
        for (index = 0u; index < ATHENA_FEATURE_EXTENSION_WORD_COUNT; ++index)
        {
            TEXT_CHECK(requirements.required_features[index] == 0u);
            TEXT_CHECK(requirements.optional_features[index] == (index == 0u ? 2048u : 0u));
        }
    }
    {
        athena_package_section_t style_section;
        athena_package_section_t shadow_section;
        TEXT_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_2_TEXT_STYLE, &style_section) != 0u);
        TEXT_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_2_TEXT_SHADOW, &shadow_section) != 0u);
        TEXT_CHECK(style_section.count == 21u && style_section.stride == 8u &&
            style_section.version == 1u && shadow_section.count == 6u &&
            shadow_section.stride == 16u && shadow_section.version == 1u);
    }
    for (index = 0u; index < TEXT_TARGET_COUNT; ++index)
    {
        const uint16_t node = text_node(&semantic, target_ids[index]);
        athena_css2_text_style_t style;
        athena_layout_text_t text;
        athena_package_section_view_t glyphs;
        uint16_t shadow_index;
        uint16_t glyph_index;
        TEXT_CHECK(node != ATHENA_INVALID_ID16);
        TEXT_CHECK(athena_css2_text_style(&semantic, node, &style) == ATHENA_STATUS_SUCCESS);
        TEXT_CHECK(style.node_index == node && style.font_size_adjust_q8 == expected_adjust[index] &&
            style.font_stretch == expected_stretch[index] && style.direction == expected_direction[index] &&
            style.unicode_bidi == expected_bidi[index] && style.reserved == 0u);
        TEXT_CHECK(athena_layout_text(&frame.layout, index, &text) != 0u);
        TEXT_CHECK(text_owner(&semantic, &text) == node && text.glyph_count == strlen(target_text[index]));
        TEXT_CHECK(athena_layout_glyphs(&frame.layout, index, &glyphs) == ATHENA_STATUS_SUCCESS);
        for (glyph_index = 0u; glyph_index < text.glyph_count; ++glyph_index)
        {
            athena_layout_glyph_t glyph;
            memcpy(&glyph, glyphs.data + (size_t)glyph_index * sizeof(glyph), sizeof(glyph));
            TEXT_CHECK(glyph.codepoint == (uint8_t)target_text[index][glyph_index]);
        }
        if (expected_direction[index] == ATHENA_CSS2_DIRECTION_RTL)
        {
            TEXT_CHECK(text.x == 640.0f - (float)text.glyph_count * 8.0f);
        }
        for (shadow_index = 0u; shadow_index < expected_shadows[index]; ++shadow_index)
        {
            athena_css2_text_shadow_t shadow;
            int16_t dy;
            int16_t dx;
            const int16_t radius = shadow_index == 0u && index == 6u ? 1 : 0;
            TEXT_CHECK(athena_css2_text_shadow(&semantic, node, shadow_index, &shadow) ==
                ATHENA_STATUS_SUCCESS);
            TEXT_CHECK(shadow.node_index == node && shadow.shadow_index == shadow_index &&
                shadow.reserved == 0u);
            if (index == 5u)
            {
                TEXT_CHECK(shadow.color == 0x040506FFu && shadow.x_q4 == 32 &&
                    shadow.y_q4 == 48 && shadow.blur_q4 == 0);
            }
            else if (index == 6u)
            {
                TEXT_CHECK(shadow.color == 0x070809FFu && shadow.x_q4 == -32 &&
                    shadow.y_q4 == 16 && shadow.blur_q4 == 32);
            }
            else if (index == 7u)
            {
                TEXT_CHECK(shadow.color == expected_shadow_colors[shadow_index] &&
                    shadow.x_q4 == (shadow_index == 0u ? 16 : -16) &&
                    shadow.y_q4 == (shadow_index == 0u ? 16 : -16) && shadow.blur_q4 == 0);
            }
            else
            {
                TEXT_CHECK(shadow.color == 0x101112FFu && shadow.x_q4 == 16 &&
                    shadow.y_q4 == 32 && shadow.blur_q4 == 0);
            }
            for (dy = -radius; dy <= radius; ++dy)
            {
                for (dx = -radius; dx <= radius; ++dx)
                {
                    athena_paint_command_t command;
                    TEXT_CHECK(athena_paint_command(&frame, command_index++, &command) != 0u);
                    TEXT_CHECK(command.source_index == index && command.kind == ATHENA_PAINT_TEXT &&
                        command.color == shadow.color &&
                        command.x == text.x + (float)shadow.x_q4 / 16.0f + (float)dx &&
                        command.y == text.y + (float)shadow.y_q4 / 16.0f + (float)dy);
                }
            }
        }
        {
            athena_css2_text_shadow_t shadow;
            athena_paint_command_t command;
            TEXT_CHECK(athena_css2_text_shadow(&semantic, node, shadow_index, &shadow) ==
                ATHENA_STATUS_UNSUPPORTED_FORMAT);
            TEXT_CHECK(athena_paint_command(&frame, command_index++, &command) != 0u);
            TEXT_CHECK(command.source_index == index && command.kind == ATHENA_PAINT_TEXT &&
                command.color == 0x111111FFu && command.x == text.x && command.y == text.y);
        }
    }
    TEXT_CHECK(command_index == frame.commands.count);
    {
        athena_package_section_t section;
        athena_css2_text_style_t first;
        athena_css2_text_style_t original;
        athena_css2_text_style_t second;
        athena_css2_text_style_t query;
        uint8_t* records;
        TEXT_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_2_TEXT_STYLE, &section) != 0u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&first, records, sizeof(first));
        memcpy(&original, &first, sizeof(original));
        memcpy(&second, records + sizeof(first), sizeof(second));
        first.reserved = 1u;
        memcpy(records, &first, sizeof(first));
        TEXT_CHECK(athena_css2_text_style(&semantic, original.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.node_index = second.node_index;
        memcpy(records, &first, sizeof(first));
        TEXT_CHECK(athena_css2_text_style(&semantic, second.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        TEXT_CHECK(athena_css2_text_style(&semantic, original.node_index, &query) ==
            ATHENA_STATUS_SUCCESS);
    }
    {
        athena_package_section_t section;
        athena_css2_text_shadow_t first;
        athena_css2_text_shadow_t original;
        athena_css2_text_shadow_t second;
        athena_css2_text_shadow_t query;
        uint8_t* records;
        TEXT_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_2_TEXT_SHADOW, &section) != 0u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&first, records, sizeof(first));
        memcpy(&original, &first, sizeof(original));
        memcpy(&second, records + sizeof(first), sizeof(second));
        first.blur_q4 = -1;
        memcpy(records, &first, sizeof(first));
        TEXT_CHECK(athena_css2_text_shadow(&semantic, original.node_index, original.shadow_index,
            &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.node_index = second.node_index;
        memcpy(records, &first, sizeof(first));
        TEXT_CHECK(athena_css2_text_shadow(&semantic, second.node_index, second.shadow_index,
            &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        TEXT_CHECK(athena_css2_text_shadow(&semantic, original.node_index, original.shadow_index,
            &query) == ATHENA_STATUS_SUCCESS);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    TEXT_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    TEXT_CHECK(athena_test_render_allocate(&pixels, TEXT_PIXEL_BYTES, 64u));
    TEXT_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        TEXT_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    TEXT_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    TEXT_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    TEXT_CHECK(stats.command_count == 31u && stats.batch_count == 1u && stats.draw_call_count == 1u);
    TEXT_CHECK(athena_test_render_pixel(&target, 639u, 479u, 0xFFFFFFFFu));
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        TEXT_CHECK(output != 0);
        TEXT_CHECK(fwrite(pixels.data, 1u, TEXT_PIXEL_BYTES, output) == TEXT_PIXEL_BYTES);
        TEXT_CHECK(fclose(output) == 0);
    }
    session = athena_config_create();
    extension = athena_feature_extension_create();
    TEXT_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_2_TEXT, 0u) ==
        ATHENA_STATUS_SUCCESS);
    TEXT_CHECK(athena_semantic_open_config_ex(&package, &session, &extension, &semantic) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE && semantic.struct_size == 0u);
    TEXT_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_2_TEXT, 1u) ==
        ATHENA_STATUS_SUCCESS);
    TEXT_CHECK(athena_semantic_open_config_ex(&package, &session, &extension, &semantic) ==
        ATHENA_STATUS_SUCCESS);
    TEXT_CHECK(athena_semantic_open_config(&package, &session, &semantic) == ATHENA_STATUS_SUCCESS);
    TEXT_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    TEXT_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS2 text: font adjust/stretch, shadows, direction and bounded bidi override: success\n");
    return 0;
}
