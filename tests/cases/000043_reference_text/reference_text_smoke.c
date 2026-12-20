#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "../../support/render_test.h"

#define ATHENA_TEST_CHECK(expression) if (!(expression)) { \
    printf("reference text check failed at line %d\n", __LINE__); return 1; \
    } else ((void)0)

static int glyph_matches(const athena_render_target_t* target,
    const athena_layout_glyph_t* glyph, const uint8_t* rows, uint32_t color)
{
    uint16_t set_pixels = 0u;
    ATHENA_TEST_CHECK(glyph->x == (float)(uint16_t)glyph->x &&
        glyph->y == (float)(uint16_t)glyph->y);
    for (uint16_t row = 0u; row < 7u; ++row)
    {
        for (uint16_t column = 0u; column < 5u; ++column)
        {
            const uint8_t set = (rows[row] & (uint8_t)(1u << (4u - column))) != 0u;
            for (uint16_t dy = 0u; dy < 2u; ++dy)
            {
                for (uint16_t dx = 0u; dx < 2u; ++dx)
                {
                    const uint16_t x = (uint16_t)((uint16_t)glyph->x + column * 2u + dx);
                    const uint16_t y = (uint16_t)((uint16_t)glyph->y + row * 2u + dy);
                    ATHENA_TEST_CHECK(athena_test_render_pixel(target, x, y,
                        set ? color : 0xFFFFFFFFu));
                    set_pixels = (uint16_t)(set_pixels + set);
                }
            }
        }
    }
    return set_pixels != 0u;
}

int main(int argc, char** argv)
{
    static const uint32_t expected_codepoints[9] =
        {65u, 32u, 97u, 32u, 46u, 32u, 63u, 32u, 937u};
    static const uint8_t upper_a[7] =
        {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11};
    static const uint8_t lower_a[7] =
        {0x00, 0x00, 0x0E, 0x01, 0x0F, 0x11, 0x0F};
    static const uint8_t dot[7] =
        {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C};
    static const uint8_t fallback[7] =
        {0x1F, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1F};
    ATHENA_ALIGNAS(64) uint8_t bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    ATHENA_ALIGNAS(64) uint8_t storage[64];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_render_config_t config = athena_render_config_create();
    athena_render_context_t context;
    athena_render_target_t target;
    athena_render_stats_t stats;
    athena_test_render_buffer_t pixels = {0, 0};
    uint32_t context_bytes = 0u;
    uint16_t context_alignment = 0u;
    if (argc != 2) return 1;
    ATHENA_TEST_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(frame.commands.count == 9u && frame.batches.count == 1u &&
        frame.layout.glyphs.count == 9u);
    config.clear_color = 0xFFFFFFFFu;
    config.runtime_flags = 0u;
    ATHENA_TEST_CHECK(athena_render_context_layout(&config, &context_bytes,
        &context_alignment) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage),
        &config) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(athena_test_render_allocate(&pixels,
        ATHENA_TEST_RENDER_PIXEL_BYTES, 64u));
    ATHENA_TEST_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        ATHENA_TEST_RENDER_PIXEL_BYTES, 0u) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(athena_render_draw(&context, &frame, &target, &stats) ==
        ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(stats.batch_count == 1u && stats.command_count == 9u &&
        stats.draw_call_count == 1u);
    for (uint16_t index = 0u; index < 9u; ++index)
    {
        athena_paint_command_t command;
        athena_package_section_view_t glyphs;
        athena_layout_glyph_t glyph;
        ATHENA_TEST_CHECK(athena_paint_command(&frame, index, &command) &&
            command.kind == ATHENA_PAINT_TEXT && command.color == 0x204080FFu);
        ATHENA_TEST_CHECK(athena_paint_glyphs(&frame, index, &glyphs) ==
            ATHENA_STATUS_SUCCESS && glyphs.count == 1u);
        memcpy(&glyph, glyphs.data, sizeof(glyph));
        ATHENA_TEST_CHECK(glyph.codepoint == expected_codepoints[index] &&
            glyph.x == (float)(8u + index * 8u) && glyph.y == 24.0f);
        if (glyph.codepoint == 32u)
        {
            continue;
        }
        if (index == 0u)
        {
            ATHENA_TEST_CHECK(glyph_matches(&target, &glyph, upper_a, command.color));
        }
        else if (index == 2u)
        {
            ATHENA_TEST_CHECK(glyph_matches(&target, &glyph, lower_a, command.color));
        }
        else if (index == 4u)
        {
            ATHENA_TEST_CHECK(glyph_matches(&target, &glyph, dot, command.color));
        }
        else
        {
            ATHENA_TEST_CHECK(glyph_matches(&target, &glyph, fallback, command.color));
        }
    }
    ATHENA_TEST_CHECK(athena_test_render_pixel(&target, 0u, 0u, 0xFFFFFFFFu));
    printf("reference text FNV-1a: 0x%08X\n", athena_test_render_hash(&target));
    ATHENA_TEST_CHECK(athena_test_render_hash(&target) == 0x262F6B85u);
    ATHENA_TEST_CHECK(athena_render_target_release(&context, &target) ==
        ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("athena reference text smoke: success\n");
    return 0;
}
