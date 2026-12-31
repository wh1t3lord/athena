#include "../../support/render_test.h"

#define FONT_CHECK(expression) \
    if (!(expression)) { printf("CSS3 fonts check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define FONT_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

ATHENA_STATIC_ASSERT(sizeof(athena_css3_font_t) == 16u, "Font3 record stride changed");
ATHENA_STATIC_ASSERT(sizeof(athena_css3_font_feature_t) == 12u, "Font feature stride changed");

static void font_glyph(const athena_paint_frame_t* frame, uint16_t index, athena_layout_glyph_t* glyph)
{
    memcpy(glyph, frame->layout.glyphs.data + (size_t)index * sizeof(*glyph), sizeof(*glyph));
}

static void font_dark_metrics(const athena_test_render_buffer_t* pixels, uint16_t y0,
    uint16_t* dark, uint16_t* maximum_x)
{
    *dark = 0u;
    *maximum_x = 0u;
    for (uint16_t y = y0; y < y0 + 14u; ++y)
        for (uint16_t x = 0u; x < 12u; ++x)
        {
            const uint8_t* pixel = pixels->data + (size_t)y * ATHENA_TEST_RENDER_STRIDE + (size_t)x * 4u;
            if (pixel[3] != 0u && pixel[0] < 128u)
            {
                ++*dark;
                *maximum_x = x;
            }
        }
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
    FONT_CHECK(athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_FONT_3));
    FONT_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    FONT_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    FONT_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    {
        athena_package_section_t fonts, features;
        FONT_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_FONT_3, &fonts));
        FONT_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_FONT_FEATURES_3, &features));
        FONT_CHECK(fonts.count == 9u && fonts.stride == 16u && features.count == 10u && features.stride == 12u);
        for (uint16_t index = 0u; index < fonts.count; ++index)
        {
            athena_css3_font_t font;
            FONT_CHECK(athena_css3_font_at(&semantic, index, 0, &font) == ATHENA_STATUS_SUCCESS);
            FONT_CHECK(athena_css3_font(&semantic, font.node_index, 0, &font) == ATHENA_STATUS_SUCCESS);
            if (index == 0u)
            {
                FONT_CHECK(font.kerning == ATHENA_CSS3_FONT_KERNING_NORMAL &&
                    font.synthesis == ATHENA_CSS3_FONT_SYNTHESIS_MASK &&
                    font.requested_weight == 700u && font.requested_style == ATHENA_CSS3_FONT_STYLE_ITALIC &&
                    font.feature_count == 2u);
            }
            else if (index == 2u)
            {
                FONT_CHECK(font.kerning == ATHENA_CSS3_FONT_KERNING_NONE && font.synthesis == 0u &&
                    font.feature_count == 0u);
            }
            else if (index == 5u)
            {
                FONT_CHECK(font.feature_count == 3u);
            }
        }
        {
            athena_css3_font_feature_t feature;
            FONT_CHECK(athena_css3_font_feature_at(&semantic, 0u, 0, &feature) == ATHENA_STATUS_SUCCESS &&
                feature.tag == ATHENA_FONT_TAG_KERN && feature.value == 1u);
            FONT_CHECK(athena_css3_font_feature_at(&semantic, 1u, 0, &feature) == ATHENA_STATUS_SUCCESS &&
                feature.tag == ATHENA_FONT_TAG('l', 'i', 'g', 'a') && feature.value == 1u);
            FONT_CHECK(athena_css3_font_feature(&semantic, 22u, ATHENA_FONT_TAG_KERN, 0, &feature) ==
                ATHENA_STATUS_SUCCESS && feature.value == 1u);
            FONT_CHECK(athena_css3_font_feature(&semantic, 25u, ATHENA_FONT_TAG_KERN, 0, &feature) ==
                ATHENA_STATUS_SUCCESS && feature.value == 0u);
            FONT_CHECK(athena_css3_font_feature(&semantic, 22u,
                ATHENA_FONT_TAG('s', 'm', 'c', 'p'), 0, &feature) == ATHENA_STATUS_SUCCESS && feature.value == 1u);
        }
    }
    {
        uint16_t checked_pairs = 0u;
        for (uint16_t text_index = 0u; text_index < frame.layout.texts.count; ++text_index)
        {
            athena_layout_text_t text;
            athena_dom_node_t owner;
            athena_css3_font_t font;
            athena_layout_glyph_t first, second;
            athena_css3_font_feature_t feature;
            uint8_t enabled;
            float expected;
            FONT_CHECK(athena_layout_text(&frame.layout, text_index, &text));
            if (text.glyph_count != 2u) continue;
            FONT_CHECK(athena_dom_node(&semantic, text.node_index, &owner));
            FONT_CHECK(athena_css3_font(&semantic, owner.parent, 0, &font) == ATHENA_STATUS_SUCCESS);
            enabled = font.kerning != ATHENA_CSS3_FONT_KERNING_NONE ? 1u : 0u;
            if (athena_css3_font_feature(&semantic, owner.parent, ATHENA_FONT_TAG_KERN, 0, &feature) ==
                ATHENA_STATUS_SUCCESS)
                enabled = feature.value != 0u ? 1u : 0u;
            font_glyph(&frame, text.first_glyph, &first);
            font_glyph(&frame, (uint16_t)(text.first_glyph + 1u), &second);
            expected = enabled != 0u ? 7.0f : 8.0f;
            FONT_CHECK(second.x - first.x == expected);
            ++checked_pairs;
        }
        FONT_CHECK(checked_pairs == 27u);
    }
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        athena_css3_font_t font;
        athena_css3_font_feature_t feature;
        FONT_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_FONT_3, 0u) ==
            ATHENA_STATUS_SUCCESS);
        FONT_CHECK(athena_css3_font_at(&semantic, 0u, &extension, &font) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
        FONT_CHECK(athena_css3_font(&semantic, 0u, &extension, &font) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
        FONT_CHECK(athena_css3_font_feature_at(&semantic, 0u, &extension, &feature) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        FONT_CHECK(athena_css3_font_feature(&semantic, 0u, ATHENA_FONT_TAG_KERN, &extension, &feature) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    {
        athena_package_section_t section;
        athena_css3_font_t original, malformed, query;
        uint8_t* records;
        FONT_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_FONT_3, &section));
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&original, records, sizeof(original));
        malformed = original;
        malformed.kerning = 255u;
        memcpy(records, &malformed, sizeof(malformed));
        FONT_CHECK(athena_css3_font_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        FONT_CHECK(athena_css3_font_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_SUCCESS);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    FONT_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    FONT_CHECK(athena_test_render_allocate(&pixels, FONT_PIXEL_BYTES, 64u));
    FONT_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        FONT_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    FONT_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    FONT_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    FONT_CHECK(stats.command_count == 45u && stats.batch_count == 1u && stats.draw_call_count == 1u);
    {
        uint16_t root_dark, root_max, none_dark, none_max, weight_dark, weight_max, style_dark, style_max;
        font_dark_metrics(&pixels, 0u, &root_dark, &root_max);
        font_dark_metrics(&pixels, 32u, &none_dark, &none_max);
        font_dark_metrics(&pixels, 48u, &weight_dark, &weight_max);
        font_dark_metrics(&pixels, 64u, &style_dark, &style_max);
        FONT_CHECK(root_dark > none_dark && weight_dark > none_dark && style_max > none_max);
        FONT_CHECK(root_max >= weight_max && style_dark != 0u);
    }
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        FONT_CHECK(output != 0);
        FONT_CHECK(fwrite(pixels.data, 1u, FONT_PIXEL_BYTES, output) == FONT_PIXEL_BYTES);
        FONT_CHECK(fclose(output) == 0);
    }
    FONT_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    FONT_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS3 fonts: kerning, synthesis and packed feature settings: success\n");
    return 0;
}
