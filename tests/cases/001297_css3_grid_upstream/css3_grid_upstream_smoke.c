#include "../../support/render_test.h"
#include <stdio.h>

#define GRID_CHECK(expression) \
    if (!(expression)) { printf("CSS Grid upstream check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)

int main(int argc, char** argv)
{
    const int16_t lengths[] = {
        160,160,800,800,160,160,800,800,800,160,160,160,800,800,800,160,160,160,
        800,800,800,800,160,160,160,160,800,160,800,160,800,800,800,800
    };
    ATHENA_ALIGNAS(64) uint8_t bytes[65536];
    ATHENA_ALIGNAS(64) uint8_t storage[64];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_render_config_t config;
    athena_render_context_t context;
    athena_render_target_t target;
    athena_render_stats_t stats;
    athena_test_render_buffer_t pixels = {0, 0};
    uint16_t index;
    if (argc != 3) return 1;
    GRID_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS && package.read_calls == 2u);
    {
        athena_package_section_t containers, tracks, items, alignment;
        GRID_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_GRID_CONTAINER_1, &containers) != 0u && containers.count == 11u);
        GRID_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_GRID_TRACK_1, &tracks) != 0u && tracks.count == 34u);
        GRID_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_GRID_ITEM_1, &items) != 0u && items.count == 27u);
        GRID_CHECK(!athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_GRID_ALIGNMENT_1, &alignment) &&
            !athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_GRID_ITEM_ALIGNMENT_1, &alignment));
    }
    {
        athena_semantic_image_t semantic;
        GRID_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
        for (index = 0u; index < 34u; ++index)
        {
            athena_css3_grid_track_t track;
            GRID_CHECK(athena_css3_grid_track_at(&semantic, index, 0, &track) == ATHENA_STATUS_SUCCESS);
            GRID_CHECK(track.length_q4 == lengths[index] && track.kind == ATHENA_CSS3_GRID_TRACK_LENGTH &&
                track.flags == (index < 2u ? ATHENA_CSS3_GRID_TRACK_IMPLICIT : 0u));
        }
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    GRID_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) == ATHENA_STATUS_SUCCESS);
    GRID_CHECK(athena_test_render_allocate(&pixels, PIXEL_BYTES, 64u));
    GRID_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    GRID_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    GRID_CHECK(frame.commands.count == 38u && frame.batches.count == 38u &&
        stats.command_count == 38u && stats.batch_count == 38u && stats.draw_call_count == 36u);
    GRID_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    {
        FILE* output = fopen(argv[2], "wb");
        GRID_CHECK(output != 0);
        GRID_CHECK(fwrite(pixels.data, 1u, PIXEL_BYTES, output) == PIXEL_BYTES);
        GRID_CHECK(fclose(output) == 0);
    }
    GRID_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    GRID_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS Grid upstream: 11 containers, 34 tracks, 27 items: success\n");
    return 0;
}
