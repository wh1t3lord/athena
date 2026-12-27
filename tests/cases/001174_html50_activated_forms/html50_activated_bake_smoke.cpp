#include "athena.h"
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

    bool write_bytes(const std::filesystem::path& path, const void* data, uint32_t size)
    {
        std::ofstream stream(path, std::ios::binary);
        stream.write(static_cast<const char*>(data), size);
        return stream.good();
    }

    bool write_crlf(const std::filesystem::path& input, const std::filesystem::path& output)
    {
        const std::vector<uint8_t> bytes = read_bytes(input);
        std::ofstream stream(output, std::ios::binary);
        for (size_t index = 0u; index < bytes.size(); ++index)
        {
            if (bytes[index] == static_cast<uint8_t>('\n') &&
                (index == 0u || bytes[index - 1u] != static_cast<uint8_t>('\r'))) stream.put('\r');
            stream.put(static_cast<char>(bytes[index]));
        }
        return stream.good();
    }
}

int main(int argc, char** argv)
{
#define HTML50_ACTIVATED_BAKE_CHECK(expression) do { \
    if (!(expression)) { \
        std::fprintf(stderr, "html5.0 activated bake check failed at line %d\n", __LINE__); \
        return 1; \
    } \
} while (false)
    if (argc != 5) return 1;
    const std::filesystem::path baker = argv[1];
    const std::filesystem::path input = argv[2];
    const std::filesystem::path golden = argv[3];
    const std::filesystem::path work = argv[4];
    std::error_code error;
    std::filesystem::create_directories(work, error);
    HTML50_ACTIVATED_BAKE_CHECK(!error);
    const std::vector<uint8_t> expected = read_bytes(golden);
    HTML50_ACTIVATED_BAKE_CHECK(!expected.empty());
    for (uint16_t iteration = 0u; iteration < 2u; ++iteration)
    {
        const std::filesystem::path output = work /
            (iteration == 0u ? "first.athb" : "second.athb");
        HTML50_ACTIVATED_BAKE_CHECK(athena_test_paths::invoke(baker, input / "activated.athbake",
            output, "--paint --viewport 640x480 --font-size 16") == 0);
        HTML50_ACTIVATED_BAKE_CHECK(read_bytes(output) == expected);
    }
    const char manifest[] =
        "html-profile html5.0\ncss-profile css3\n"
        "source resource embedded pixel.bmp\nsource css site.css\nsource html activated.html\n"
        "depends site.css pixel.bmp prefetch\n";
    HTML50_ACTIVATED_BAKE_CHECK(write_bytes(work / "reverse.athbake", manifest,
        static_cast<uint32_t>(sizeof(manifest) - 1u)));
    HTML50_ACTIVATED_BAKE_CHECK(write_crlf(input / "activated.html", work / "activated.html"));
    HTML50_ACTIVATED_BAKE_CHECK(write_crlf(input / "site.css", work / "site.css"));
    const std::vector<uint8_t> pixel = read_bytes(input / "pixel.bmp");
    HTML50_ACTIVATED_BAKE_CHECK(!pixel.empty() && write_bytes(work / "pixel.bmp",
        pixel.data(), static_cast<uint32_t>(pixel.size())));
    HTML50_ACTIVATED_BAKE_CHECK(athena_test_paths::invoke(baker, work / "reverse.athbake",
        work / "reverse.athb", "--paint --viewport 640x480 --font-size 16") == 0);
    HTML50_ACTIVATED_BAKE_CHECK(read_bytes(work / "reverse.athb") == expected);
    std::printf("html5.0 activated bake: repeated/reordered/CRLF identical: success\n");
    return 0;
}
