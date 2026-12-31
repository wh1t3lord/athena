#include "../../support/render_test.h"

#define UP_INLINE_CHECK(expression) \
    if (!(expression)) { printf("CSS3 inline upstream check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define UP_INLINE_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

typedef struct up_inline_image_t
{
    ATHENA_ALIGNAS(64) uint8_t bytes[32768];
    ATHENA_ALIGNAS(64) uint8_t storage[64];
    athena_package_t package;
    athena_semantic_image_t semantic;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_render_context_t context;
    athena_render_target_t target;
    athena_test_render_buffer_t pixels;
} up_inline_image_t;

static uint16_t up_inline_tag(const athena_semantic_image_t* semantic, const char* tag)
{
    const athena_text_view_t wanted = athena_text_view_make(tag, (uint32_t)strlen(tag));
    for (uint16_t index = 0u; index < semantic->nodes.count; ++index)
    {
        athena_dom_node_t node;
        athena_text_view_t name;
        if (!athena_dom_node(semantic, index, &node) ||
            (node.flags & ATHENA_DOM_NODE_KIND_MASK) != ATHENA_DOM_NODE_ELEMENT ||
            !athena_semantic_string(semantic, node.name_id, &name)) continue;
        if (athena_text_view_equal(name, wanted)) return index;
    }
    return ATHENA_INVALID_ID16;
}

static int up_inline_load(up_inline_image_t* image, const char* path)
{
    athena_package_section_t section;
    athena_render_config_t config;
    athena_render_stats_t stats;
    uint16_t index;
    memset(image, 0, sizeof(*image));
    UP_INLINE_CHECK(athena_test_render_open(path, image->bytes, (uint32_t)sizeof(image->bytes),
        &image->package, &image->frame, &image->io) == ATHENA_STATUS_SUCCESS);
    UP_INLINE_CHECK(image->package.read_calls == 2u && image->io.read_calls == 2u);
    UP_INLINE_CHECK(athena_semantic_open(&image->package, &image->semantic) == ATHENA_STATUS_SUCCESS);
    UP_INLINE_CHECK(athena_package_section_find(&image->package.header, image->package.payload,
        ATHENA_PACKAGE_SECTION_INLINE_3, &section));
    UP_INLINE_CHECK(section.count != 0u && section.stride == 16u);
    for (index = 0u; index < section.count; ++index)
    {
        athena_css3_inline_t record;
        UP_INLINE_CHECK(athena_css3_inline_at(&image->semantic, index, 0, &record) ==
            ATHENA_STATUS_SUCCESS);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    UP_INLINE_CHECK(athena_render_init(&image->context, image->storage,
        (uint32_t)sizeof(image->storage), &config) == ATHENA_STATUS_SUCCESS);
    UP_INLINE_CHECK(athena_test_render_allocate(&image->pixels, UP_INLINE_PIXEL_BYTES, 64u));
    UP_INLINE_CHECK(athena_render_target_init(&image->target, 640u, 480u, image->pixels.data,
        UP_INLINE_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    UP_INLINE_CHECK(athena_render_draw(&image->context, &image->frame, &image->target, &stats) ==
        ATHENA_STATUS_SUCCESS && stats.command_count != 0u);
    UP_INLINE_CHECK(athena_render_readback(&image->context, &image->target) == ATHENA_STATUS_SUCCESS);
    return 0;
}

static int up_inline_write(const char* path, const athena_test_render_buffer_t* pixels)
{
    FILE* output = fopen(path, "wb");
    UP_INLINE_CHECK(output != 0);
    UP_INLINE_CHECK(fwrite(pixels->data, 1u, UP_INLINE_PIXEL_BYTES, output) == UP_INLINE_PIXEL_BYTES);
    UP_INLINE_CHECK(fclose(output) == 0);
    return 0;
}

int main(int argc, char** argv)
{
    up_inline_image_t baseline, baseline_ref, breaks, breaks_ref;
    if (argc != 5 && argc != 9) return 1;
    if (up_inline_load(&baseline, argv[1]) != 0 || up_inline_load(&baseline_ref, argv[2]) != 0 ||
        up_inline_load(&breaks, argv[3]) != 0 || up_inline_load(&breaks_ref, argv[4]) != 0) return 1;
    {
        athena_css3_inline_t record;
        const uint16_t span = up_inline_tag(&baseline.semantic, "span");
        const uint16_t br = up_inline_tag(&breaks.semantic, "br");
        UP_INLINE_CHECK(span != ATHENA_INVALID_ID16 && br != ATHENA_INVALID_ID16);
        UP_INLINE_CHECK(athena_css3_inline(&baseline.semantic, span, 0, &record) == ATHENA_STATUS_SUCCESS &&
            (record.flags & ATHENA_CSS3_BASELINE_SOURCE_MASK) == ATHENA_CSS3_BASELINE_SOURCE_FIRST);
        UP_INLINE_CHECK(athena_css3_inline(&breaks.semantic, br, 0, &record) == ATHENA_STATUS_SUCCESS &&
            record.line_height_number_q8 == 1280u &&
            (record.flags & ATHENA_CSS3_LINE_HEIGHT_KIND_MASK) == ATHENA_CSS3_LINE_HEIGHT_NUMBER);
    }
    UP_INLINE_CHECK(memcmp(baseline.pixels.data, baseline_ref.pixels.data, UP_INLINE_PIXEL_BYTES) == 0);
    UP_INLINE_CHECK(memcmp(breaks.pixels.data, breaks_ref.pixels.data, UP_INLINE_PIXEL_BYTES) == 0);
    if (argc == 9 && (up_inline_write(argv[5], &baseline.pixels) != 0 ||
        up_inline_write(argv[6], &baseline_ref.pixels) != 0 ||
        up_inline_write(argv[7], &breaks.pixels) != 0 ||
        up_inline_write(argv[8], &breaks_ref.pixels) != 0)) return 1;
    UP_INLINE_CHECK(athena_render_target_release(&baseline.context, &baseline.target) == ATHENA_STATUS_SUCCESS);
    UP_INLINE_CHECK(athena_render_target_release(&baseline_ref.context, &baseline_ref.target) == ATHENA_STATUS_SUCCESS);
    UP_INLINE_CHECK(athena_render_target_release(&breaks.context, &breaks.target) == ATHENA_STATUS_SUCCESS);
    UP_INLINE_CHECK(athena_render_target_release(&breaks_ref.context, &breaks_ref.target) == ATHENA_STATUS_SUCCESS);
    UP_INLINE_CHECK(athena_render_release(&baseline.context) == ATHENA_STATUS_SUCCESS);
    UP_INLINE_CHECK(athena_render_release(&baseline_ref.context) == ATHENA_STATUS_SUCCESS);
    UP_INLINE_CHECK(athena_render_release(&breaks.context) == ATHENA_STATUS_SUCCESS);
    UP_INLINE_CHECK(athena_render_release(&breaks_ref.context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&baseline.pixels);
    athena_test_render_free(&baseline_ref.pixels);
    athena_test_render_free(&breaks.pixels);
    athena_test_render_free(&breaks_ref.pixels);
    printf("CSS3 inline upstream: baseline and br line-height, two exact RGBA pairs: success\n");
    return 0;
}
