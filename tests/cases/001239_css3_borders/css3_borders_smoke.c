#include "../../support/render_test.h"

#define BORDER_CHECK(expression) \
    if (!(expression)) { printf("CSS3 borders check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define BORDER_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

ATHENA_STATIC_ASSERT(sizeof(athena_css3_border_radius_t) == 64u, "Border radius stride changed");
ATHENA_STATIC_ASSERT(sizeof(athena_css3_box_shadow_t) == 28u, "Box shadow stride changed");

static uint32_t border_pixel(const athena_test_render_buffer_t* pixels, uint16_t x, uint16_t y)
{
    const uint8_t* data = pixels->data + (size_t)y * ATHENA_TEST_RENDER_STRIDE + (size_t)x * 4u;
    return ((uint32_t)data[0] << 24u) | ((uint32_t)data[1] << 16u) |
        ((uint32_t)data[2] << 8u) | data[3];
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
    BORDER_CHECK(athena_feature_set_contains_extension(&compiled, ATHENA_FEATURE_BORDER_3));
    {
        const athena_status_t open_status = athena_test_render_open(argv[1], bytes,
            (uint32_t)sizeof(bytes), &package, &frame, &io);
        if (open_status != ATHENA_STATUS_SUCCESS)
        {
            printf("CSS3 borders open failed: %d\n", (int)open_status);
            return 1;
        }
    }
    BORDER_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    BORDER_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    {
        athena_package_section_t radii, shadows;
        BORDER_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_BORDER_RADIUS_3, &radii));
        BORDER_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_BOX_SHADOW_3, &shadows));
        BORDER_CHECK(radii.count == 6u && radii.stride == 64u && shadows.count == 6u && shadows.stride == 28u);
        for (uint16_t index = 0u; index < radii.count; ++index)
        {
            athena_css3_border_radius_t radius;
            BORDER_CHECK(athena_css3_border_radius_at(&semantic, index, 0, &radius) == ATHENA_STATUS_SUCCESS);
            BORDER_CHECK(athena_css3_border_radius(&semantic, radius.node_index, 0, &radius) == ATHENA_STATUS_SUCCESS);
            if (index == 0u)
            {
                BORDER_CHECK(radius.horizontal[0] == 12.0f && radius.vertical[0] == 12.0f &&
                    radius.border_width_q4[0] == 64u && radius.border_colors[0] == 0x102030FFu);
            }
            else if (index == 1u)
            {
                BORDER_CHECK(radius.horizontal[0] == 4.0f && radius.vertical[0] == 4.0f);
            }
            else if (index == 2u)
            {
                BORDER_CHECK((radius.flags & ATHENA_CSS3_BORDER_RADIUS_ELLIPTICAL) != 0u &&
                    radius.horizontal[2] == 24.0f && radius.vertical[3] == 24.0f);
            }
            else if (index == 3u)
            {
                BORDER_CHECK((radius.flags & ATHENA_CSS3_BORDER_RADIUS_PERCENT) != 0u &&
                    radius.horizontal[0] == 40.0f && radius.vertical[0] == 20.0f);
            }
            else if (index == 4u)
            {
                BORDER_CHECK(radius.horizontal[0] == 10.0f && radius.vertical[0] == 12.0f &&
                    radius.horizontal[3] == 25.0f && radius.vertical[3] == 6.0f);
            }
            else
            {
                BORDER_CHECK(radius.horizontal[0] == 10.0f && radius.vertical[0] == 10.0f);
            }
        }
        for (uint16_t index = 0u; index < shadows.count; ++index)
        {
            athena_css3_box_shadow_t shadow;
            athena_package_section_view_t layers;
            BORDER_CHECK(athena_css3_box_shadow_at(&semantic, index, 0, &shadow) == ATHENA_STATUS_SUCCESS);
            BORDER_CHECK(athena_css3_box_shadow_layers(&semantic, shadow.node_index, 0, &layers) ==
                ATHENA_STATUS_SUCCESS);
            BORDER_CHECK(layers.count != 0u && layers.stride == 28u);
            if (index == 3u)
            {
                BORDER_CHECK((shadow.flags & ATHENA_CSS3_BOX_SHADOW_INSET) != 0u && shadow.blur == 4.0f);
            }
            else if (index == 4u)
            {
                BORDER_CHECK(shadow.offset_x == -4.0f && shadow.offset_y == -5.0f &&
                    (shadow.flags & ATHENA_CSS3_BOX_SHADOW_CURRENT_COLOR) != 0u &&
                    shadow.rgba == 0x202020FFu);
            }
        }
    }
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        athena_css3_border_radius_t radius;
        athena_css3_box_shadow_t shadow;
        athena_package_section_view_t layers;
        BORDER_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_BORDER_3, 0u) ==
            ATHENA_STATUS_SUCCESS);
        BORDER_CHECK(athena_css3_border_radius_at(&semantic, 0u, &extension, &radius) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        BORDER_CHECK(athena_css3_border_radius(&semantic, 0u, &extension, &radius) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        BORDER_CHECK(athena_css3_box_shadow_at(&semantic, 0u, &extension, &shadow) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        BORDER_CHECK(athena_css3_box_shadow_layers(&semantic, 0u, &extension, &layers) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    {
        athena_package_section_t section;
        athena_css3_border_radius_t radius, original, query;
        uint8_t* records;
        BORDER_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_BORDER_RADIUS_3, &section));
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&original, records, sizeof(original));
        radius = original;
        radius.horizontal[0] = -1.0f;
        memcpy(records, &radius, sizeof(radius));
        BORDER_CHECK(athena_css3_border_radius_at(&semantic, 0u, 0, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        BORDER_CHECK(athena_css3_border_radius_at(&semantic, 0u, 0, &query) == ATHENA_STATUS_SUCCESS);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    BORDER_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    BORDER_CHECK(athena_test_render_allocate(&pixels, BORDER_PIXEL_BYTES, 64u));
    BORDER_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        BORDER_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    BORDER_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    BORDER_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    BORDER_CHECK(stats.command_count == 12u && stats.batch_count == 10u && stats.draw_call_count == 10u);
    BORDER_CHECK(border_pixel(&pixels, 0u, 0u) == 0xFFFFFFFFu);
    BORDER_CHECK(border_pixel(&pixels, 2u, 20u) == 0x102030FFu);
    BORDER_CHECK(border_pixel(&pixels, 40u, 20u) == 0xC0C0C0FFu);
    BORDER_CHECK(border_pixel(&pixels, 90u, 30u) == 0x808081FFu);
    BORDER_CHECK(border_pixel(&pixels, 2u, 76u) == 0xFF0000FFu);
    BORDER_CHECK(border_pixel(&pixels, 50u, 106u) == 0x008000FFu);
    BORDER_CHECK(border_pixel(&pixels, 40u, 160u) == 0x0000FFFFu);
    BORDER_CHECK(border_pixel(&pixels, 0u, 156u) == 0xFF7F7FFFu);
    BORDER_CHECK(border_pixel(&pixels, 20u, 250u) == 0x111111FFu);
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        BORDER_CHECK(output != 0);
        BORDER_CHECK(fwrite(pixels.data, 1u, BORDER_PIXEL_BYTES, output) == BORDER_PIXEL_BYTES);
        BORDER_CHECK(fclose(output) == 0);
    }
    BORDER_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    BORDER_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS3 borders: rounded corners, solid borders and layered shadows: success\n");
    return 0;
}
