#include "../../support/render_test.h"

#define BACKGROUND_CHECK(expression) \
    if (!(expression)) { printf("CSS1 background check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define BACKGROUND_PACKAGE_CAPACITY 131072u

typedef struct background_case_t
{
    const char* id;
    uint8_t has_image;
    uint16_t flags;
    uint16_t commands;
} background_case_t;

static const background_case_t cases[] = {
    {"root", 0u, 0x001Bu, 0u}, {"image-parent", 1u, 0x001Bu, 1024u},
    {"image-initial", 0u, 0x001Bu, 0u}, {"image-none", 0u, 0x001Bu, 0u},
    {"image-no-repeat", 1u, 0x0003u, 1u}, {"image-repeat", 1u, 0x001Bu, 1024u},
    {"image-repeat-x", 1u, 0x000Bu, 64u}, {"image-repeat-y", 1u, 0x0013u, 16u},
    {"image-reset", 1u, 0x0003u, 1u}, {"image-repeat-invalid", 1u, 0x001Bu, 1024u},
    {"image-none-reset", 0u, 0x001Bu, 0u}
};

static uint16_t background_index(const athena_semantic_image_t* image, const char* id)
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

static uint16_t background_box(const athena_paint_frame_t* frame, uint16_t node)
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
    ATHENA_ALIGNAS(64) uint8_t bytes[BACKGROUND_PACKAGE_CAPACITY];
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
    BACKGROUND_CHECK(athena_feature_set_contains(&features, ATHENA_FEATURE_CSS_1_BACKGROUND) != 0u);
    {
        const athena_status_t open_status = athena_test_render_open(argv[1], bytes,
            (uint32_t)sizeof(bytes), &package, &frame, &io);
        if (open_status != ATHENA_STATUS_SUCCESS)
        {
            printf("CSS1 background open status: %d\n", (int)open_status);
            return 1;
        }
    }
    BACKGROUND_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    config.runtime_flags = ATHENA_RENDER_RUNTIME_BMP;
    BACKGROUND_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    BACKGROUND_CHECK(athena_test_render_allocate(&pixels, ATHENA_TEST_RENDER_PIXEL_BYTES, 64u));
    BACKGROUND_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        ATHENA_TEST_RENDER_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    {
        const athena_status_t draw_status = athena_render_draw(&context, &frame, &target, &stats);
        if (draw_status != ATHENA_STATUS_SUCCESS)
        {
            printf("CSS1 background draw status: %d\n", (int)draw_status);
            return 1;
        }
    }
    BACKGROUND_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    BACKGROUND_CHECK(stats.command_count == 3154u && stats.batch_count == 7u &&
        stats.draw_call_count == 7u);
    for (index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index)
    {
        athena_css1_background_t background;
        athena_layout_box_t box;
        const uint16_t node = background_index(&semantic, cases[index].id);
        const uint16_t box_index = background_box(&frame, node);
        uint16_t command_index;
        uint16_t count = 0u;
        BACKGROUND_CHECK(node != ATHENA_INVALID_ID16 && box_index != ATHENA_INVALID_ID16);
        BACKGROUND_CHECK(athena_layout_box(&frame.layout, box_index, &box) != 0u);
        BACKGROUND_CHECK(athena_css1_background(&semantic, node, &background) == ATHENA_STATUS_SUCCESS);
        if (background.node_index != node || background.reserved != 0u ||
            background.flags != cases[index].flags || background.position_x_q4 != 0 ||
            background.position_y_q4 != 0)
        {
            printf("%s: flags 0x%04X/0x%04X, position %d/%d\n", cases[index].id,
                (unsigned int)background.flags, (unsigned int)cases[index].flags,
                (int)background.position_x_q4, (int)background.position_y_q4);
            return 1;
        }
        BACKGROUND_CHECK((background.image_id != ATHENA_INVALID_ID16) == cases[index].has_image);
        for (command_index = 0u; command_index < frame.commands.count; ++command_index)
        {
            athena_paint_command_t command;
            BACKGROUND_CHECK(athena_paint_command(&frame, command_index, &command) != 0u);
            if (command.box_index != box_index || command.kind != ATHENA_PAINT_IMAGE) continue;
            ++count;
            BACKGROUND_CHECK(command.width == 1.0f && command.height == 1.0f &&
                command.clip_index != ATHENA_INVALID_ID16);
            BACKGROUND_CHECK(command.x >= box.x && command.y >= box.y &&
                command.x < box.x + box.width && command.y < box.y + box.height);
        }
        if (count != cases[index].commands)
        {
            printf("%s: %u commands instead of %u\n", cases[index].id,
                (unsigned int)count, (unsigned int)cases[index].commands);
            return 1;
        }
        if (cases[index].has_image != 0u)
        {
            BACKGROUND_CHECK(athena_test_render_pixel(&target, (uint16_t)box.x,
                (uint16_t)box.y, 0x40C080FFu));
            if ((background.flags & (ATHENA_CSS1_BACKGROUND_REPEAT_X |
                ATHENA_CSS1_BACKGROUND_REPEAT_Y)) == (ATHENA_CSS1_BACKGROUND_REPEAT_X |
                ATHENA_CSS1_BACKGROUND_REPEAT_Y))
                BACKGROUND_CHECK(athena_test_render_pixel(&target,
                    (uint16_t)(box.x + box.width * 0.5f),
                    (uint16_t)(box.y + box.height * 0.5f), 0x40C080FFu));
            else
                BACKGROUND_CHECK(athena_test_render_pixel(&target,
                    (uint16_t)(box.x + box.width * 0.5f),
                    (uint16_t)(box.y + box.height * 0.5f), 0xFFFFFFFFu));
        }
    }
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        BACKGROUND_CHECK(output != 0);
        BACKGROUND_CHECK(fwrite(pixels.data, 1u, ATHENA_TEST_RENDER_PIXEL_BYTES, output) ==
            ATHENA_TEST_RENDER_PIXEL_BYTES);
        BACKGROUND_CHECK(fclose(output) == 0);
    }
    session = athena_config_create();
    BACKGROUND_CHECK(athena_config_set_feature(&session, ATHENA_FEATURE_CSS_1_BACKGROUND, 0u) ==
        ATHENA_STATUS_SUCCESS);
    BACKGROUND_CHECK(athena_semantic_open_config(&package, &session, &semantic) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE && semantic.struct_size == 0u);
    BACKGROUND_CHECK(athena_config_set_feature(&session, ATHENA_FEATURE_CSS_1_BACKGROUND, 1u) ==
        ATHENA_STATUS_SUCCESS);
    BACKGROUND_CHECK(athena_semantic_open_config(&package, &session, &semantic) == ATHENA_STATUS_SUCCESS);
    BACKGROUND_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    BACKGROUND_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS1 background: 11 records, 3154 tiles, 7 draw calls, clipping and switches: success\n");
    return 0;
}
