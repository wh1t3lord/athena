#ifndef ATHENA_APPS_WORKLOAD_HPP
#define ATHENA_APPS_WORKLOAD_HPP

#include <array>
#include <atomic>
#include <cstdint>
#include <thread>
#include <vector>

namespace athena::apps
{
    struct workload_result
    {
        std::uint64_t checksum = 0u;
        std::uint32_t operations = 0u;
        std::uint32_t frames = 0u;
    };

    inline std::uint32_t workload_value(std::uint32_t frame,
                                        std::uint32_t task) noexcept
    {
        std::uint32_t value = frame * 0x45D9F3Bu + task * 0x119DE1F3u;
        value ^= value >> 16u;
        value *= 0x27D4EB2Du;
        value ^= value >> 15u;
        return value;
    }

    inline workload_result run_render_thread(std::uint32_t frames,
                                             std::uint32_t tasks)
    {
        workload_result result;
        for (std::uint32_t frame = 0u; frame < frames; ++frame)
        {
            for (std::uint32_t task = 0u; task < tasks; ++task)
            {
                result.checksum += workload_value(frame, task);
            }
            result.operations += tasks;
        }
        result.frames = frames;
        return result;
    }

    inline workload_result run_simulation_render(std::uint32_t frames,
                                                 std::uint32_t tasks)
    {
        struct frame_packet
        {
            std::array<std::uint32_t, 64u> values{};
            std::uint32_t count = 0u;
        };

        std::array<frame_packet, 4u> packets{};
        std::atomic<std::uint32_t> published{0u};
        std::atomic<std::uint32_t> consumed{0u};
        workload_result result;

        std::thread simulation([&]() {
            for (std::uint32_t frame = 0u; frame < frames; ++frame)
            {
                while ((published.load(std::memory_order_acquire) -
                        consumed.load(std::memory_order_acquire)) >= 4u)
                {
                    std::this_thread::yield();
                }
                frame_packet& packet = packets[frame % 4u];
                packet.count = tasks;
                for (std::uint32_t task = 0u; task < tasks; ++task)
                {
                    packet.values[task] = workload_value(frame, task);
                }
                published.store(frame + 1u, std::memory_order_release);
            }
        });

        std::thread render([&]() {
            for (std::uint32_t frame = 0u; frame < frames; ++frame)
            {
                while (published.load(std::memory_order_acquire) <= frame)
                {
                    std::this_thread::yield();
                }
                const frame_packet& packet = packets[frame % 4u];
                for (std::uint32_t task = 0u; task < packet.count; ++task)
                {
                    result.checksum += packet.values[task];
                }
                result.operations += packet.count;
                consumed.store(frame + 1u, std::memory_order_release);
            }
        });

        simulation.join();
        render.join();
        result.frames = frames;
        return result;
    }

    inline workload_result run_task_system(std::uint32_t frames,
                                           std::uint32_t tasks)
    {
        workload_result result;
        std::vector<std::uint32_t> values(tasks);

        for (std::uint32_t frame = 0u; frame < frames; ++frame)
        {
            std::atomic<std::uint32_t> next{0u};
            auto worker = [&]() {
                for (;;)
                {
                    const std::uint32_t task = next.fetch_add(
                        1u, std::memory_order_relaxed);
                    if (task >= tasks)
                    {
                        break;
                    }
                    values[task] = workload_value(frame, task);
                }
            };

            std::thread first(worker);
            std::thread second(worker);
            first.join();
            second.join();

            for (const std::uint32_t value : values)
            {
                result.checksum += value;
            }
            result.operations += tasks;
        }
        result.frames = frames;
        return result;
    }
}

#endif
