#ifndef ATHENA_APPS_PROFILING_HPP
#define ATHENA_APPS_PROFILING_HPP

#include "apps/common/text.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <vector>

namespace athena::apps
{
    struct profile_sample
    {
        std::uint64_t cpu_ns = 0u;
        std::uint64_t gpu_ns = 0u;
        std::uint32_t nodes = 0u;
        std::uint32_t draw_calls = 0u;
        std::uint32_t batches = 0u;
    };

    class profile_history
    {
    public:
        void push(const profile_sample& sample) noexcept
        {
            samples_[write_] = sample;
            write_ = (write_ + 1u) % samples_.size();
            if (size_ < samples_.size())
            {
                ++size_;
            }
        }

        [[nodiscard]] std::size_t size() const noexcept
        {
            return size_;
        }

        [[nodiscard]] const profile_sample& at(std::size_t index) const noexcept
        {
            const std::size_t first =
                (write_ + samples_.size() - size_) % samples_.size();
            return samples_[(first + index) % samples_.size()];
        }

        [[nodiscard]] double average_fps() const noexcept
        {
            if (size_ == 0u)
            {
                return 0.0;
            }
            long double total_ns = 0.0;
            for (std::size_t index = 0u; index < size_; ++index)
            {
                total_ns += static_cast<long double>(at(index).cpu_ns);
            }
            const long double average_ns =
                total_ns / static_cast<long double>(size_);
            return average_ns > 0.0L
                       ? static_cast<double>(1.0e9L / average_ns)
                       : 0.0;
        }

        [[nodiscard]] std::uint64_t percentile_gpu(std::uint8_t percent) const
        {
            std::vector<std::uint64_t> sorted;
            sorted.reserve(size_);
            for (std::size_t index = 0u; index < size_; ++index)
            {
                sorted.push_back(at(index).gpu_ns);
            }
            std::sort(sorted.begin(), sorted.end());
            if (sorted.empty())
            {
                return 0u;
            }
            const std::size_t index =
                (sorted.size() - 1u) * percent / 100u;
            return sorted[index];
        }

    private:
        std::array<profile_sample, 64u> samples_{};
        std::size_t write_ = 0u;
        std::size_t size_ = 0u;
    };

    inline profile_sample make_profile_sample(std::uint32_t frame,
                                              std::uint32_t nodes)
    {
        profile_sample sample;
        sample.nodes = nodes;
        sample.draw_calls = 5u + (nodes / 4000u) + (frame % 3u);
        sample.batches = 7u + (nodes / 2500u) + ((frame * 2u) % 5u);
        sample.cpu_ns = 1800000u + nodes * 83u + (frame % 4u) * 17000u;
        sample.gpu_ns = 900000u + nodes * 47u + (frame % 3u) * 23000u;
        return sample;
    }

    inline text<4096u> make_overlay(const profile_history& history)
    {
        text<4096u> out;
        if (history.size() == 0u)
        {
            (void)out.assign("profiler: no samples");
            return out;
        }

        const profile_sample& latest = history.at(history.size() - 1u);
        bool valid = out.append_format(
            "FPS(simulated): %.2f | CPU(simulated): %.2f ms | GPU(simulated): %.2f ms\n",
            history.average_fps(), static_cast<double>(latest.cpu_ns) / 1.0e6,
            static_cast<double>(latest.gpu_ns) / 1.0e6);
        valid = out.append_format(
            "Nodes: %u | Draw calls: %u | Batches: %u | GPU p95: %.2f ms\n",
            static_cast<unsigned int>(latest.nodes), static_cast<unsigned int>(latest.draw_calls),
            static_cast<unsigned int>(latest.batches),
            static_cast<double>(history.percentile_gpu(95u)) / 1.0e6) && valid;

        valid = out.append("GPU  MainUI   |") && valid;
        const std::size_t gpu_bars =
            1u + static_cast<std::size_t>(latest.gpu_ns / 250000u) % 24u;
        for (std::size_t index = 0u; index < gpu_bars; ++index)
            valid = out.append('#') && valid;
        valid = out.append_format("| %.2f ms\n",
            static_cast<double>(latest.gpu_ns) / 1.0e6) && valid;

        const std::array<std::uint64_t, 4u> cpu_parts = {
            latest.cpu_ns / 8u,
            latest.cpu_ns / 5u,
            latest.cpu_ns / 3u,
            latest.cpu_ns - latest.cpu_ns / 8u - latest.cpu_ns / 5u -
                latest.cpu_ns / 3u};
        const std::array<const char*, 4u> names = {
            "DOM", "Style", "Layout", "Paint"};
        for (std::size_t part = 0u; part < cpu_parts.size(); ++part)
        {
            valid = out.append_format("CPU  %-8s|", names[part]) && valid;
            const std::size_t bars =
                1u + static_cast<std::size_t>(cpu_parts[part] / 250000u) % 24u;
            for (std::size_t index = 0u; index < bars; ++index)
                valid = out.append('#') && valid;
            valid = out.append_format("| %.2f ms\n",
                static_cast<double>(cpu_parts[part]) / 1.0e6) && valid;
        }
        if (!valid) (void)out.assign("");
        return out;
    }
}

#endif
