#include "../../support/render_test.h"
#include <stdio.h>

#define PIXEL_CHECK(expression) \
    if (!(expression)) { printf("CSS3 fragmentation pixel check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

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
    if (argc != 3) return 1;
    PIXEL_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    PIXEL_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    PIXEL_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    {
        athena_package_section_t section;
        athena_css3_fragmentation_t style;
        athena_css3_inline_fragment_t fragment;
        athena_css3_inline_fragment_t lookup;
        PIXEL_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_FRAGMENTATION_3, &section));
        PIXEL_CHECK(section.count == 9u && section.stride == 12u);
        PIXEL_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_INLINE_FRAGMENTS_3, &section));
        PIXEL_CHECK(section.count == 4u && section.stride == 16u);
        PIXEL_CHECK(athena_css3_fragmentation_at(&semantic, 4u, 0, &style) == ATHENA_STATUS_SUCCESS &&
            style.decoration_break == ATHENA_CSS3_DECORATION_CLONE);
        PIXEL_CHECK(athena_css3_fragmentation_at(&semantic, 7u, 0, &style) == ATHENA_STATUS_SUCCESS &&
            style.decoration_break == ATHENA_CSS3_DECORATION_SLICE);
        PIXEL_CHECK(athena_css3_inline_fragment_at(&semantic, 1u, 0, &fragment) ==
            ATHENA_STATUS_SUCCESS && fragment.fragment_index == 1u &&
            (fragment.flags & ATHENA_CSS3_FRAGMENT_LAST) != 0u &&
            (fragment.flags & ATHENA_CSS3_FRAGMENT_FULL_EM_ADVANCE) != 0u);
        PIXEL_CHECK(athena_css3_inline_fragment(&semantic, fragment.node_index, 1u, 0, &lookup) ==
            ATHENA_STATUS_SUCCESS && lookup.first_glyph == fragment.first_glyph &&
            lookup.glyph_count == fragment.glyph_count);
        PIXEL_CHECK(athena_css3_inline_fragment_at(&semantic, 2u, 0, &fragment) ==
            ATHENA_STATUS_SUCCESS && (fragment.flags & ATHENA_CSS3_FRAGMENT_FIRST) != 0u &&
            (fragment.flags & ATHENA_CSS3_FRAGMENT_LAST) == 0u);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    PIXEL_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    PIXEL_CHECK(athena_test_render_allocate(&pixels, PIXEL_BYTES, 64u));
    PIXEL_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    PIXEL_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    PIXEL_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    {
        FILE* output = fopen(argv[2], "wb");
        PIXEL_CHECK(output != 0);
        PIXEL_CHECK(fwrite(pixels.data, 1u, PIXEL_BYTES, output) == PIXEL_BYTES);
        PIXEL_CHECK(fclose(output) == 0);
    }
    PIXEL_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    PIXEL_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS3 fragmentation pixel: linear records, two reads and RGBA output: success\n");
    return 0;
}
