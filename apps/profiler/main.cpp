#include "athena.h"
#include "apps/common/profiling.hpp"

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

    void print_help()
    {
        std::cout << "athena_profiler [--smoke] [--frames 1..64] "
                     "[--nodes 1000..200000]\n"
                     "Stage 0 uses explicitly synthetic CPU/GPU samples to "
                     "validate the integrated overlay.\n";
    }
}

int main(int argc, char** argv)
{
    std::uint32_t frames = 8u;
    std::uint32_t nodes = 24000u;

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
            std::strcmp(argument, "--nodes") == 0) &&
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
                nodes = value;
            }
            continue;
        }
        std::cerr << "unknown or incomplete argument: " << argument << '\n';
        print_help();
        return 2;
    }

    if (frames == 0u || frames > 64u || nodes < 1000u || nodes > 200000u)
    {
        std::cerr << "frames must be 1..64 and nodes must be 1000..200000\n";
        return 2;
    }

    athena::apps::profile_history history;
    for (std::uint32_t frame = 0u; frame < frames; ++frame)
    {
        history.push(athena::apps::make_profile_sample(frame, nodes));
    }

    if (history.size() != frames || history.average_fps() <= 0.0 ||
        history.percentile_gpu(95u) == 0u)
    {
        std::cerr << "profile history validation failed\n";
        return 1;
    }

    const athena::apps::text<4096u> overlay = athena::apps::make_overlay(history);
    if (std::strstr(overlay.data, "GPU(simulated)") == nullptr ||
        std::strstr(overlay.data, "CPU(simulated)") == nullptr)
    {
        std::cerr << "overlay source labels are missing\n";
        return 1;
    }

    const athena_version_t version = athena_get_version();
    std::cout << "athena_profiler: Athena " << version.major << '.'
              << version.minor << '.' << version.patch << '\n'
              << "Heavy document: nodes=" << nodes
              << " attributes=" << nodes * 4u
              << " declarations=" << nodes * 3u
              << " selectors=" << 1u + nodes / 6u << '\n'
              << overlay.data
              << "athena_profiler: synthetic history and integrated overlay: "
                 "success\n";
    return 0;
}
