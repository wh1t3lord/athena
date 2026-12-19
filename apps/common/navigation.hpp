#ifndef ATHENA_APPS_NAVIGATION_HPP
#define ATHENA_APPS_NAVIGATION_HPP

#include <cstddef>
#include <cstdint>

namespace athena::apps
{
    class case_navigation
    {
    public:
        static constexpr std::uint64_t repeat_delay_ms = 350u;
        static constexpr std::uint64_t repeat_interval_ms = 90u;

        void reset(std::uint16_t count) noexcept
        {
            count_ = count;
            index_ = 0u;
            direction_ = 0;
            next_repeat_ms_ = 0u;
        }

        [[nodiscard]] std::uint16_t index() const noexcept
        {
            return index_;
        }

        [[nodiscard]] std::uint16_t count() const noexcept
        {
            return count_;
        }

        void previous() noexcept
        {
            if (count_ != 0u)
            {
                index_ = static_cast<std::uint16_t>(
                    (index_ + count_ - 1u) % count_);
            }
        }

        void next() noexcept
        {
            if (count_ != 0u)
            {
                index_ = static_cast<std::uint16_t>((index_ + 1u) % count_);
            }
        }

        std::uint32_t update(std::int8_t direction,
                             std::uint64_t now_ms) noexcept
        {
            if ((direction == 0) || (count_ == 0u))
            {
                direction_ = 0;
                return 0u;
            }

            if (direction != direction_)
            {
                direction_ = direction;
                next_repeat_ms_ = now_ms + repeat_delay_ms;
                if (direction > 0)
                {
                    next();
                }
                else
                {
                    previous();
                }
                return 1u;
            }

            if (now_ms < next_repeat_ms_)
            {
                return 0u;
            }

            const std::uint64_t steps =
                1u + (now_ms - next_repeat_ms_) / repeat_interval_ms;
            next_repeat_ms_ += steps * repeat_interval_ms;
            advance_many(direction, static_cast<std::uint32_t>(steps));
            return static_cast<std::uint32_t>(steps);
        }

    private:
        void advance_many(std::int8_t direction,
                          std::uint32_t steps) noexcept
        {
            const std::uint32_t offset = steps % count_;
            if (direction > 0)
            {
                index_ = static_cast<std::uint16_t>(
                    (index_ + offset) % count_);
            }
            else
            {
                index_ = static_cast<std::uint16_t>(
                    (index_ + count_ - offset) % count_);
            }
        }

        std::uint16_t count_ = 0u;
        std::uint16_t index_ = 0u;
        std::int8_t direction_ = 0;
        std::uint64_t next_repeat_ms_ = 0u;
    };
}

#endif
