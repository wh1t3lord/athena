#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "athena.h"
#include "../../support/render_test.h"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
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
            if ((bytes[index] == (uint8_t)'\n') &&
                ((index == 0u) || (bytes[index - 1u] != (uint8_t)'\r')))
            {
                stream.put('\r');
            }
            stream.put((char)bytes[index]);
        }
        return stream.good();
    }

    int bake(const std::filesystem::path& baker, const std::filesystem::path& manifest,
        const std::filesystem::path& output)
    {
        std::string command = "\"" + baker.string() + "\" --manifest \"" +
            manifest.string() + "\" --output \"" + output.string() +
            "\" --paint --viewport 640x480 --font-size 16";
#if defined(_WIN32)
        command = "\"" + command + "\"";
#endif
        return std::system(command.c_str());
    }
}

int main(int argc, char** argv)
{
#define ATHENA_TEST_CHECK(expression) if (!(expression)) { \
    std::fprintf(stderr, "source-to-pixel bake check failed at line %d\n", __LINE__); \
    return 1; } else ((void)0)
    if (argc != 5) return 1;
    const std::filesystem::path baker = argv[1];
    const std::filesystem::path input = argv[2];
    const std::filesystem::path work = argv[4];
    const std::vector<uint8_t> golden = read_bytes(argv[3]);
    ATHENA_TEST_CHECK(golden.size() == 3008u && athena_bake_content_id(golden.data(),
        (uint32_t)golden.size()) == 0x564C3601u);
    std::error_code error;
    std::filesystem::create_directories(work, error);
    ATHENA_TEST_CHECK(!error);
    ATHENA_TEST_CHECK(bake(baker, input / "source-to-pixel.athbake",
        work / "first.athb") == 0);
    ATHENA_TEST_CHECK(bake(baker, input / "source-to-pixel.athbake",
        work / "second.athb") == 0);
    ATHENA_TEST_CHECK(bake(baker, input / "source-to-pixel-reverse.athbake",
        work / "reverse.athb") == 0);
    const std::filesystem::path crlf = work / "crlf";
    std::filesystem::create_directories(crlf, error);
    ATHENA_TEST_CHECK(!error);
    ATHENA_TEST_CHECK(write_crlf(input / "index.html", crlf / "index.html"));
    ATHENA_TEST_CHECK(write_crlf(input / "site.css", crlf / "site.css"));
    ATHENA_TEST_CHECK(write_crlf(input / "source-to-pixel.athbake",
        crlf / "source-to-pixel.athbake"));
    ATHENA_TEST_CHECK(bake(baker, crlf / "source-to-pixel.athbake",
        work / "crlf.athb") == 0);
    ATHENA_TEST_CHECK(read_bytes(work / "first.athb") == golden);
    ATHENA_TEST_CHECK(read_bytes(work / "second.athb") == golden);
    ATHENA_TEST_CHECK(read_bytes(work / "reverse.athb") == golden);
    ATHENA_TEST_CHECK(read_bytes(work / "crlf.athb") == golden);
    ATHENA_ALIGNAS(64) uint8_t bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    ATHENA_TEST_CHECK(athena_test_render_open((work / "first.athb").string().c_str(),
        bytes, (uint32_t)sizeof(bytes), &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(package.read_calls == 2u && io.read_calls == 2u &&
        frame.commands.count == 3u && frame.batches.count == 1u &&
        frame.clips.count == 1u && frame.layout.texts.count == 0u);
    std::printf("athena source-to-pixel bake smoke: success\n");
    return 0;
#undef ATHENA_TEST_CHECK
}
