#include "athena.h"
#include "apps/common/navigation.hpp"

#include <array>
#include <cstdint>
#include <cstdio>

int main()
{
    constexpr std::array<std::uint16_t, 19> ladder = {
        25u, 33u, 50u, 67u, 75u, 80u, 90u, 100u, 110u, 125u, 133u, 140u,
        150u, 175u, 200u, 250u, 300u, 400u, 500u
    };
#define CONTROL_CHECK(expression) do { \
    if (!(expression)) { \
        std::printf("zoom control check failed at line %d\n", __LINE__); \
        return 1; \
    } \
} while (false)
    athena_zoom_config_t zoom = athena_zoom_create();
    CONTROL_CHECK(zoom.percent == 100u && zoom.enabled == 1u);
    for (std::uint16_t percent : ladder)
    {
        CONTROL_CHECK(athena_zoom_set_percent(&zoom, percent) == ATHENA_STATUS_SUCCESS);
        CONTROL_CHECK(athena_zoom_step(&zoom, 0) == percent);
        if (percent != 25u) CONTROL_CHECK(athena_zoom_step(&zoom, -1) != percent);
        CONTROL_CHECK(athena_zoom_set_percent(&zoom, percent) == ATHENA_STATUS_SUCCESS);
        if (percent != 500u) CONTROL_CHECK(athena_zoom_step(&zoom, 1) != percent);
    }
    CONTROL_CHECK(athena_zoom_set_percent(&zoom, 500u) == ATHENA_STATUS_SUCCESS);
    CONTROL_CHECK(athena_zoom_step(&zoom, 1) == 500u);
    CONTROL_CHECK(athena_zoom_set_percent(&zoom, 25u) == ATHENA_STATUS_SUCCESS);
    CONTROL_CHECK(athena_zoom_step(&zoom, -1) == 25u);
    athena::apps::case_navigation repeat;
    repeat.reset(19u);
    (void)athena_zoom_set_percent(&zoom, 100u);
    CONTROL_CHECK(repeat.update(1, 1000u) == 1u);
    CONTROL_CHECK(athena_zoom_step(&zoom, 1) == 110u);
    CONTROL_CHECK(repeat.update(1, 1200u) == 0u && zoom.percent == 110u);
    CONTROL_CHECK(repeat.update(1, 1350u) == 1u);
    CONTROL_CHECK(athena_zoom_step(&zoom, 1) == 125u);
    CONTROL_CHECK(repeat.update(1, 1530u) == 2u);
    CONTROL_CHECK(athena_zoom_step(&zoom, 1) == 133u);
    CONTROL_CHECK(athena_zoom_step(&zoom, 1) == 140u);
    repeat.update(0, 1600u);
    CONTROL_CHECK(repeat.update(-1, 2000u) == 1u);
    CONTROL_CHECK(athena_zoom_step(&zoom, -1) == 133u);
    repeat.update(0, 2010u);
    CONTROL_CHECK(athena_zoom_reset(&zoom) == ATHENA_STATUS_SUCCESS && zoom.percent == 100u);
    CONTROL_CHECK(athena_zoom_set_enabled(&zoom, 0u) == ATHENA_STATUS_SUCCESS);
    CONTROL_CHECK(athena_zoom_set_percent(&zoom, 500u) == ATHENA_STATUS_SUCCESS);
    std::uint16_t width = 0u;
    std::uint16_t height = 0u;
    CONTROL_CHECK(athena_zoom_effective_viewport(&zoom, 640u, 480u, &width, &height) ==
        ATHENA_STATUS_SUCCESS && width == 640u && height == 480u);
    CONTROL_CHECK(athena_zoom_set_enabled(&zoom, 1u) == ATHENA_STATUS_SUCCESS);
    CONTROL_CHECK(athena_zoom_effective_viewport(&zoom, 640u, 480u, &width, &height) ==
        ATHENA_STATUS_SUCCESS && width == 128u && height == 96u);
    std::puts("zoom controls: 19 steps, Ctrl model, wheel steps, reset and 350/90 ms repeat: success");
    return 0;
#undef CONTROL_CHECK
}
