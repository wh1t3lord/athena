#include "athena.h"
#include "apps/common/workload.hpp"

#include <cstdint>
#include <cstring>
#include <iostream>

namespace
{
    bool parse_u32(const char* text, std::uint32_t& value)
    {
        if (text[0] == '\0') return false;
        std::uint32_t parsed = 0u;
        for (size_t index = 0u; text[index] != '\0'; ++index)
        {
            const char character = text[index];
            if (character < '0' || character > '9') return false;
            const std::uint32_t digit = static_cast<std::uint32_t>(character - '0');
            if (parsed > (0xFFFFFFFFu - digit) / 10u) return false;
            parsed = parsed * 10u + digit;
        }
        value = parsed;
        return true;
    }

    void print_result(const char* name,
                      const athena::apps::workload_result& result)
    {
        std::cout << name << ": checksum=" << result.checksum
                  << " operations=" << result.operations
                  << " frames=" << result.frames << '\n';
    }

    bool same_result(const athena::apps::workload_result& left,
                     const athena::apps::workload_result& right)
    {
        return left.checksum == right.checksum &&
               left.operations == right.operations &&
               left.frames == right.frames;
    }

    void print_help()
    {
        std::cout << "athena_stress [--smoke] [--frames N] [--tasks N] "
                     "[--mode all|render-thread|simulation-render|tasks]\n";
    }
}

int main(int argc, char** argv)
{
    std::uint32_t frames = 16u;
    std::uint32_t tasks = 64u;
    const char* mode = "all";

    for (int index = 1; index < argc; ++index)
    {
        const char* argument = argv[index];
        if (std::strcmp(argument, "--smoke") == 0)
        {
            continue;
        }
        if (std::strcmp(argument, "--help") == 0)
        {
            print_help();
            return 0;
        }
        if ((std::strcmp(argument, "--frames") == 0 ||
            std::strcmp(argument, "--tasks") == 0) &&
            index + 1 < argc)
        {
            std::uint32_t value = 0u;
            if (!parse_u32(argv[++index], value))
            {
                std::cerr << "invalid numeric argument\n";
                return 2;
            }
            if (std::strcmp(argument, "--frames") == 0)
            {
                frames = value;
            }
            else
            {
                tasks = value;
            }
            continue;
        }
        if (std::strcmp(argument, "--mode") == 0 && index + 1 < argc)
        {
            mode = argv[++index];
            continue;
        }
        std::cerr << "unknown or incomplete argument: " << argument << '\n';
        print_help();
        return 2;
    }

    if (frames == 0u || frames > 10000u || tasks == 0u || tasks > 64u)
    {
        std::cerr << "frames must be 1..10000 and tasks must be 1..64\n";
        return 2;
    }
    if (std::strcmp(mode, "all") != 0 && std::strcmp(mode, "render-thread") != 0 &&
        std::strcmp(mode, "simulation-render") != 0 && std::strcmp(mode, "tasks") != 0)
    {
        std::cerr << "invalid mode: " << mode << '\n';
        return 2;
    }

    const athena::apps::workload_result baseline =
        athena::apps::run_render_thread(frames, tasks);
    if (std::strcmp(mode, "all") == 0 || std::strcmp(mode, "render-thread") == 0)
    {
        print_result("render-thread", baseline);
    }

    if (std::strcmp(mode, "all") == 0 || std::strcmp(mode, "simulation-render") == 0)
    {
        const athena::apps::workload_result result =
            athena::apps::run_simulation_render(frames, tasks);
        print_result("simulation-render", result);
        if (!same_result(baseline, result))
        {
            std::cerr << "simulation/render checksum mismatch\n";
            return 1;
        }
    }

    if (std::strcmp(mode, "all") == 0 || std::strcmp(mode, "tasks") == 0)
    {
        const athena::apps::workload_result result =
            athena::apps::run_task_system(frames, tasks);
        print_result("tasks", result);
        if (!same_result(baseline, result))
        {
            std::cerr << "task-system checksum mismatch\n";
            return 1;
        }
    }

    const athena_version_t version = athena_get_version();
    std::cout << "athena_stress: Athena " << version.major << '.'
              << version.minor << '.' << version.patch
              << ", deterministic modes: success\n";
    return 0;
}
