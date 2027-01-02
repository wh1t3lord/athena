#include "../../support/render_test.h"
#include <stdio.h>
#include <string.h>

#define TRANSITION_CHECK(expression) \
    if (!(expression)) { printf("Transition check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define TRANSITION_TIMES 7u
#define PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

int main(int argc, char** argv)
{
    const uint32_t times[TRANSITION_TIMES] = {0u, 250u, 500u, 750u, 1000u, 1250u, 1750u};
    const uint32_t colors[TRANSITION_TIMES] = {0xDE0021FFu, 0x800080FFu, 0xFF0000FFu,
        0xDE0021FFu, 0x800080FFu, 0x2100DEFFu, 0x0000FFFFu};
    const uint16_t events[TRANSITION_TIMES] = {0u, 0u, 1u, 2u, 2u, 2u, 2u};
    ATHENA_ALIGNAS(64) uint8_t bytes[16384];
    ATHENA_ALIGNAS(64) uint8_t storage[64];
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
    uint16_t node = ATHENA_INVALID_ID16;
    uint16_t index;
    uint8_t time_index;
    if (argc != 9) return 1;
    TRANSITION_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS && package.read_calls == 2u);
    TRANSITION_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    for (index = 0u; index < semantic.nodes.count; ++index)
    {
        athena_dom_attribute_t attribute;
        athena_text_view_t text;
        if (!athena_dom_attribute_find(&semantic, index, athena_text_view_make("id", 2u),
            &attribute) || !athena_semantic_string(&semantic, attribute.value_id, &text)) continue;
        if (text.size == 3u && memcmp(text.data, "box", 3u) == 0) { node = index; break; }
    }
    TRANSITION_CHECK(node != ATHENA_INVALID_ID16);
    {
        athena_transition_t transition;
        TRANSITION_CHECK(athena_transition_at(&semantic, 0u, 0, &transition) == ATHENA_STATUS_SUCCESS &&
            transition.node_index == node && transition.duration_ms == 1000u && transition.delay_ms == -250 &&
            transition.initial_rgba == 0xFF0000FFu && transition.target_rgba == 0x0000FFFFu &&
            transition.flags == (ATHENA_TRANSITION_PROPERTY_BACKGROUND | ATHENA_TRANSITION_SHORTHAND) &&
            transition.reserved == 0u && transition.timing.kind == ATHENA_ANIMATION_TIMING_EASE_IN_OUT);
        TRANSITION_CHECK(athena_transition(&semantic, node, 0, &transition) == ATHENA_STATUS_SUCCESS);
        TRANSITION_CHECK(athena_transition_at(&semantic, 1u, 0, &transition) == ATHENA_STATUS_INVALID_ARGUMENT);
    }
    for (index = 0u; index < 3u; ++index)
    {
        const uint32_t expected_times[3] = {0u, 500u, 750u};
        const uint16_t expected_kinds[3] = {ATHENA_TRANSITION_EVENT_START,
            ATHENA_TRANSITION_EVENT_CANCEL, ATHENA_TRANSITION_EVENT_RESTART};
        athena_transition_event_t event;
        TRANSITION_CHECK(athena_transition_event_at(&semantic, index, 0, &event) == ATHENA_STATUS_SUCCESS &&
            event.time_ms == expected_times[index] && event.kind == expected_kinds[index] &&
            event.node_index == node && event.reserved == 0u);
    }
    for (time_index = 0u; time_index < TRANSITION_TIMES; ++time_index)
    {
        athena_transition_sample_t sample;
        athena_transition_variant_t variant;
        TRANSITION_CHECK(athena_transition_sample(&semantic, node, times[time_index], 0,
            &sample) == ATHENA_STATUS_SUCCESS && sample.rgba == colors[time_index] &&
            sample.event_index == events[time_index] && sample.reserved == 0u);
        TRANSITION_CHECK(athena_transition_variant_at(&package, time_index, 0, &variant) == ATHENA_STATUS_SUCCESS &&
            variant.time_ms == times[time_index] && variant.directory_size == 7u * sizeof(athena_package_section_t));
    }
    {
        athena_transition_sample_t sample;
        TRANSITION_CHECK(athena_transition_sample(&semantic, node, 500u, 0, &sample) == ATHENA_STATUS_SUCCESS &&
            (sample.flags & ATHENA_TRANSITION_SAMPLE_CANCELLED) != 0u);
        TRANSITION_CHECK(athena_transition_sample(&semantic, node, 750u, 0, &sample) == ATHENA_STATUS_SUCCESS &&
            (sample.flags & ATHENA_TRANSITION_SAMPLE_RESTARTED) != 0u &&
            (sample.flags & ATHENA_TRANSITION_SAMPLE_ACTIVE) != 0u);
        TRANSITION_CHECK(athena_transition_sample(&semantic, node, 1750u, 0, &sample) == ATHENA_STATUS_SUCCESS &&
            (sample.flags & ATHENA_TRANSITION_SAMPLE_AFTER) != 0u);
    }
    {
        athena_transition_t transition;
        athena_transition_event_t event;
        athena_transition_sample_t sample;
        memset(&event, 0, sizeof(event));
        event.node_index = node;
        event.kind = ATHENA_TRANSITION_EVENT_START;
        TRANSITION_CHECK(athena_transition(&semantic, node, 0, &transition) == ATHENA_STATUS_SUCCESS);
        transition.delay_ms = 250;
        TRANSITION_CHECK(athena_transition_resolve(&transition, &event, 1u, 100u, &sample) == ATHENA_STATUS_SUCCESS &&
            sample.rgba == transition.initial_rgba && (sample.flags & ATHENA_TRANSITION_SAMPLE_BEFORE) != 0u);
        TRANSITION_CHECK(athena_transition_resolve(&transition, &event, 1u, 1250u, &sample) == ATHENA_STATUS_SUCCESS &&
            sample.rgba == transition.target_rgba && (sample.flags & ATHENA_TRANSITION_SAMPLE_AFTER) != 0u);
    }
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        athena_transition_sample_t sample;
        TRANSITION_CHECK(athena_feature_extension_set_feature(&extension,
            ATHENA_FEATURE_TRANSITIONS_1, 0u) == ATHENA_STATUS_SUCCESS);
        TRANSITION_CHECK(athena_transition_sample(&semantic, node, 0u, &extension,
            &sample) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
        TRANSITION_CHECK(athena_paint_open_transition(&package, 0, &playback, &extension,
            &frame) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    TRANSITION_CHECK(athena_animation_playback_set_time(&playback, 300u) == ATHENA_STATUS_SUCCESS);
    TRANSITION_CHECK(athena_paint_open_transition(&package, 0, &playback, 0,
        &frame) == ATHENA_STATUS_PROFILE_MISMATCH);
    {
        athena_package_section_t section;
        athena_transition_t transition;
        uint8_t saved;
        uint8_t* payload = (uint8_t*)package.payload;
        TRANSITION_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_TRANSITION_1, &section) != 0u && section.count == 1u &&
            section.stride == sizeof(athena_transition_t));
        saved = payload[section.offset + 7u];
        payload[section.offset + 7u] = 1u;
        TRANSITION_CHECK(athena_transition_at(&semantic, 0u, 0, &transition) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        payload[section.offset + 7u] = saved;
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    TRANSITION_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) == ATHENA_STATUS_SUCCESS);
    TRANSITION_CHECK(athena_test_render_allocate(&pixels, PIXEL_BYTES, 64u));
    TRANSITION_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    for (time_index = 0u; time_index < TRANSITION_TIMES; ++time_index)
    {
        TRANSITION_CHECK(athena_animation_playback_set_time(&playback, times[time_index]) == ATHENA_STATUS_SUCCESS);
        TRANSITION_CHECK(athena_paint_open_transition(&package, 0, &playback, 0, &frame) == ATHENA_STATUS_SUCCESS);
        TRANSITION_CHECK(frame.commands.count == 2u && frame.batches.count == 2u);
        {
            athena_paint_command_t first;
            athena_paint_command_t second;
            TRANSITION_CHECK(athena_paint_command(&frame, 0u, &first) != 0u &&
                athena_paint_command(&frame, 1u, &second) != 0u);
            TRANSITION_CHECK(first.color == colors[time_index] && second.color == 0x008000FFu);
        }
        TRANSITION_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
        TRANSITION_CHECK(stats.command_count == 2u && stats.batch_count == 2u && stats.draw_call_count == 2u);
        TRANSITION_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
        {
            FILE* output = fopen(argv[2u + time_index], "wb");
            TRANSITION_CHECK(output != 0);
            TRANSITION_CHECK(fwrite(pixels.data, 1u, PIXEL_BYTES, output) == PIXEL_BYTES);
            TRANSITION_CHECK(fclose(output) == 0);
        }
    }
    TRANSITION_CHECK(athena_animation_playback_set_enabled(&playback, 0u) == ATHENA_STATUS_SUCCESS);
    TRANSITION_CHECK(athena_paint_open_transition(&package, 0, &playback, 0,
        &frame) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    TRANSITION_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    TRANSITION_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS Transitions: interpolation, delay, easing, cancel/restart, 7 frames: success\n");
    return 0;
}
