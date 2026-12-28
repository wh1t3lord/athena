#include "../../support/render_test.h"

#define SHORTHAND_CHECK(expression) \
    if (!(expression)) { printf("CSS1 shorthand check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define SHORTHAND_PACKAGE_CAPACITY 32768u

typedef struct shorthand_case_t
{
    const char* id;
    uint32_t background;
    uint8_t has_image;
    uint16_t flags;
    int16_t x;
    int16_t y;
    uint16_t commands;
    float first_x;
    float first_y;
} shorthand_case_t;

static const shorthand_case_t cases[] = {
    {"root", 0u, 0u, 0x001Bu, 0, 0, 0u, 0.0f, 0.0f},
    {"shorthand-full", 0x123456FFu, 1u, 0x0007u, 1600, 1600, 1u, 639.0f, 479.0f},
    {"shorthand-none", 0u, 0u, 0x001Bu, 0, 0, 0u, 0.0f, 0.0f},
    {"shorthand-important", 0xABCDEFFFu, 1u, 0x0003u, 0, 0, 1u, 8.0f, 40.0f},
    {"shorthand-after", 0x123456FFu, 1u, 0x0007u, 800, 800, 1u, 319.5f, 239.5f},
    {"shorthand-color-only", 0x0A141EFFu, 0u, 0x001Bu, 0, 0, 0u, 0.0f, 0.0f},
    {"shorthand-repeat", 0u, 1u, 0x000Bu, 400, 1200, 65u, 7.75f, 99.25f},
    {"shorthand-invalid", 0u, 0u, 0x001Bu, 0, 0, 0u, 0.0f, 0.0f}
};

static uint16_t shorthand_index(const athena_semantic_image_t* image, const char* id)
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

static uint16_t shorthand_box(const athena_paint_frame_t* frame, uint16_t node)
{
    uint16_t index;
    for (index = 0u; index < frame->layout.boxes.count; ++index)
    {
        athena_layout_box_t box;
        if (athena_layout_box(&frame->layout, index, &box) && box.node_index == node)
            return index;
    }
    return ATHENA_INVALID_ID16;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[SHORTHAND_PACKAGE_CAPACITY];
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
    SHORTHAND_CHECK(athena_feature_set_contains(&features, ATHENA_FEATURE_CSS_1_BACKGROUND) != 0u);
    SHORTHAND_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    SHORTHAND_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    config.runtime_flags = ATHENA_RENDER_RUNTIME_BMP;
    SHORTHAND_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    SHORTHAND_CHECK(athena_test_render_allocate(&pixels, ATHENA_TEST_RENDER_PIXEL_BYTES, 64u));
    SHORTHAND_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        ATHENA_TEST_RENDER_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    SHORTHAND_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    SHORTHAND_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    if (stats.command_count != 72u || stats.batch_count != 8u || stats.draw_call_count != 8u)
    {
        printf("CSS1 shorthand stats: %u commands, %u batches, %u draw calls\n",
            (unsigned int)stats.command_count, (unsigned int)stats.batch_count,
            (unsigned int)stats.draw_call_count);
        return 1;
    }
    for (index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index)
    {
        athena_css1_background_t background;
        athena_css1_color_t color;
        athena_layout_box_t box;
        const uint16_t node = shorthand_index(&semantic, cases[index].id);
        const uint16_t box_index = shorthand_box(&frame, node);
        uint16_t command_index;
        uint16_t count = 0u;
        SHORTHAND_CHECK(node != ATHENA_INVALID_ID16 && box_index != ATHENA_INVALID_ID16);
        SHORTHAND_CHECK(athena_layout_box(&frame.layout, box_index, &box) != 0u);
        SHORTHAND_CHECK(athena_css1_background(&semantic, node, &background) == ATHENA_STATUS_SUCCESS);
        SHORTHAND_CHECK(athena_css1_color(&semantic, node, &color) == ATHENA_STATUS_SUCCESS);
        SHORTHAND_CHECK(background.node_index == node && background.reserved == 0u &&
            background.flags == cases[index].flags && background.position_x_q4 == cases[index].x &&
            background.position_y_q4 == cases[index].y &&
            (background.image_id != ATHENA_INVALID_ID16) == cases[index].has_image);
        SHORTHAND_CHECK(color.background == cases[index].background && box.background == cases[index].background);
        for (command_index = 0u; command_index < frame.commands.count; ++command_index)
        {
            athena_paint_command_t command;
            SHORTHAND_CHECK(athena_paint_command(&frame, command_index, &command) != 0u);
            if (command.box_index != box_index || command.kind != ATHENA_PAINT_IMAGE) continue;
            if (count == 0u && (command.x != cases[index].first_x || command.y != cases[index].first_y))
            {
                printf("%s: first tile %f/%f instead of %f/%f\n", cases[index].id,
                    command.x, command.y, cases[index].first_x, cases[index].first_y);
                return 1;
            }
            ++count;
            SHORTHAND_CHECK(command.width == 1.0f && command.height == 1.0f &&
                command.clip_index != ATHENA_INVALID_ID16);
        }
        if (count != cases[index].commands)
        {
            printf("%s: %u commands instead of %u\n", cases[index].id,
                (unsigned int)count, (unsigned int)cases[index].commands);
            return 1;
        }
        if (cases[index].has_image != 0u)
        {
            if ((background.flags & ATHENA_CSS1_BACKGROUND_ATTACHMENT_FIXED) != 0u)
            {
                SHORTHAND_CHECK(athena_test_render_pixel(&target,
                    (uint16_t)cases[index].first_x, (uint16_t)cases[index].first_y, 0xFFFFFFFFu));
            }
            else if ((background.flags & (ATHENA_CSS1_BACKGROUND_REPEAT_X |
                ATHENA_CSS1_BACKGROUND_REPEAT_Y)) != 0u)
            {
                SHORTHAND_CHECK(athena_test_render_pixel(&target,
                    (uint16_t)(cases[index].first_x + 1.0f), (uint16_t)cases[index].first_y,
                    0x40C080FFu));
            }
            else
            {
                SHORTHAND_CHECK(athena_test_render_pixel(&target,
                    (uint16_t)cases[index].first_x, (uint16_t)cases[index].first_y, 0x40C080FFu));
            }
        }
    }
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        SHORTHAND_CHECK(output != 0);
        SHORTHAND_CHECK(fwrite(pixels.data, 1u, ATHENA_TEST_RENDER_PIXEL_BYTES, output) ==
            ATHENA_TEST_RENDER_PIXEL_BYTES);
        SHORTHAND_CHECK(fclose(output) == 0);
    }
    session = athena_config_create();
    SHORTHAND_CHECK(athena_config_set_feature(&session, ATHENA_FEATURE_CSS_1_BACKGROUND, 0u) ==
        ATHENA_STATUS_SUCCESS);
    SHORTHAND_CHECK(athena_semantic_open_config(&package, &session, &semantic) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE && semantic.struct_size == 0u);
    SHORTHAND_CHECK(athena_config_set_feature(&session, ATHENA_FEATURE_CSS_1_BACKGROUND, 1u) ==
        ATHENA_STATUS_SUCCESS);
    SHORTHAND_CHECK(athena_semantic_open_config(&package, &session, &semantic) == ATHENA_STATUS_SUCCESS);
    SHORTHAND_CHECK(athena_config_set_feature(&session, ATHENA_FEATURE_CSS_1_COLOR, 0u) ==
        ATHENA_STATUS_SUCCESS);
    SHORTHAND_CHECK(athena_semantic_open_config(&package, &session, &semantic) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE && semantic.struct_size == 0u);
    SHORTHAND_CHECK(athena_config_set_feature(&session, ATHENA_FEATURE_CSS_1_COLOR, 1u) ==
        ATHENA_STATUS_SUCCESS);
    SHORTHAND_CHECK(athena_semantic_open_config(&package, &session, &semantic) == ATHENA_STATUS_SUCCESS);
    SHORTHAND_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    SHORTHAND_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS1 shorthand: 8 records, reset/important/after behavior and 72 commands: success\n");
    return 0;
}
