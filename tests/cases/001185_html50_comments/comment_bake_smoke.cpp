#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "athena.h"
#include "../../support/path_test.h"

#include <cstdio>
#include <cstring>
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
#define COMMENT_BAKE_CHECK(expression) do { \
    if (!(expression)) { \
        std::fprintf(stderr, "comment bake check failed at line %d\n", __LINE__); \
        return 1; \
    } \
} while (false)
    if (argc != 5) return 1;
    const std::filesystem::path baker = argv[1];
    const std::filesystem::path input = argv[2];
    const std::vector<uint8_t> golden = read_bytes(argv[3]);
    const std::filesystem::path work = argv[4];
    std::error_code error;
    std::filesystem::create_directories(work, error);
    COMMENT_BAKE_CHECK(!error && !golden.empty());
    for (uint16_t iteration = 0u; iteration < 2u; ++iteration)
    {
        const std::filesystem::path output = work /
            (iteration == 0u ? "first.athb" : "second.athb");
        COMMENT_BAKE_CHECK(athena_test_paths::invoke(baker, input / "comment.athbake", output,
            "--paint --viewport 640x480 --font-size 16 --html5-fragment html") == 0);
        COMMENT_BAKE_CHECK(read_bytes(output) == golden);
    }
    const char reverse_text[] =
        "html-profile html5.0\ncss-profile css3\nsource css site.css\n"
        "source html comment.html\nhtml5-comments\n";
    COMMENT_BAKE_CHECK(write_bytes(work / "reverse.athbake", reverse_text,
        (uint32_t)(sizeof(reverse_text) - 1u)));
    for (const char* name : {"comment.html", "site.css"})
        std::filesystem::copy_file(input / name, work / name,
            std::filesystem::copy_options::overwrite_existing, error);
    COMMENT_BAKE_CHECK(!error);
    COMMENT_BAKE_CHECK(athena_test_paths::invoke(baker, work / "reverse.athbake",
        work / "reverse.athb", "--paint --viewport 640x480 --font-size 16 --html5-fragment html") == 0);
    COMMENT_BAKE_CHECK(read_bytes(work / "reverse.athb") == golden);
    const std::filesystem::path crlf = work / "crlf";
    std::filesystem::create_directories(crlf, error);
    COMMENT_BAKE_CHECK(!error);
    for (const char* name : {"comment.html", "comment.athbake", "site.css"})
        COMMENT_BAKE_CHECK(write_crlf(input / name, crlf / name));
    COMMENT_BAKE_CHECK(athena_test_paths::invoke(baker, crlf / "comment.athbake",
        work / "crlf.athb", "--paint --viewport 640x480 --font-size 16 --html5-fragment html") == 0);
    COMMENT_BAKE_CHECK(read_bytes(work / "crlf.athb") == golden);
    return 0;
}
