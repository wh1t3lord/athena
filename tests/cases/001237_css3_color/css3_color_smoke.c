#include "../../support/render_test.h"

#define COLOR_CHECK(expression) \
    if (!(expression)) { printf("CSS3 color check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define COLOR_TARGET_COUNT 13u
#define COLOR_RECORD_COUNT 32u
#define COLOR_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

ATHENA_STATIC_ASSERT(sizeof(athena_css3_color_record_t) == 16u, "CSS3 color record stride changed");

static const char* const target_ids[COLOR_TARGET_COUNT] = {
    "root", "rgb", "rgba", "rgb-percent", "hsl", "hsla", "hex", "named",
    "transparent", "current", "current-color", "inherit", "initial"
};
static const uint32_t foreground[COLOR_TARGET_COUNT] = {
    0x111111FFu, 0x010203FFu, 0x07080980u, 0x0080FFFFu, 0x008000FFu, 0xFF000080u,
    0x010203FFu, 0x008000FFu, 0x00000000u, 0x121314FFu, 0x111111FFu, 0x111111FFu, 0x000000FFu
};
static const uint32_t background[COLOR_TARGET_COUNT] = {
    0x010203FFu, 0x040506FFu, 0x0A0B0C40u, 0xFF8000FFu, 0x0000FFFFu, 0xFFFF0040u,
    0x040506FFu, 0x00000000u, 0x00000000u, 0x121314FFu, 0x111111FFu, 0x010203FFu, 0x00000000u
};
static const uint16_t foreground_formats[COLOR_TARGET_COUNT] = {1u, 2u, 2u, 2u, 3u, 3u, 1u, 4u, 6u, 2u, 5u, 1u, 0u};
static const uint16_t background_formats[COLOR_TARGET_COUNT] = {1u, 2u, 2u, 2u, 3u, 3u, 1u, 6u, 6u, 5u, 5u, 1u, 0u};

static uint16_t color_node(const athena_semantic_image_t* image, const char* id)
{
    const size_t size = strlen(id);
    for (uint16_t index = 0u; index < image->nodes.count; ++index)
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

static uint16_t color_text_owner(const athena_semantic_image_t* image,
    const athena_layout_text_t* text)
{
    athena_dom_node_t node;
    if (!athena_dom_node(image, text->node_index, &node)) return ATHENA_INVALID_ID16;
    return node.parent;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[16384];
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
    COLOR_CHECK(athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_CSS_COLOR_3));
    COLOR_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    COLOR_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    COLOR_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    COLOR_CHECK(semantic.nodes.count == 47u && semantic.rules.count == 15u &&
        frame.layout.texts.count == 12u && frame.layout.glyphs.count == 12u);
    {
        athena_package_feature_extensions_t requirements;
        COLOR_CHECK(athena_package_feature_extensions(&package, &requirements) == ATHENA_STATUS_SUCCESS);
        for (uint16_t index = 0u; index < ATHENA_FEATURE_EXTENSION_WORD_COUNT; ++index)
        {
            COLOR_CHECK(requirements.required_features[index] == 0u);
            COLOR_CHECK(requirements.optional_features[index] == (index == 1u ? 4096u : 0u));
        }
    }
    for (uint16_t index = 0u; index < COLOR_TARGET_COUNT; ++index)
    {
        const uint16_t node = color_node(&semantic, target_ids[index]);
        athena_css3_color_record_t fg, bg;
        COLOR_CHECK(node != ATHENA_INVALID_ID16);
        COLOR_CHECK(athena_css3_color(&semantic, node, 0u, 0, &fg) == ATHENA_STATUS_SUCCESS);
        COLOR_CHECK(athena_css3_color(&semantic, node, 1u, 0, &bg) == ATHENA_STATUS_SUCCESS);
        COLOR_CHECK(fg.rgba == foreground[index] && bg.rgba == background[index]);
        COLOR_CHECK(fg.format == foreground_formats[index] && bg.format == background_formats[index]);
        COLOR_CHECK((fg.flags & ATHENA_CSS3_COLOR_BACKGROUND) == 0u &&
            (bg.flags & ATHENA_CSS3_COLOR_BACKGROUND) != 0u);
        COLOR_CHECK(((fg.rgba & 0xFFu) != 0xFFu) == ((fg.flags & ATHENA_CSS3_COLOR_ALPHA) != 0u));
        COLOR_CHECK(((bg.rgba & 0xFFu) != 0xFFu) == ((bg.flags & ATHENA_CSS3_COLOR_ALPHA) != 0u));
        if (index == 0u) continue;
        {
            uint8_t found = 0u;
            for (uint16_t text_index = 0u; text_index < frame.layout.texts.count; ++text_index)
            {
                athena_layout_text_t text;
                COLOR_CHECK(athena_layout_text(&frame.layout, text_index, &text));
                if (color_text_owner(&semantic, &text) != node) continue;
                COLOR_CHECK(text.color == foreground[index] && text.glyph_count == 1u);
                found = 1u;
                break;
            }
            COLOR_CHECK(found != 0u);
        }
    }
    {
        athena_package_section_t section;
        COLOR_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_COLOR_3, &section));
        COLOR_CHECK(section.count == COLOR_RECORD_COUNT && section.stride == 16u && section.version == 1u);
        for (uint16_t index = 0u; index < section.count; ++index)
        {
            athena_css3_color_record_t record;
            COLOR_CHECK(athena_css3_color_record_at(&semantic, index, 0, &record) == ATHENA_STATUS_SUCCESS);
            COLOR_CHECK(record.node_index < semantic.nodes.count && record.format <= ATHENA_CSS3_COLOR_FORMAT_MAX);
            if (index != 0u)
            {
                athena_css3_color_record_t previous;
                COLOR_CHECK(athena_css3_color_record_at(&semantic, (uint16_t)(index - 1u), 0, &previous) ==
                    ATHENA_STATUS_SUCCESS);
                COLOR_CHECK(previous.node_index < record.node_index ||
                    (previous.node_index == record.node_index &&
                        (previous.flags & ATHENA_CSS3_COLOR_BACKGROUND) == 0u &&
                        (record.flags & ATHENA_CSS3_COLOR_BACKGROUND) != 0u));
            }
        }
    }
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        athena_css3_color_record_t record;
        COLOR_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_COLOR_3, 0u) ==
            ATHENA_STATUS_SUCCESS);
        COLOR_CHECK(athena_css3_color_record_at(&semantic, 0u, &extension, &record) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        COLOR_CHECK(athena_css3_color(&semantic, 0u, 0u, &extension, &record) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        COLOR_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_COLOR_3, 1u) ==
            ATHENA_STATUS_SUCCESS);
        COLOR_CHECK(athena_css3_color_record_at(&semantic, 0u, &extension, &record) == ATHENA_STATUS_SUCCESS);
    }
    {
        athena_package_section_t section;
        athena_css3_color_record_t first, original, query;
        uint8_t* records;
        COLOR_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_COLOR_3, &section));
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&first, records, sizeof(first));
        memcpy(&original, &first, sizeof(original));
        first.format = (uint16_t)(ATHENA_CSS3_COLOR_FORMAT_MAX + 1u);
        memcpy(records, &first, sizeof(first));
        COLOR_CHECK(athena_css3_color_record_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        COLOR_CHECK(athena_css3_color_record_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_SUCCESS);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    COLOR_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) == ATHENA_STATUS_SUCCESS);
    COLOR_CHECK(athena_test_render_allocate(&pixels, COLOR_PIXEL_BYTES, 64u));
    COLOR_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        COLOR_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    COLOR_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    COLOR_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    COLOR_CHECK(stats.command_count == 22u && stats.batch_count == 18u && stats.draw_call_count == 18u);
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        COLOR_CHECK(output != 0);
        COLOR_CHECK(fwrite(pixels.data, 1u, COLOR_PIXEL_BYTES, output) == COLOR_PIXEL_BYTES);
        COLOR_CHECK(fclose(output) == 0);
    }
    COLOR_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    COLOR_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS3 color: RGB/HSL/currentColor, canonical records and section 87: success\n");
    return 0;
}
