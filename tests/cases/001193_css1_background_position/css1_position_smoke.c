#include "../../support/render_test.h"

#define POSITION_CHECK(expression) \
    if (!(expression)) { printf("CSS1 position check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define POSITION_PACKAGE_CAPACITY 131072u

typedef struct position_case_t
{
    const char* id;
    uint8_t has_image;
    int16_t x;
    int16_t y;
    uint16_t flags;
    uint16_t commands;
    float first_x;
    float first_y;
} position_case_t;

static const position_case_t cases[] = {
    {"root", 0u, 0, 0, 0x001Bu, 0u, 0.0f, 0.0f},
    {"position-default", 1u, 0, 0, 0x0003u, 1u, 8.0f, 8.0f},
    {"position-center", 1u, 800, 800, 0x0003u, 1u, 39.5f, 31.5f},
    {"position-percent", 1u, 400, 1200, 0x0003u, 1u, 23.75f, 51.25f},
    {"position-length", 1u, 160, 80, 0x0000u, 1u, 18.0f, 61.0f},
    {"position-right-bottom", 1u, 1600, 1600, 0x0003u, 1u, 71.0f, 87.0f},
    {"position-order", 1u, 0, 1600, 0x0003u, 1u, 8.0f, 103.0f},
    {"position-single-left", 1u, 0, 800, 0x0003u, 1u, 8.0f, 111.5f},
    {"position-single-top", 1u, 800, 0, 0x0003u, 1u, 39.5f, 120.0f},
    {"position-repeat-offset", 1u, 160, 80, 0x0018u, 1024u, 8.0f, 136.0f},
    {"position-repeat-negative", 1u, -48, -32, 0x0018u, 1206u, 5.0f, 150.0f},
    {"position-relative-units", 1u, 160, 160, 0x0000u, 1u, 18.0f, 178.0f},
    {"position-physical", 1u, 256, 21, 0x0000u, 1u, 24.0f, 185.3125f},
    {"attachment-fixed", 1u, 800, 800, 0x0007u, 1u, 319.5f, 239.5f},
    {"position-invalid", 1u, 0, 0, 0x0003u, 1u, 8.0f, 216.0f}
};

static uint16_t position_index(const athena_semantic_image_t* image, const char* id)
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

static uint16_t position_box(const athena_paint_frame_t* frame, uint16_t node)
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
    ATHENA_ALIGNAS(64) uint8_t bytes[POSITION_PACKAGE_CAPACITY];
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
    POSITION_CHECK(athena_feature_set_contains(&features, ATHENA_FEATURE_CSS_1_BACKGROUND) != 0u);
    POSITION_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    POSITION_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    config.runtime_flags = ATHENA_RENDER_RUNTIME_BMP;
    POSITION_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    POSITION_CHECK(athena_test_render_allocate(&pixels, ATHENA_TEST_RENDER_PIXEL_BYTES, 64u));
    POSITION_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        ATHENA_TEST_RENDER_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    POSITION_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    POSITION_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    POSITION_CHECK(stats.command_count == 2242u && stats.batch_count == 14u &&
        stats.draw_call_count == 14u);
    for (index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index)
    {
        athena_css1_background_t background;
        athena_layout_box_t box;
        const uint16_t node = position_index(&semantic, cases[index].id);
        const uint16_t box_index = position_box(&frame, node);
        uint16_t command_index;
        uint16_t count = 0u;
        POSITION_CHECK(node != ATHENA_INVALID_ID16 && box_index != ATHENA_INVALID_ID16);
        POSITION_CHECK(athena_layout_box(&frame.layout, box_index, &box) != 0u);
        POSITION_CHECK(athena_css1_background(&semantic, node, &background) == ATHENA_STATUS_SUCCESS);
        if (background.node_index != node || background.reserved != 0u ||
            background.flags != cases[index].flags || background.position_x_q4 != cases[index].x ||
            background.position_y_q4 != cases[index].y ||
            (background.image_id != ATHENA_INVALID_ID16) != cases[index].has_image)
        {
            printf("%s: flags 0x%04X/0x%04X, position %d/%d\n", cases[index].id,
                (unsigned int)background.flags, (unsigned int)cases[index].flags,
                (int)background.position_x_q4, (int)background.position_y_q4);
            return 1;
        }
        for (command_index = 0u; command_index < frame.commands.count; ++command_index)
        {
            athena_paint_command_t command;
            POSITION_CHECK(athena_paint_command(&frame, command_index, &command) != 0u);
            if (command.box_index != box_index || command.kind != ATHENA_PAINT_IMAGE) continue;
            if (count == 0u && (command.x != cases[index].first_x || command.y != cases[index].first_y))
            {
                printf("%s: first tile %f/%f instead of %f/%f\n", cases[index].id,
                    command.x, command.y, cases[index].first_x, cases[index].first_y);
                return 1;
            }
            ++count;
            POSITION_CHECK(command.width == 1.0f && command.height == 1.0f &&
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
                POSITION_CHECK(athena_test_render_pixel(&target, 319u, 239u, 0xFFFFFFFFu));
            }
            else if ((background.flags & (ATHENA_CSS1_BACKGROUND_REPEAT_X |
                ATHENA_CSS1_BACKGROUND_REPEAT_Y)) != 0u)
            {
                POSITION_CHECK(athena_test_render_pixel(&target,
                    (uint16_t)(box.x + box.width * 0.5f),
                    (uint16_t)(box.y + box.height * 0.5f), 0x40C080FFu));
            }
            else
            {
                if (!athena_test_render_pixel(&target, (uint16_t)cases[index].first_x,
                    (uint16_t)cases[index].first_y, 0x40C080FFu))
                {
                    const uint8_t* pixel = target.pixels + (size_t)(uint16_t)cases[index].first_y *
                        target.stride_bytes + (size_t)(uint16_t)cases[index].first_x * 4u;
                    printf("%s: pixel 0x%08X at %u/%u\n", cases[index].id,
                        (unsigned int)athena_test_render_pack(pixel),
                        (unsigned int)(uint16_t)cases[index].first_x,
                        (unsigned int)(uint16_t)cases[index].first_y);
                    return 1;
                }
            }
        }
    }
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        POSITION_CHECK(output != 0);
        POSITION_CHECK(fwrite(pixels.data, 1u, ATHENA_TEST_RENDER_PIXEL_BYTES, output) ==
            ATHENA_TEST_RENDER_PIXEL_BYTES);
        POSITION_CHECK(fclose(output) == 0);
    }
    session = athena_config_create();
    POSITION_CHECK(athena_config_set_feature(&session, ATHENA_FEATURE_CSS_1_BACKGROUND, 0u) ==
        ATHENA_STATUS_SUCCESS);
    POSITION_CHECK(athena_semantic_open_config(&package, &session, &semantic) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE && semantic.struct_size == 0u);
    POSITION_CHECK(athena_config_set_feature(&session, ATHENA_FEATURE_CSS_1_BACKGROUND, 1u) ==
        ATHENA_STATUS_SUCCESS);
    POSITION_CHECK(athena_semantic_open_config(&package, &session, &semantic) == ATHENA_STATUS_SUCCESS);
    POSITION_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    POSITION_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS1 position: 15 records, 2242 tiles, fixed viewport and runtime switches: success\n");
    return 0;
}
