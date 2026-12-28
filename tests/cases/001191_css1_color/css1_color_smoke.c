#include "../../support/render_test.h"

#define COLOR_CHECK(expression) \
    if (!(expression)) { printf("CSS1 color check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

typedef struct color_case_t
{
    const char* id;
    uint32_t color;
    uint32_t background;
} color_case_t;

static const color_case_t cases[] = {
    {"root", 0x000000FFu, 0u},
    {"parent-color", 0x123456FFu, 0u}, {"color-inherit", 0x123456FFu, 0u},
    {"color-inherit-explicit", 0x123456FFu, 0u},
    {"parent-background", 0x000000FFu, 0xABCDEFFFu},
    {"background-initial", 0x000000FFu, 0u},
    {"background-inherit", 0x000000FFu, 0xABCDEFFFu},
    {"named-aqua", 0x00FFFFFFu, 0x00FFFFFFu}, {"named-black", 0x000000FFu, 0x000000FFu},
    {"named-blue", 0x0000FFFFu, 0x0000FFFFu}, {"named-fuchsia", 0xFF00FFFFu, 0xFF00FFFFu},
    {"named-gray", 0x808080FFu, 0x808080FFu}, {"named-green", 0x008000FFu, 0x008000FFu},
    {"named-lime", 0x00FF00FFu, 0x00FF00FFu}, {"named-maroon", 0x800000FFu, 0x800000FFu},
    {"named-navy", 0x000080FFu, 0x000080FFu}, {"named-olive", 0x808000FFu, 0x808000FFu},
    {"named-purple", 0x800080FFu, 0x800080FFu}, {"named-red", 0xFF0000FFu, 0xFF0000FFu},
    {"named-silver", 0xC0C0C0FFu, 0xC0C0C0FFu}, {"named-teal", 0x008080FFu, 0x008080FFu},
    {"named-white", 0xFFFFFFFFu, 0xFFFFFFFFu}, {"named-yellow", 0xFFFF00FFu, 0xFFFF00FFu},
    {"hex-color", 0x11AA22FFu, 0u}, {"hex-background", 0x000000FFu, 0xA0B1C2FFu},
    {"rgb-int", 0x010203FFu, 0u}, {"rgb-percent", 0xFF8000FFu, 0u},
    {"rgb-clamp-int", 0x000000FFu, 0xFF0005FFu},
    {"rgb-clamp-percent", 0x000000FFu, 0xFF0080FFu}, {"rgb-space", 0x0A141EFFu, 0u},
    {"invalid-color", 0xFF0000FFu, 0u}, {"invalid-background", 0x000000FFu, 0x0000FFFFu},
    {"color-transparent", 0xFF0000FFu, 0u}, {"background-transparent", 0x000000FFu, 0u},
    {"color-hex-invalid", 0xFF0000FFu, 0u}, {"color-number-invalid", 0x0000FFFFu, 0u}
};

static uint16_t color_index(const athena_semantic_image_t* image, const char* id)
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

static int color_box(const athena_paint_frame_t* frame, uint16_t node,
    uint32_t color, uint32_t background, const athena_render_target_t* target,
    uint8_t pixels)
{
    uint16_t index;
    for (index = 0u; index < frame->layout.boxes.count; ++index)
    {
        athena_layout_box_t box;
        COLOR_CHECK(athena_layout_box(&frame->layout, index, &box) != 0u);
        if (box.node_index != node) continue;
        COLOR_CHECK(box.color == color && box.background == background);
        if (pixels != 0u && (background & 255u) == 255u)
        {
            const uint16_t x = (uint16_t)(box.x + box.width * 0.5f);
            const uint16_t y = (uint16_t)(box.y + box.height * 0.5f);
            COLOR_CHECK(athena_test_render_pixel(target, x, y, background));
        }
        return 0;
    }
    return 1;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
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
    uint16_t index;
    if (argc < 2 || argc > 3) return 1;
    COLOR_CHECK(athena_feature_set_contains(&features, ATHENA_FEATURE_CSS_1_COLOR) != 0u);
    COLOR_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    COLOR_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    COLOR_CHECK(athena_css1_color(&semantic, 0u, 0) == ATHENA_STATUS_INVALID_ARGUMENT);
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    config.runtime_flags = 0u;
    COLOR_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    COLOR_CHECK(athena_test_render_allocate(&pixels, ATHENA_TEST_RENDER_PIXEL_BYTES, 64u));
    COLOR_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        ATHENA_TEST_RENDER_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    COLOR_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    COLOR_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    for (index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index)
    {
        athena_css1_color_t color;
        const uint16_t node = color_index(&semantic, cases[index].id);
        COLOR_CHECK(node != ATHENA_INVALID_ID16);
        COLOR_CHECK(athena_css1_color(&semantic, node, &color) == ATHENA_STATUS_SUCCESS);
        if (color.node_index != node || color.reserved != 0u ||
            color.color != cases[index].color || color.background != cases[index].background)
        {
            printf("%s: color 0x%08X/0x%08X, background 0x%08X/0x%08X\n", cases[index].id,
                (unsigned int)color.color, (unsigned int)cases[index].color,
                (unsigned int)color.background, (unsigned int)cases[index].background);
            return 1;
        }
        COLOR_CHECK(color_box(&frame, node, cases[index].color, cases[index].background,
            &target, (uint8_t)(strncmp(cases[index].id, "named-", 6u) == 0 ||
                strcmp(cases[index].id, "hex-background") == 0 ||
                strncmp(cases[index].id, "rgb-clamp-", 10u) == 0)) == 0);
    }
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        COLOR_CHECK(output != 0);
        COLOR_CHECK(fwrite(pixels.data, 1u, ATHENA_TEST_RENDER_PIXEL_BYTES, output) ==
            ATHENA_TEST_RENDER_PIXEL_BYTES);
        COLOR_CHECK(fclose(output) == 0);
    }
    session = athena_config_create();
    COLOR_CHECK(athena_config_set_feature(&session, ATHENA_FEATURE_CSS_1_COLOR, 0u) ==
        ATHENA_STATUS_SUCCESS);
    COLOR_CHECK(athena_semantic_open_config(&package, &session, &semantic) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE && semantic.struct_size == 0u);
    COLOR_CHECK(athena_config_set_feature(&session, ATHENA_FEATURE_CSS_1_COLOR, 1u) ==
        ATHENA_STATUS_SUCCESS);
    COLOR_CHECK(athena_semantic_open_config(&package, &session, &semantic) == ATHENA_STATUS_SUCCESS);
    COLOR_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    COLOR_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS1 color: 36 pairs, named/RGB colors, layout pixels, two reads and switches: success\n");
    return 0;
}
