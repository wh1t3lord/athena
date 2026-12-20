#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "athena.h"
#include "../../support/render_test.h"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <string>

namespace
{
    bool bake(const std::filesystem::path& baker, const std::filesystem::path& input,
        const std::filesystem::path& output)
    {
        std::string command = "\"" + baker.string() + "\" --manifest \"" +
            input.string() + "\" --output \"" + output.string() + "\" --paint";
#if defined(_WIN32)
        command = "\"" + command + "\"";
#endif
        return std::system(command.c_str()) == 0;
    }
}

int main(int argc, char** argv)
{
#define ATHENA_TEST_CHECK(expression) if (!(expression)) { \
    std::fprintf(stderr, "reference image bake check failed at line %d\n", __LINE__); \
    return 1; } else ((void)0)
    if (argc != 4) return 1;
    const std::filesystem::path baker = argv[1];
    const std::filesystem::path input = argv[2];
    const std::filesystem::path work = argv[3];
    std::error_code error;
    std::filesystem::create_directories(work, error);
    ATHENA_TEST_CHECK(!error);
    const std::filesystem::path output = work / "invalid-image.athb";
    std::filesystem::remove(output, error);
    ATHENA_TEST_CHECK(!error);
    ATHENA_TEST_CHECK(bake(baker, input / "invalid.athbake", output));
    ATHENA_TEST_CHECK(std::filesystem::exists(output));
    ATHENA_ALIGNAS(64) uint8_t bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    ATHENA_ALIGNAS(64) uint8_t storage[64];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_render_config_t config = athena_render_config_create();
    athena_render_context_t context;
    athena_render_target_t target;
    athena_test_render_buffer_t pixels = {0, 0};
    ATHENA_TEST_CHECK(athena_test_render_open(output.string().c_str(), bytes,
        (uint32_t)sizeof(bytes), &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    athena_paint_command_t command;
    bool found = false;
    for (uint16_t index = 0u; index < frame.commands.count; ++index)
    {
        ATHENA_TEST_CHECK(athena_paint_command(&frame, index, &command));
        if (command.kind == ATHENA_PAINT_IMAGE)
        {
            athena_resource_record_t resource;
            athena_resource_data_view_t data;
            found = true;
            ATHENA_TEST_CHECK(athena_resource_find(&package, command.source_index,
                &resource) && athena_resource_data(&package, &resource, &data) ==
                ATHENA_STATUS_SUCCESS && data.size == 8u);
        }
    }
    ATHENA_TEST_CHECK(found);
    ATHENA_TEST_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage),
        &config) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(athena_test_render_allocate(&pixels,
        ATHENA_TEST_RENDER_PIXEL_BYTES, 64u));
    ATHENA_TEST_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        ATHENA_TEST_RENDER_PIXEL_BYTES, 0u) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(athena_render_draw(&context, &frame, &target, 0) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE);
    ATHENA_TEST_CHECK(athena_render_readback(&context, &target) ==
        ATHENA_STATUS_INVALID_STATE);
    ATHENA_TEST_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    std::printf("athena reference image malformed-data smoke: success\n");
    return 0;
#undef ATHENA_TEST_CHECK
}
