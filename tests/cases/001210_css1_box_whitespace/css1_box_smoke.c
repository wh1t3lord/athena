#include "../../support/render_test.h"

#define BOX_CHECK(expression) \
    if (!(expression)) { printf("CSS1 box/white-space check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define BOX_PACKAGE_CAPACITY 11200u
#define BOX_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 900u)

ATHENA_STATIC_ASSERT(ATHENA_FEATURE_WORD_COUNT == 4u, "legacy feature ABI changed");
ATHENA_STATIC_ASSERT(ATHENA_FEATURE_EXTENSION_WORD_COUNT == 4u, "extended feature ABI changed");

typedef struct box_case_t
{
    const char* id;
    uint8_t width_kind;
    uint8_t height_kind;
    float width;
    float height;
    uint8_t white_space;
} box_case_t;
static const box_case_t cases[] = {
    {"root", 0u, 0u, 0.0f, 0.0f, 0u}, {"auto", 0u, 0u, 0.0f, 0.0f, 0u},
    {"px", 1u, 1u, 64.0f, 40.0f, 0u}, {"percent", 2u, 0u, 50.0f, 0.0f, 0u},
    {"em", 1u, 1u, 32.0f, 32.0f, 0u}, {"ex", 1u, 1u, 16.0f, 16.0f, 0u},
    {"pt", 1u, 1u, 96.0f, 48.0f, 0u}, {"pc", 1u, 1u, 96.0f, 48.0f, 0u},
    {"mm", 1u, 1u, 96.0f, 48.0f, 0u}, {"cm", 1u, 1u, 96.0f, 48.0f, 0u},
    {"in", 1u, 1u, 96.0f, 48.0f, 0u}, {"zero", 1u, 1u, 0.0f, 0.0f, 0u},
    {"dimension-parent", 1u, 1u, 80.0f, 40.0f, 0u},
    {"dimension-inherit", 1u, 1u, 80.0f, 40.0f, 0u},
    {"dimension-default", 0u, 0u, 0.0f, 0.0f, 0u},
    {"dimension-invalid", 1u, 1u, 32.0f, 20.0f, 0u},
    {"normal", 1u, 0u, 48.0f, 0.0f, 0u}, {"pre", 1u, 0u, 48.0f, 0.0f, 1u},
    {"nowrap", 1u, 0u, 48.0f, 0.0f, 2u},
    {"white-parent", 1u, 0u, 96.0f, 0.0f, 1u},
    {"white-inherit", 0u, 0u, 0.0f, 0.0f, 1u},
    {"white-default", 0u, 0u, 0.0f, 0.0f, 1u},
    {"white-invalid", 1u, 0u, 48.0f, 0.0f, 1u}
};

typedef struct white_case_t
{
    const char* id;
    float first_y;
    float last_y;
    uint8_t pre;
} white_case_t;
static const white_case_t white_cases[] = {
    {"normal", 432.0f, 432.0f, 0u}, {"pre", 452.0f, 472.0f, 1u},
    {"nowrap", 492.0f, 492.0f, 0u}, {"white-inherit", 512.0f, 532.0f, 1u},
    {"white-default", 552.0f, 572.0f, 1u}, {"white-invalid", 592.0f, 612.0f, 1u}
};

static uint16_t box_node(const athena_semantic_image_t* image, const char* id)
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
    ATHENA_ALIGNAS(64) uint8_t bytes[BOX_PACKAGE_CAPACITY];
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
    BOX_CHECK(athena_feature_set_contains_extension(&extensions, ATHENA_FEATURE_CSS_1_BOX_SIZE) != 0u);
    BOX_CHECK(athena_feature_set_contains_extension(&extensions, ATHENA_FEATURE_CSS_1_WHITE_SPACE) != 0u);
    BOX_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    BOX_CHECK(package.read_calls == 2u);
    BOX_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    BOX_CHECK(frame.layout.texts.count == 32u && frame.layout.glyphs.count == 44u &&
        frame.layout.boxes.count == 24u && frame.commands.count == 32u && frame.batches.count == 1u);
    {
        athena_package_feature_extensions_t requirements;
        BOX_CHECK(athena_package_feature_extensions(&package, &requirements) == ATHENA_STATUS_SUCCESS);
        for (index = 0u; index < ATHENA_FEATURE_EXTENSION_WORD_COUNT; ++index)
        {
            BOX_CHECK(requirements.required_features[index] == 0u);
            BOX_CHECK(requirements.optional_features[index] == (index == 0u ? 96u : 0u));
        }
    }
    for (index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index)
    {
        athena_css1_box_size_t size;
        athena_css1_white_space_t space;
        const uint16_t node = box_node(&semantic, cases[index].id);
        BOX_CHECK(node != ATHENA_INVALID_ID16);
        BOX_CHECK(athena_css1_box_size(&semantic, node, &size) == ATHENA_STATUS_SUCCESS);
        BOX_CHECK(size.node_index == node && size.width_kind == cases[index].width_kind &&
            size.height_kind == cases[index].height_kind && size.width_value == cases[index].width &&
            size.height_value == cases[index].height);
        BOX_CHECK(athena_css1_white_space(&semantic, node, &space) == ATHENA_STATUS_SUCCESS);
        BOX_CHECK(space.node_index == node && space.mode == cases[index].white_space && space.reserved == 0u);
    }
    {
        athena_layout_box_t box;
        BOX_CHECK(athena_layout_box(&frame.layout, 0u, &box) && box.x == 0.0f && box.y == 0.0f &&
            box.width == 640.0f && box.height == 648.0f);
    }
    for (index = 0u; index < sizeof(white_cases) / sizeof(white_cases[0]); ++index)
    {
        static const uint32_t collapsed[5] = {97u, 32u, 98u, 32u, 99u};
        static const uint32_t preserved[5] = {97u, 32u, 32u, 98u, 99u};
        const uint16_t owner = box_node(&semantic, white_cases[index].id);
        uint16_t text_index;
        uint16_t glyph_count = 0u;
        float first_y = 0.0f;
        float last_y = 0.0f;
        for (text_index = 0u; text_index < frame.layout.texts.count; ++text_index)
        {
            athena_layout_text_t text;
            athena_dom_node_t dom_text;
            uint16_t glyph_index;
            BOX_CHECK(athena_layout_text(&frame.layout, text_index, &text) != 0u);
            if (!athena_dom_node(&semantic, text.node_index, &dom_text) || dom_text.parent != owner)
                continue;
            for (glyph_index = 0u; glyph_index < text.glyph_count; ++glyph_index)
            {
                athena_layout_glyph_t glyph;
                const uint32_t* expected = white_cases[index].pre != 0u ? preserved : collapsed;
                BOX_CHECK(glyph_count < 5u);
                memcpy(&glyph, frame.layout.glyphs.data +
                    (size_t)(text.first_glyph + glyph_index) * sizeof(glyph), sizeof(glyph));
                BOX_CHECK(glyph.codepoint == expected[glyph_count]);
                if (glyph_count == 0u) first_y = glyph.y;
                last_y = glyph.y;
                ++glyph_count;
            }
        }
        BOX_CHECK(glyph_count == 5u && first_y == white_cases[index].first_y &&
            last_y == white_cases[index].last_y);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    BOX_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) == ATHENA_STATUS_SUCCESS);
    BOX_CHECK(athena_test_render_allocate(&pixels, BOX_PIXEL_BYTES, 64u));
    BOX_CHECK(athena_render_target_init(&target, 640u, 900u, pixels.data,
        BOX_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    BOX_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    BOX_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    BOX_CHECK(stats.command_count == 32u && stats.batch_count == 1u && stats.draw_call_count == 1u);
    BOX_CHECK(athena_test_render_pixel(&target, 639u, 899u, 0xFFFFFFFFu));
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        BOX_CHECK(output != 0);
        BOX_CHECK(fwrite(pixels.data, 1u, BOX_PIXEL_BYTES, output) == BOX_PIXEL_BYTES);
        BOX_CHECK(fclose(output) == 0);
    }
    {
        athena_package_section_t section;
        athena_css1_box_size_t first;
        athena_css1_box_size_t original;
        athena_css1_box_size_t second;
        athena_css1_box_size_t query;
        athena_css1_white_space_t white;
        athena_css1_white_space_t white_query;
        uint8_t* records;
        BOX_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_1_BOX_SIZE, &section) != 0u && section.count == 25u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&first, records, sizeof(first));
        memcpy(&original, &first, sizeof(original));
        memcpy(&second, records + sizeof(first), sizeof(second));
        first.reserved[0] = 1u;
        memcpy(records, &first, sizeof(first));
        BOX_CHECK(athena_css1_box_size(&semantic, original.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.width_kind = (uint8_t)(ATHENA_CSS1_DIMENSION_MAX + 1u);
        memcpy(records, &first, sizeof(first));
        BOX_CHECK(athena_css1_box_size(&semantic, original.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.node_index = second.node_index;
        memcpy(records, &first, sizeof(first));
        BOX_CHECK(athena_css1_box_size(&semantic, second.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        BOX_CHECK(athena_css1_box_size(&semantic, original.node_index, &first) == ATHENA_STATUS_SUCCESS);
        BOX_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_1_WHITE_SPACE, &section) != 0u && section.count == 25u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&white, records, sizeof(white));
        white.mode = (uint8_t)(ATHENA_CSS1_WHITE_SPACE_MAX + 1u);
        memcpy(records, &white, sizeof(white));
        BOX_CHECK(athena_css1_white_space(&semantic, white.node_index, &white_query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        white.mode = 0u;
        white.reserved = 1u;
        memcpy(records, &white, sizeof(white));
        BOX_CHECK(athena_css1_white_space(&semantic, white.node_index, &white_query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        white.reserved = 0u;
        memcpy(records, &white, sizeof(white));
        BOX_CHECK(athena_css1_white_space(&semantic, white.node_index, &white) == ATHENA_STATUS_SUCCESS);
    }
    session = athena_config_create();
    extension = athena_feature_extension_create();
    BOX_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_1_BOX_SIZE, 0u) ==
        ATHENA_STATUS_SUCCESS);
    BOX_CHECK(athena_semantic_open_config_ex(&package, &session, &extension, &semantic) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE && semantic.struct_size == 0u);
    BOX_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_1_BOX_SIZE, 1u) ==
        ATHENA_STATUS_SUCCESS);
    BOX_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_1_WHITE_SPACE, 0u) ==
        ATHENA_STATUS_SUCCESS);
    BOX_CHECK(athena_semantic_open_config_ex(&package, &session, &extension, &semantic) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE && semantic.struct_size == 0u);
    BOX_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_1_WHITE_SPACE, 1u) ==
        ATHENA_STATUS_SUCCESS);
    BOX_CHECK(athena_semantic_open_config_ex(&package, &session, &extension, &semantic) ==
        ATHENA_STATUS_SUCCESS);
    BOX_CHECK(athena_semantic_open_config(&package, &session, &semantic) == ATHENA_STATUS_SUCCESS);
    BOX_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    BOX_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS1 box/white-space: 23 IDs, 50 records, 44 glyphs, 32 commands, one draw call: success\n");
    return 0;
}
