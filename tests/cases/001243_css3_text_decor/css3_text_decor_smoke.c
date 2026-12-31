#include "../../support/render_test.h"

#define DECOR_CHECK(expression) \
    if (!(expression)) { printf("CSS3 text decoration check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define DECOR_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

ATHENA_STATIC_ASSERT(sizeof(athena_css3_text_decoration_t) == 16u, "Decoration stride changed");
ATHENA_STATIC_ASSERT(sizeof(athena_css3_text_emphasis_t) == 16u, "Emphasis stride changed");

static uint16_t decor_fragments(const athena_css3_text_decoration_t* record, uint8_t part)
{
    uint16_t count = 0u;
    for (uint32_t index = 0u; index <= 65535u; ++index)
    {
        athena_paint_command_t command;
        if (!athena_css3_decoration_fragment(record, part, (uint16_t)index, 16.0f, 0.0f, 0.0f,
            16.0f, &command)) break;
        if (command.kind != ATHENA_PAINT_RECT || command.color != record->rgba) return 0u;
        ++count;
    }
    return count;
}

static uint16_t emphasis_fragments(const athena_css3_text_emphasis_t* record)
{
    uint16_t count = 0u;
    for (uint16_t index = 0u; index < 25u; ++index)
    {
        athena_paint_command_t command;
        if (athena_css3_emphasis_fragment(record, 0u, index, 16.0f, 0.0f, 0.0f, &command)) ++count;
    }
    return count;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[32768];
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
    DECOR_CHECK(athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_TEXT_DECOR_3));
    DECOR_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    DECOR_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    DECOR_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    {
        athena_package_section_t decorations, emphasis, shadows;
        DECOR_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_TEXT_DECORATION_3, &decorations));
        DECOR_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_TEXT_EMPHASIS_3, &emphasis));
        DECOR_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_2_TEXT_SHADOW, &shadows));
        DECOR_CHECK(decorations.count == 20u && decorations.stride == 16u &&
            emphasis.count == 20u && emphasis.stride == 16u && shadows.count == 18u);
        for (uint16_t index = 0u; index < decorations.count; ++index)
        {
            athena_css3_text_decoration_t decoration;
            athena_css3_text_emphasis_t mark;
            DECOR_CHECK(athena_css3_decoration_at(&semantic, index, 0, &decoration) == ATHENA_STATUS_SUCCESS);
            DECOR_CHECK(athena_css3_decoration(&semantic, decoration.node_index, 0, &decoration) ==
                ATHENA_STATUS_SUCCESS);
            DECOR_CHECK(athena_css3_emphasis_at(&semantic, index, 0, &mark) == ATHENA_STATUS_SUCCESS);
            DECOR_CHECK(athena_css3_emphasis(&semantic, mark.node_index, 0, &mark) == ATHENA_STATUS_SUCCESS);
            if (index == 0u)
            {
                DECOR_CHECK(decoration.line == 7u && decoration.style == 0u &&
                    decoration.underline_position == ATHENA_CSS3_UNDERLINE_UNDER &&
                    decoration.rgba == 0x102030FFu && decoration.flags == 1u);
                DECOR_CHECK(mark.shape == ATHENA_CSS3_EMPHASIS_DOT && mark.codepoint == 0x2022u &&
                    mark.position == 9u);
            }
            else if (index == 2u)
            {
                DECOR_CHECK(decoration.line == 1u && decoration.style == ATHENA_CSS3_DECORATION_DOUBLE &&
                    decoration.rgba == 0x0000FFFFu && decoration.underline_position == 0u);
            }
            else if (index == 3u)
            {
                DECOR_CHECK(decoration.line == 2u && decoration.style == ATHENA_CSS3_DECORATION_DOTTED &&
                    decoration.rgba == 0xFF0000FFu);
            }
            else if (index == 5u)
            {
                DECOR_CHECK(decoration.line == 7u && decoration.style == ATHENA_CSS3_DECORATION_WAVY);
            }
            else if (index == 8u)
            {
                DECOR_CHECK(mark.shape == ATHENA_CSS3_EMPHASIS_CIRCLE &&
                    mark.fill == ATHENA_CSS3_EMPHASIS_OPEN && mark.position == 6u &&
                    mark.codepoint == 0x25CBu && mark.rgba == 0x0000FFFFu);
            }
            else if (index == 9u)
            {
                DECOR_CHECK(mark.shape == ATHENA_CSS3_EMPHASIS_DOUBLE_CIRCLE &&
                    mark.codepoint == 0x25C9u && mark.rgba == 0x008000FFu);
            }
            else if (index == 10u)
            {
                DECOR_CHECK(mark.shape == ATHENA_CSS3_EMPHASIS_TRIANGLE &&
                    mark.fill == ATHENA_CSS3_EMPHASIS_OPEN && mark.codepoint == 0x25B3u);
            }
            else if (index == 11u)
            {
                DECOR_CHECK(mark.shape == ATHENA_CSS3_EMPHASIS_SESAME && mark.codepoint == 0xFE45u);
            }
            else if (index == 12u)
            {
                DECOR_CHECK(mark.shape == ATHENA_CSS3_EMPHASIS_STRING && mark.codepoint == 0x2Au &&
                    mark.rgba == 0x0000FFFFu && emphasis_fragments(&mark) == 0u);
            }
            else if (index == 14u)
            {
                DECOR_CHECK(decoration.underline_position == 0u && mark.shape == 0u && mark.position == 9u);
            }
            else if (index == 15u)
            {
                DECOR_CHECK(decoration.line == 0u && decoration.style == 0u &&
                    mark.shape == ATHENA_CSS3_EMPHASIS_DOT && mark.codepoint == 0x2022u);
            }
            else if (index == 16u)
            {
                DECOR_CHECK(decoration.style == ATHENA_CSS3_DECORATION_DASHED &&
                    decoration.rgba == 0x0000FFFFu && mark.shape == ATHENA_CSS3_EMPHASIS_TRIANGLE &&
                    mark.fill == ATHENA_CSS3_EMPHASIS_OPEN && mark.rgba == 0x008000FFu);
            }
            else if (index == 17u)
            {
                DECOR_CHECK(decoration.rgba == 0x01020380u && mark.rgba == 0xABCDEFFFu);
            }
            else if (index == 18u)
            {
                DECOR_CHECK(decoration.line == 1u && decoration.style == 0u &&
                    decoration.underline_position == ATHENA_CSS3_UNDERLINE_UNDER &&
                    mark.shape == ATHENA_CSS3_EMPHASIS_DOT && mark.codepoint == 0x2022u);
            }
            else if (index == 19u)
            {
                DECOR_CHECK(decoration.line == 0u && mark.shape == 0u);
            }
            if (index < 13u && mark.shape != 0u && mark.shape != ATHENA_CSS3_EMPHASIS_STRING)
            {
                DECOR_CHECK(emphasis_fragments(&mark) != 0u);
            }
        }
        {
            athena_css2_text_shadow_t shadow;
            DECOR_CHECK(athena_css2_text_shadow(&semantic, 8u, 0u, &shadow) == ATHENA_STATUS_SUCCESS);
            DECOR_CHECK(shadow.color == 0x808080FFu && shadow.x_q4 == 48 && shadow.y_q4 == 48 &&
                shadow.blur_q4 == 0);
        }
        {
            athena_css3_text_decoration_t solid, twice, dotted, dashed, wavy;
            DECOR_CHECK(athena_css3_decoration_at(&semantic, 0u, 0, &solid) == ATHENA_STATUS_SUCCESS &&
                decor_fragments(&solid, 0u) == 1u);
            DECOR_CHECK(athena_css3_decoration_at(&semantic, 2u, 0, &twice) == ATHENA_STATUS_SUCCESS &&
                decor_fragments(&twice, 0u) == 2u);
            DECOR_CHECK(athena_css3_decoration_at(&semantic, 3u, 0, &dotted) == ATHENA_STATUS_SUCCESS &&
                decor_fragments(&dotted, 1u) == 4u);
            DECOR_CHECK(athena_css3_decoration_at(&semantic, 4u, 0, &dashed) == ATHENA_STATUS_SUCCESS &&
                decor_fragments(&dashed, 2u) == 3u);
            DECOR_CHECK(athena_css3_decoration_at(&semantic, 5u, 0, &wavy) == ATHENA_STATUS_SUCCESS &&
                decor_fragments(&wavy, 0u) == 8u);
        }
    }
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        athena_css3_text_decoration_t decoration;
        athena_css3_text_emphasis_t mark;
        DECOR_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_TEXT_DECOR_3, 0u) ==
            ATHENA_STATUS_SUCCESS);
        DECOR_CHECK(athena_css3_decoration_at(&semantic, 0u, &extension, &decoration) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        DECOR_CHECK(athena_css3_decoration(&semantic, 8u, &extension, &decoration) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        DECOR_CHECK(athena_css3_emphasis_at(&semantic, 0u, &extension, &mark) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        DECOR_CHECK(athena_css3_emphasis(&semantic, 8u, &extension, &mark) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    {
        athena_package_section_t section;
        athena_css3_text_decoration_t original, malformed, query;
        athena_css3_text_emphasis_t mark_original, mark_malformed, mark_query;
        uint8_t* records;
        DECOR_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_TEXT_DECORATION_3, &section));
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&original, records, sizeof(original));
        malformed = original;
        malformed.style = 255u;
        memcpy(records, &malformed, sizeof(malformed));
        DECOR_CHECK(athena_css3_decoration_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        DECOR_CHECK(athena_css3_decoration_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_SUCCESS);
        DECOR_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_TEXT_EMPHASIS_3, &section));
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&mark_original, records, sizeof(mark_original));
        mark_malformed = mark_original;
        mark_malformed.position = 0u;
        memcpy(records, &mark_malformed, sizeof(mark_malformed));
        DECOR_CHECK(athena_css3_emphasis_at(&semantic, 0u, 0, &mark_query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &mark_original, sizeof(mark_original));
        DECOR_CHECK(athena_css3_emphasis_at(&semantic, 0u, 0, &mark_query) == ATHENA_STATUS_SUCCESS);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    DECOR_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    DECOR_CHECK(athena_test_render_allocate(&pixels, DECOR_PIXEL_BYTES, 64u));
    DECOR_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        DECOR_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    DECOR_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    DECOR_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    DECOR_CHECK(stats.command_count == 261u && stats.batch_count == 76u && stats.draw_call_count == 76u);
    DECOR_CHECK(athena_test_render_pixel(&target, 1u, 18u, 0x102030FFu));
    DECOR_CHECK(athena_test_render_pixel(&target, 1u, 9u, 0x102030FFu));
    DECOR_CHECK(athena_test_render_pixel(&target, 1u, 48u, 0x0000FFFFu));
    DECOR_CHECK(athena_test_render_pixel(&target, 15u, 50u, 0x0000FFFFu));
    DECOR_CHECK(athena_test_render_pixel(&target, 1u, 47u, 0xFF0000FFu));
    DECOR_CHECK(athena_test_render_pixel(&target, 3u, 47u, 0xFFFFFFFFu));
    DECOR_CHECK(athena_test_render_pixel(&target, 3u, 73u, 0x008000FFu));
    DECOR_CHECK(athena_test_render_pixel(&target, 5u, 73u, 0xFFFFFFFFu));
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        DECOR_CHECK(output != 0);
        DECOR_CHECK(fwrite(pixels.data, 1u, DECOR_PIXEL_BYTES, output) == DECOR_PIXEL_BYTES);
        DECOR_CHECK(fclose(output) == 0);
    }
    DECOR_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    DECOR_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS3 text decoration: lines, emphasis and shared shadows: success\n");
    return 0;
}
