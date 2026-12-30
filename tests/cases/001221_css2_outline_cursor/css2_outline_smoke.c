#include "../../support/render_test.h"

#define OUTLINE_CHECK(expression) \
    if (!(expression)) { printf("CSS2 outline check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define OUTLINE_PACKAGE_CAPACITY 65536u
#define OUTLINE_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)
#define OUTLINE_TARGET_COUNT 17u

ATHENA_STATIC_ASSERT(ATHENA_FEATURE_WORD_COUNT == 4u, "legacy feature ABI changed");
ATHENA_STATIC_ASSERT(ATHENA_FEATURE_EXTENSION_WORD_COUNT == 4u, "extended feature ABI changed");
ATHENA_STATIC_ASSERT(sizeof(athena_css2_outline_t) == 12u, "CSS2 outline stride changed");
ATHENA_STATIC_ASSERT(sizeof(athena_css2_cursor_t) == 4u, "CSS2 cursor stride changed");

static const char* const target_ids[OUTLINE_TARGET_COUNT] = {
    "none", "dotted", "dashed", "solid", "double", "groove", "ridge", "inset", "outset",
    "shorthand", "inherit-parent", "inherit-child", "zero", "text-target", "wait-target",
    "help-target", "progress-target"
};
static const uint16_t expected_width[OUTLINE_TARGET_COUNT] = {
    16u, 16u, 48u, 80u, 32u, 48u, 48u, 32u, 32u, 16u, 16u, 16u, 0u, 48u, 48u, 48u, 48u
};
static const uint8_t expected_style[OUTLINE_TARGET_COUNT] = {
    0u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 9u, 3u, 4u, 4u, 0u, 0u, 0u, 0u, 0u
};
static const uint32_t expected_color[OUTLINE_TARGET_COUNT] = {
    0x010203FFu, 0x0A0B0CFFu, 0x0D0E0FFFu, 0x000000FFu, 0x131415FFu, 0x111111FFu,
    0x191A1BFFu, 0x1C1D1EFFu, 0x1F2021FFu, 0x222324FFu, 0x252627FFu, 0x252627FFu,
    0x000000FFu, 0x000000FFu, 0x000000FFu, 0x000000FFu, 0x000000FFu
};
static const uint8_t expected_outline_flags[OUTLINE_TARGET_COUNT] = {
    0u, 0u, 0u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 1u, 1u, 1u, 1u, 1u
};
static const uint8_t expected_cursor[OUTLINE_TARGET_COUNT] = {
    0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 9u, 10u, 11u, 12u, 13u, 14u, 15u, 16u
};
static const uint8_t expected_cursor_flags[OUTLINE_TARGET_COUNT] = {
    0u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u
};

static uint16_t outline_node(const athena_semantic_image_t* image, const char* id)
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

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[OUTLINE_PACKAGE_CAPACITY];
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
    OUTLINE_CHECK(athena_feature_set_contains_extension(&extensions, ATHENA_FEATURE_CSS_2_OUTLINE) != 0u);
    OUTLINE_CHECK(athena_feature_set_contains_extension(&extensions, ATHENA_FEATURE_CSS_2_CURSOR) != 0u);
    OUTLINE_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    OUTLINE_CHECK(package.read_calls == 2u);
    OUTLINE_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    OUTLINE_CHECK(semantic.nodes.count == 49u && semantic.rules.count == 19u &&
        frame.layout.boxes.count == 20u && frame.layout.texts.count == 16u &&
        frame.layout.glyphs.count == 16u && frame.commands.count == 1306u &&
        frame.batches.count == 21u && frame.clips.count == 0u);
    {
        athena_package_feature_extensions_t requirements;
        OUTLINE_CHECK(athena_package_feature_extensions(&package, &requirements) == ATHENA_STATUS_SUCCESS);
        for (index = 0u; index < ATHENA_FEATURE_EXTENSION_WORD_COUNT; ++index)
        {
            OUTLINE_CHECK(requirements.required_features[index] == 0u);
            OUTLINE_CHECK(requirements.optional_features[index] == (index == 1u ? 3u : 0u));
        }
    }
    {
        athena_package_section_t outline_section;
        athena_package_section_t cursor_section;
        OUTLINE_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_2_OUTLINE, &outline_section) != 0u);
        OUTLINE_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_2_CURSOR, &cursor_section) != 0u);
        OUTLINE_CHECK(outline_section.count == 21u && outline_section.stride == 12u &&
            outline_section.version == 1u && cursor_section.count == 21u &&
            cursor_section.stride == 4u && cursor_section.version == 1u);
    }
    for (index = 0u; index < OUTLINE_TARGET_COUNT; ++index)
    {
        const uint16_t node = outline_node(&semantic, target_ids[index]);
        athena_css2_outline_t outline;
        athena_css2_cursor_t cursor;
        OUTLINE_CHECK(node != ATHENA_INVALID_ID16);
        OUTLINE_CHECK(athena_css2_outline(&semantic, node, &outline) == ATHENA_STATUS_SUCCESS);
        OUTLINE_CHECK(athena_css2_cursor(&semantic, node, &cursor) == ATHENA_STATUS_SUCCESS);
        OUTLINE_CHECK(outline.node_index == node && outline.width_q4 == expected_width[index] &&
            outline.style == expected_style[index] && outline.color == expected_color[index] &&
            outline.flags == expected_outline_flags[index] && outline.reserved == 0u);
        if (cursor.node_index != node || cursor.cursor != expected_cursor[index] ||
            cursor.flags != expected_cursor_flags[index])
            printf("cursor mismatch %s actual=%u/%u expected=%u/%u\n", target_ids[index],
                (unsigned)cursor.cursor, (unsigned)cursor.flags,
                (unsigned)expected_cursor[index], (unsigned)expected_cursor_flags[index]);
        OUTLINE_CHECK(cursor.node_index == node && cursor.cursor == expected_cursor[index] &&
            cursor.flags == expected_cursor_flags[index]);
    }
    {
        athena_layout_box_t box;
        athena_paint_command_t command;
        memset(&box, 0, sizeof(box));
        box.width = 10.0f;
        box.height = 10.0f;
        OUTLINE_CHECK(athena_css2_outline_rect(&box, 16u, ATHENA_CSS1_BORDER_STYLE_SOLID,
            0x010203FFu, 0u, 0u, &command) != 0u);
        OUTLINE_CHECK(command.x == 0.0f && command.y == 0.0f && command.width == 10.0f &&
            command.height == 1.0f && command.color == 0x010203FFu && command.kind == ATHENA_PAINT_RECT);
        OUTLINE_CHECK(!athena_css2_outline_rect(&box, 16u, ATHENA_CSS1_BORDER_STYLE_SOLID,
            0x010203FFu, 0u, 1u, &command));
        OUTLINE_CHECK(!athena_css2_outline_rect(&box, 16u, ATHENA_CSS1_BORDER_STYLE_HIDDEN,
            0x010203FFu, 0u, 0u, &command));
    }
    {
        athena_package_section_t section;
        athena_css2_outline_t first;
        athena_css2_outline_t original;
        athena_css2_outline_t query;
        uint8_t* records;
        OUTLINE_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_2_OUTLINE, &section) != 0u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&first, records, sizeof(first));
        memcpy(&original, &first, sizeof(original));
        first.style = ATHENA_CSS1_BORDER_STYLE_HIDDEN;
        memcpy(records, &first, sizeof(first));
        OUTLINE_CHECK(athena_css2_outline(&semantic, original.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        OUTLINE_CHECK(athena_css2_outline(&semantic, original.node_index, &query) == ATHENA_STATUS_SUCCESS);
    }
    {
        athena_package_section_t section;
        athena_css2_cursor_t first;
        athena_css2_cursor_t original;
        athena_css2_cursor_t query;
        uint8_t* records;
        OUTLINE_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_2_CURSOR, &section) != 0u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&first, records, sizeof(first));
        memcpy(&original, &first, sizeof(original));
        first.cursor = 17u;
        memcpy(records, &first, sizeof(first));
        OUTLINE_CHECK(athena_css2_cursor(&semantic, original.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        OUTLINE_CHECK(athena_css2_cursor(&semantic, original.node_index, &query) == ATHENA_STATUS_SUCCESS);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    OUTLINE_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    OUTLINE_CHECK(athena_test_render_allocate(&pixels, OUTLINE_PIXEL_BYTES, 64u));
    OUTLINE_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        OUTLINE_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    OUTLINE_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    OUTLINE_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    OUTLINE_CHECK(stats.command_count == 1306u && stats.batch_count == 21u && stats.draw_call_count == 21u);
    OUTLINE_CHECK(athena_test_render_pixel(&target, 639u, 479u, 0xFFFFFFFFu));
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        OUTLINE_CHECK(output != 0);
        OUTLINE_CHECK(fwrite(pixels.data, 1u, OUTLINE_PIXEL_BYTES, output) == OUTLINE_PIXEL_BYTES);
        OUTLINE_CHECK(fclose(output) == 0);
    }
    session = athena_config_create();
    extension = athena_feature_extension_create();
    OUTLINE_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_2_OUTLINE, 0u) ==
        ATHENA_STATUS_SUCCESS);
    OUTLINE_CHECK(athena_semantic_open_config_ex(&package, &session, &extension, &semantic) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE && semantic.struct_size == 0u);
    OUTLINE_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_2_OUTLINE, 1u) ==
        ATHENA_STATUS_SUCCESS);
    OUTLINE_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_2_CURSOR, 0u) ==
        ATHENA_STATUS_SUCCESS);
    OUTLINE_CHECK(athena_semantic_open_config_ex(&package, &session, &extension, &semantic) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE && semantic.struct_size == 0u);
    OUTLINE_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_2_CURSOR, 1u) ==
        ATHENA_STATUS_SUCCESS);
    OUTLINE_CHECK(athena_semantic_open_config_ex(&package, &session, &extension, &semantic) ==
        ATHENA_STATUS_SUCCESS);
    OUTLINE_CHECK(athena_semantic_open_config(&package, &session, &semantic) == ATHENA_STATUS_SUCCESS);
    OUTLINE_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    OUTLINE_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS2 outline/cursor: all styles, invert, shorthand, URI fallback and switches: success\n");
    return 0;
}
