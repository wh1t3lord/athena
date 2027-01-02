#include "../../support/render_test.h"
#include <array>
#include <cstdio>
#include <thread>

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[16384];
    athena_package_t package;
    athena_paint_frame_t base;
    athena_test_render_io_t io;
    const std::array<uint32_t, 7> times = {0u, 250u, 500u, 750u, 1000u, 1250u, 1750u};
    std::array<int, 4> results = {0, 0, 0, 0};
    std::array<std::thread, 4> workers;
    if (argc != 2) return 1;
    if (athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes), &package, &base, &io) !=
        ATHENA_STATUS_SUCCESS) return 1;
    for (uint16_t worker = 0u; worker < 4u; ++worker)
    {
        workers[worker] = std::thread([&, worker]() {
            athena_animation_playback_t playback = athena_animation_playback_create();
            for (uint16_t iteration = 0u; iteration < 16u; ++iteration)
            {
                const uint16_t current_index = (uint16_t)((worker + iteration + 1u) % times.size());
                const uint16_t previous_index = (uint16_t)((current_index + times.size() - 1u) % times.size());
                athena_paint_frame_t previous;
                athena_paint_frame_t current;
                athena_paint_frame_t snapshot;
                athena_damage_rect_t rects[ATHENA_DAMAGE_MAX_REGIONS];
                athena_damage_t damage;
                if (athena_animation_playback_set_time(&playback, times[previous_index]) != ATHENA_STATUS_SUCCESS ||
                    athena_paint_open_transition(&package, 0, &playback, 0, &previous) != ATHENA_STATUS_SUCCESS ||
                    athena_paint_snapshot(&previous, &snapshot) != ATHENA_STATUS_SUCCESS ||
                    athena_animation_playback_set_time(&playback, times[current_index]) != ATHENA_STATUS_SUCCESS ||
                    athena_paint_open_transition(&package, 0, &playback, 0, &current) != ATHENA_STATUS_SUCCESS)
                {
                    results[worker] = 1;
                    return;
                }
                if ((iteration & 1u) != 0u)
                {
                    if (athena_damage_compute(&current, &current, rects,
                        ATHENA_DAMAGE_MAX_REGIONS, 0, &damage) != ATHENA_STATUS_SUCCESS ||
                        damage.count != 0u || damage.pixel_count != 0u)
                    {
                        results[worker] = 2;
                        return;
                    }
                    continue;
                }
                if (athena_damage_compute(&snapshot, &current, rects,
                    ATHENA_DAMAGE_MAX_REGIONS, 0, &damage) != ATHENA_STATUS_SUCCESS)
                {
                    results[worker] = 3;
                    return;
                }
                if (previous_index == current_index)
                {
                    if (damage.count != 0u) { results[worker] = 4; return; }
                    continue;
                }
                if (damage.count != 1u || damage.pixel_count != 6400u || rects[0].x != 100u ||
                    rects[0].y != 100u || rects[0].width != 80u || rects[0].height != 80u)
                {
                    results[worker] = 5;
                    return;
                }
            }
        });
    }
    for (std::thread& worker : workers) worker.join();
    for (int result : results) if (result != 0) return result;
    std::printf("Dirty paint threads: 64 independent snapshot/damage computations: success\n");
    return 0;
}
