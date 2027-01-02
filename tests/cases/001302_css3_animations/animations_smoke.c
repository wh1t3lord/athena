#include "../../support/render_test.h"
#include <stdio.h>
#include <string.h>

#define ANIMATION_CHECK(expression) \
    if (!(expression)) { printf("Animation check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define ANIMATION_TIMES 6u
#define ANIMATION_NODES 12u
#define PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

static uint16_t animation_node(const athena_semantic_image_t* semantic, const char* id)
{
    const size_t size = strlen(id);
    uint16_t index;
    for (index = 0u; index < semantic->nodes.count; ++index)
    {
        athena_dom_attribute_t attribute;
        athena_text_view_t text;
        if (!athena_dom_attribute_find(semantic, index, athena_text_view_make("id", 2u),
            &attribute) || !athena_semantic_string(semantic, attribute.value_id, &text)) continue;
        if (text.size == size && memcmp(text.data, id, size) == 0) return index;
    }
    return ATHENA_INVALID_ID16;
}

int main(int argc, char** argv)
{
    const char* ids[ANIMATION_NODES] = {"linear", "ease", "steps", "delay", "back", "reverse",
        "alternate", "infinite", "paused", "nofill", "keyed", "ordered"};
    const uint32_t times[ANIMATION_TIMES] = {0u, 250u, 500u, 750u, 1000u, 1250u};
    const uint32_t colors[ANIMATION_TIMES][ANIMATION_NODES] = {
        {0xFF0000FFu,0x000000FFu,0xFF0000FFu,0xBF0040FFu,0xFF0000FFu,0x0000FFFFu,
         0xFF0000FFu,0xFF0000FFu,0xFF0000FFu,0xFF0000FFu,0xFF0000FFu,0xFF0000FFu},
        {0xBF0040FFu,0x212121FFu,0xFF0000FFu,0x800080FFu,0xFF0000FFu,0x4000BFFFu,
         0x800080FFu,0x800080FFu,0xFF0000FFu,0x800080FFu,0xFF0000FFu,0xDE0021FFu},
        {0x800080FFu,0x808080FFu,0x800080FFu,0x4000BFFFu,0xBF0040FFu,0x800080FFu,
         0x0000FFFFu,0xFF0000FFu,0xFF0000FFu,0x008000FFu,0x800080FFu,0x800080FFu},
        {0x4000BFFFu,0xDEDEDEFFu,0x800080FFu,0x0000FFFFu,0x800080FFu,0xBF0040FFu,
         0x800080FFu,0x800080FFu,0xFF0000FFu,0x008000FFu,0x800080FFu,0x2100DEFFu},
        {0x0000FFFFu,0xFFFFFFFFu,0x0000FFFFu,0x0000FFFFu,0x4000BFFFu,0xFF0000FFu,
         0xFF0000FFu,0xFF0000FFu,0xFF0000FFu,0x008000FFu,0x0000FFFFu,0x008000FFu},
        {0x0000FFFFu,0xFFFFFFFFu,0x0000FFFFu,0x0000FFFFu,0x008000FFu,0xFF0000FFu,
         0xFF0000FFu,0x800080FFu,0xFF0000FFu,0x008000FFu,0x0000FFFFu,0x008000FFu}
    };
    ATHENA_ALIGNAS(64) uint8_t bytes[65536];
    ATHENA_ALIGNAS(64) uint8_t storage[64];
    uint16_t nodes[ANIMATION_NODES];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_semantic_image_t semantic;
    athena_render_config_t config;
    athena_render_context_t context;
    athena_render_target_t target;
    athena_render_stats_t stats;
    athena_test_render_buffer_t pixels = {0, 0};
    athena_animation_playback_t playback = athena_animation_playback_create();
    uint16_t node_index;
    uint8_t time_index;
    if (argc != 8) return 1;
    ANIMATION_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS && package.read_calls == 2u);
    ANIMATION_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    for (node_index = 0u; node_index < ANIMATION_NODES; ++node_index)
    {
        athena_animation_t animation;
        athena_animation_keyframe_t keyframe;
        nodes[node_index] = animation_node(&semantic, ids[node_index]);
        ANIMATION_CHECK(nodes[node_index] != ATHENA_INVALID_ID16);
        ANIMATION_CHECK(athena_animation_at(&semantic, node_index, 0, &animation) == ATHENA_STATUS_SUCCESS);
        ANIMATION_CHECK(animation.node_index == nodes[node_index] && animation.first_keyframe == node_index * 2u &&
            animation.keyframe_count == 2u && animation.initial_rgba == 0x008000FFu);
        ANIMATION_CHECK(athena_animation(&semantic, nodes[node_index], 0, &animation) == ATHENA_STATUS_SUCCESS);
        ANIMATION_CHECK(athena_animation_keyframe_at(&semantic, node_index * 2u, 0,
            &keyframe) == ATHENA_STATUS_SUCCESS);
    }
    {
        athena_animation_t animation;
        ANIMATION_CHECK(athena_animation(&semantic, nodes[3], 0, &animation) == ATHENA_STATUS_SUCCESS &&
            animation.delay_ms == -250 && animation.duration_ms == 1000u);
        ANIMATION_CHECK(athena_animation(&semantic, nodes[6], 0, &animation) == ATHENA_STATUS_SUCCESS &&
            animation.iteration_count == 2.0f && animation.duration_ms == 500u &&
            (animation.flags & ATHENA_ANIMATION_DIRECTION_MASK) == ATHENA_ANIMATION_DIRECTION_ALTERNATE);
        ANIMATION_CHECK(athena_animation(&semantic, nodes[7], 0, &animation) == ATHENA_STATUS_SUCCESS &&
            (animation.flags & ATHENA_ANIMATION_INFINITE) != 0u);
        ANIMATION_CHECK(athena_animation(&semantic, nodes[8], 0, &animation) == ATHENA_STATUS_SUCCESS &&
            (animation.flags & ATHENA_ANIMATION_PAUSED) != 0u);
        ANIMATION_CHECK(athena_animation(&semantic, nodes[10], 0, &animation) == ATHENA_STATUS_SUCCESS &&
            animation.timing.kind == ATHENA_ANIMATION_TIMING_LINEAR);
        ANIMATION_CHECK(athena_animation(&semantic, nodes[11], 0, &animation) == ATHENA_STATUS_SUCCESS &&
            animation.timing.kind == ATHENA_ANIMATION_TIMING_BEZIER &&
            animation.timing.control[0] > 0.4199f && animation.timing.control[0] < 0.4201f &&
            (animation.flags & ATHENA_ANIMATION_PAUSED) == 0u &&
            (animation.flags & ATHENA_ANIMATION_DIRECTION_MASK) == ATHENA_ANIMATION_DIRECTION_NORMAL);
    }
    {
        athena_animation_keyframe_t keyframe;
        ANIMATION_CHECK(athena_animation_keyframe_at(&semantic, 20u, 0, &keyframe) == ATHENA_STATUS_SUCCESS &&
            keyframe.timing.kind == ATHENA_ANIMATION_TIMING_STEPS && keyframe.timing.steps == 2u);
    }
    for (time_index = 0u; time_index < ANIMATION_TIMES; ++time_index)
    {
        for (node_index = 0u; node_index < ANIMATION_NODES; ++node_index)
        {
            athena_animation_sample_t sample;
            ANIMATION_CHECK(athena_animation_sample(&semantic, nodes[node_index], times[time_index], 0,
                &sample) == ATHENA_STATUS_SUCCESS && sample.rgba == colors[time_index][node_index]);
        }
        athena_animation_variant_t variant;
        ANIMATION_CHECK(athena_animation_variant_at(&package, time_index, 0, &variant) == ATHENA_STATUS_SUCCESS &&
            variant.time_ms == times[time_index] && variant.directory_size == 7u * sizeof(athena_package_section_t));
    }
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        athena_animation_sample_t sample;
        ANIMATION_CHECK(athena_feature_extension_set_feature(&extension,
            ATHENA_FEATURE_ANIMATIONS_1, 0u) == ATHENA_STATUS_SUCCESS);
        ANIMATION_CHECK(athena_animation_sample(&semantic, nodes[0], 0u, &extension,
            &sample) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
        ANIMATION_CHECK(athena_paint_open_animation(&package, 0, &playback, &extension,
            &frame) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    ANIMATION_CHECK(athena_animation_playback_advance(&playback, 250u) == ATHENA_STATUS_SUCCESS &&
        playback.time_ms == 250u);
    ANIMATION_CHECK(athena_animation_playback_set_running(&playback, 0u) == ATHENA_STATUS_SUCCESS);
    ANIMATION_CHECK(athena_animation_playback_advance(&playback, 500u) == ATHENA_STATUS_SUCCESS &&
        playback.time_ms == 250u);
    ANIMATION_CHECK(athena_animation_playback_set_running(&playback, 1u) == ATHENA_STATUS_SUCCESS);
    ANIMATION_CHECK(athena_animation_playback_set_time(&playback, 0u) == ATHENA_STATUS_SUCCESS);
    ANIMATION_CHECK(athena_animation_playback_set_time(&playback, 300u) == ATHENA_STATUS_SUCCESS);
    ANIMATION_CHECK(athena_paint_open_animation(&package, 0, &playback, 0,
        &frame) == ATHENA_STATUS_PROFILE_MISMATCH);
    {
        athena_package_section_t section;
        athena_animation_t animation;
        uint8_t saved;
        uint8_t* payload = (uint8_t*)package.payload;
        ANIMATION_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_ANIMATION_1, &section) != 0u && section.count == ANIMATION_NODES &&
            section.stride == sizeof(athena_animation_t));
        saved = payload[section.offset + 11u];
        payload[section.offset + 11u] = 0x80u;
        ANIMATION_CHECK(athena_animation_at(&semantic, 0u, 0, &animation) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        payload[section.offset + 11u] = saved;
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    ANIMATION_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) == ATHENA_STATUS_SUCCESS);
    ANIMATION_CHECK(athena_test_render_allocate(&pixels, PIXEL_BYTES, 64u));
    ANIMATION_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    for (time_index = 0u; time_index < ANIMATION_TIMES; ++time_index)
    {
        ANIMATION_CHECK(athena_animation_playback_set_time(&playback, times[time_index]) == ATHENA_STATUS_SUCCESS);
        ANIMATION_CHECK(athena_paint_open_animation(&package, 0, &playback, 0, &frame) == ATHENA_STATUS_SUCCESS);
        for (node_index = 0u; node_index < ANIMATION_NODES; ++node_index)
        {
            uint16_t command_index;
            uint8_t found = 0u;
            for (command_index = 0u; command_index < frame.commands.count; ++command_index)
            {
                athena_paint_command_t command;
                athena_layout_box_t box;
                ANIMATION_CHECK(athena_paint_command(&frame, command_index, &command) != 0u);
                ANIMATION_CHECK(athena_layout_box(&frame.layout, command.box_index, &box) != 0u);
                if (box.node_index != nodes[node_index]) continue;
                ANIMATION_CHECK(command.color == colors[time_index][node_index]);
                found = 1u;
                break;
            }
            ANIMATION_CHECK(found != 0u);
        }
        ANIMATION_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
        ANIMATION_CHECK(frame.commands.count == 12u && frame.batches.count == 12u &&
            stats.command_count == 12u && stats.batch_count == 12u && stats.draw_call_count == 12u);
        ANIMATION_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
        {
            FILE* output = fopen(argv[2u + time_index], "wb");
            ANIMATION_CHECK(output != 0);
            ANIMATION_CHECK(fwrite(pixels.data, 1u, PIXEL_BYTES, output) == PIXEL_BYTES);
            ANIMATION_CHECK(fclose(output) == 0);
        }
    }
    ANIMATION_CHECK(athena_animation_playback_set_enabled(&playback, 0u) == ATHENA_STATUS_SUCCESS);
    ANIMATION_CHECK(athena_paint_open_animation(&package, 0, &playback, 0,
        &frame) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    ANIMATION_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    ANIMATION_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS Animations: 12 timelines, 72 samples, 6 exact-time frames, 12 draw calls: success\n");
    return 0;
}
