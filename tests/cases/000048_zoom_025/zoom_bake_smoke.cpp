#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "athena.h"
#include "../../support/render_test.h"
#include "../../support/path_test.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <vector>

namespace
{
    std::vector<uint8_t> read_bytes(const std::filesystem::path& path)
    {
        std::ifstream stream(path, std::ios::binary);
        return std::vector<uint8_t>(std::istreambuf_iterator<char>(stream),
            std::istreambuf_iterator<char>());
    }

    bool write_crlf(const std::filesystem::path& input,
        const std::filesystem::path& output)
    {
        const std::vector<uint8_t> bytes = read_bytes(input);
        std::ofstream stream(output, std::ios::binary);
        for (size_t index = 0u; index < bytes.size(); ++index)
        {
            if (bytes[index] == (uint8_t)'\n' &&
                (index == 0u || bytes[index - 1u] != (uint8_t)'\r')) stream.put('\r');
            stream.put((char)bytes[index]);
        }
        return stream.good();
    }

    int bake(const std::filesystem::path& baker, const std::filesystem::path& manifest,
        const std::filesystem::path& output, bool reverse)
    {
        const char* forward = "25,33,50,67,75,80,90,100,110,125,133,140,150,175,200,250,300,400,500";
        const char* backward = "500,400,300,250,200,175,150,140,133,125,110,100,90,80,75,67,50,33,25";
        char options[512];
        std::snprintf(options, sizeof(options),
            "--paint --viewport 640x480 --font-size 16 --zoom %s",
            reverse ? backward : forward);
        return athena_test_paths::invoke(baker, manifest, output, options);
    }
}

int main(int argc, char** argv)
{
#define BAKE_CHECK(expression) if (!(expression)) { \
    std::fprintf(stderr, "zoom bake check failed at line %d\n", __LINE__); return 1; } else ((void)0)
    if (argc != 5) return 1;
    const std::filesystem::path baker = argv[1];
    const std::filesystem::path input = argv[2];
    const std::vector<uint8_t> golden = read_bytes(argv[3]);
    const std::filesystem::path work = argv[4];
    BAKE_CHECK(golden.size() == 16064u);
    std::error_code error;
    std::filesystem::create_directories(work, error);
    BAKE_CHECK(!error);
    BAKE_CHECK(bake(baker, input / "zoom.athbake", work / "first.athb", false) == 0);
    BAKE_CHECK(bake(baker, input / "zoom.athbake", work / "second.athb", false) == 0);
    BAKE_CHECK(bake(baker, input / "zoom.athbake", work / "reverse.athb", true) == 0);
    BAKE_CHECK(read_bytes(work / "first.athb") == golden);
    BAKE_CHECK(read_bytes(work / "second.athb") == golden);
    BAKE_CHECK(read_bytes(work / "reverse.athb") == golden);
    const std::filesystem::path crlf = work / "crlf";
    std::filesystem::create_directories(crlf, error);
    BAKE_CHECK(!error);
    BAKE_CHECK(write_crlf(input / "index.html", crlf / "index.html"));
    BAKE_CHECK(write_crlf(input / "site.css", crlf / "site.css"));
    BAKE_CHECK(write_crlf(input / "zoom.athbake", crlf / "zoom.athbake"));
    std::filesystem::copy_file(input / "pixel.bmp", crlf / "pixel.bmp",
        std::filesystem::copy_options::overwrite_existing, error);
    BAKE_CHECK(!error);
    BAKE_CHECK(bake(baker, crlf / "zoom.athbake", work / "crlf.athb", false) == 0);
    BAKE_CHECK(read_bytes(work / "crlf.athb") == golden);
    ATHENA_ALIGNAS(64) uint8_t bytes[65536];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_test_paths::text first_path;
    BAKE_CHECK(athena_test_paths::path_text(work / "first.athb", first_path));
    BAKE_CHECK(athena_test_render_open(first_path.data, bytes,
        (uint32_t)sizeof(bytes), &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    BAKE_CHECK(package.read_calls == 2u && io.read_calls == 2u &&
        frame.layout.profile.viewport_width == 640u);
    athena_zoom_config_t zoom = athena_zoom_create();
    BAKE_CHECK(athena_zoom_set_percent(&zoom, 25u) == ATHENA_STATUS_SUCCESS);
    BAKE_CHECK(athena_paint_open_zoom(&package, 0, &zoom, &frame) ==
        ATHENA_STATUS_SUCCESS && frame.layout.profile.viewport_width == 2560u &&
        frame.layout.profile.viewport_height == 1920u);
    std::puts("zoom bake smoke: repeated, reversed, CRLF and two-read variants: success");
    return 0;
#undef BAKE_CHECK
}
