#ifndef ATHENA_APPS_PROFILING_HPP
#define ATHENA_APPS_PROFILING_HPP

#include <algorithm>
#include <array>
#include <cstdint>
#include <iomanip>
#include <sstream>
#include <string>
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

    inline std::string make_overlay(const profile_history& history)
    {
        std::ostringstream out;
        if (history.size() == 0u)
        {
            return "profiler: no samples";
        }

        const profile_sample& latest = history.at(history.size() - 1u);
        out << std::fixed << std::setprecision(2)
            << "FPS(simulated): " << history.average_fps()
            << " | CPU(simulated): "
            << static_cast<double>(latest.cpu_ns) / 1.0e6
            << " ms | GPU(simulated): "
            << static_cast<double>(latest.gpu_ns) / 1.0e6 << " ms\n"
            << "Nodes: " << latest.nodes << " | Draw calls: "
            << latest.draw_calls << " | Batches: " << latest.batches
            << " | GPU p95: "
            << static_cast<double>(history.percentile_gpu(95u)) / 1.0e6
            << " ms\n";

        out << "GPU  MainUI   |";
        const std::size_t gpu_bars =
            1u + static_cast<std::size_t>(latest.gpu_ns / 250000u) % 24u;
        for (std::size_t index = 0u; index < gpu_bars; ++index)
        {
            out << '#';
        }
        out << "| " << static_cast<double>(latest.gpu_ns) / 1.0e6 << " ms\n";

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
            out << "CPU  " << std::left << std::setw(8u) << names[part]
                << std::right << "|";
            const std::size_t bars =
                1u + static_cast<std::size_t>(cpu_parts[part] / 250000u) % 24u;
            for (std::size_t index = 0u; index < bars; ++index)
            {
                out << '#';
            }
            out << "| " << static_cast<double>(cpu_parts[part]) / 1.0e6
                << " ms\n";
        }
        return out.str();
    }
}

#endif
