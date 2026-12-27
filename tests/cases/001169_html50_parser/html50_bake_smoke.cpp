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

    bool write_text(const std::filesystem::path& path, const char* text)
    {
        return write_bytes(path, text, static_cast<uint32_t>(std::strlen(text)));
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
#define HTML50_BAKE_CHECK(expression) do { \
    if (!(expression)) { \
        std::fprintf(stderr, "html5.0 bake check failed at line %d\n", __LINE__); \
        return 1; \
    } \
} while (false)
    if (argc != 8) return 1;
    const std::filesystem::path baker = argv[1];
    const std::filesystem::path input = argv[2];
    const std::filesystem::path goldens[] = {
        std::filesystem::path(argv[3]), std::filesystem::path(argv[4]),
        std::filesystem::path(argv[5]), std::filesystem::path(argv[6])
    };
    const char* const names[] = {"index", "implied", "recovery", "tokens"};
    const std::filesystem::path work = argv[7];
    std::error_code error;
    std::filesystem::create_directories(work, error);
    HTML50_BAKE_CHECK(!error);
    for (uint16_t profile = 0u; profile < 4u; ++profile)
    {
        const std::vector<uint8_t> golden = read_bytes(goldens[profile]);
        HTML50_BAKE_CHECK(!golden.empty());
        for (uint16_t iteration = 0u; iteration < 2u; ++iteration)
        {
            const std::filesystem::path output = work /
                (iteration == 0u ? "first.athb" : "second.athb");
            HTML50_BAKE_CHECK(athena_test_paths::invoke(baker,
                input / (std::filesystem::path(names[profile]) += ".athbake"), output,
                "--paint --viewport 640x480 --font-size 16") == 0);
            HTML50_BAKE_CHECK(read_bytes(output) == golden);
        }
        char manifest[512];
        const int length = std::snprintf(manifest, sizeof(manifest),
            profile == 0u ?
                "html-profile html5.0\ncss-profile css3\nsource resource embedded pixel.rgba\nsource css site.css\nsource html %s.html\ndepends %s.html pixel.rgba prefetch\n" :
                "html-profile html5.0\ncss-profile css3\nsource css site.css\nsource html %s.html\n",
            names[profile], names[profile]);
        HTML50_BAKE_CHECK(length > 0 && static_cast<size_t>(length) < sizeof(manifest));
        HTML50_BAKE_CHECK(write_text(work / "reverse.athbake", manifest));
        for (const char* suffix : {".html", ".css", ".rgba"})
        {
            const char* source = suffix[1] == 'h' ? names[profile] :
                suffix[1] == 'c' ? "site" : "pixel";
            std::filesystem::copy_file(input / (std::filesystem::path(source) += suffix),
                work / (std::filesystem::path(source) += suffix),
                std::filesystem::copy_options::overwrite_existing, error);
            HTML50_BAKE_CHECK(!error);
        }
        HTML50_BAKE_CHECK(athena_test_paths::invoke(baker, work / "reverse.athbake",
            work / "reverse.athb", "--paint --viewport 640x480 --font-size 16") == 0);
        HTML50_BAKE_CHECK(read_bytes(work / "reverse.athb") == golden);
        const std::filesystem::path crlf = work / "crlf";
        std::filesystem::create_directories(crlf, error);
        HTML50_BAKE_CHECK(!error);
        const std::filesystem::path source_html = std::filesystem::path(names[profile]) += ".html";
        const std::filesystem::path source_manifest = std::filesystem::path(names[profile]) += ".athbake";
        for (const std::filesystem::path& name : {source_html, source_manifest,
            std::filesystem::path("site.css")})
            HTML50_BAKE_CHECK(write_crlf(input / name, crlf / name));
        std::filesystem::copy_file(input / "pixel.rgba", crlf / "pixel.rgba",
            std::filesystem::copy_options::overwrite_existing, error);
        HTML50_BAKE_CHECK(!error);
        HTML50_BAKE_CHECK(athena_test_paths::invoke(baker, crlf / source_manifest,
            work / "crlf.athb", "--paint --viewport 640x480 --font-size 16") == 0);
        HTML50_BAKE_CHECK(read_bytes(work / "crlf.athb") == golden);
    }
    HTML50_BAKE_CHECK(write_text(work / "recovery.html",
        "<!DOCTYPE html><div/>x<!--><p><b><i></b></i><table><tr><td>X"));
    HTML50_BAKE_CHECK(write_text(work / "recovery.athbake",
        "html-profile html5.0\ncss-profile css3\nsource html recovery.html\nsource css site.css\n"));
    std::filesystem::copy_file(input / "site.css", work / "site.css",
        std::filesystem::copy_options::overwrite_existing, error);
    HTML50_BAKE_CHECK(!error);
    HTML50_BAKE_CHECK(athena_test_paths::invoke(baker, work / "recovery.athbake",
        work / "recovery.athb", "--paint") == 0);
    const unsigned char invalid_utf8[] = {0xC0u, 0xAFu};
    HTML50_BAKE_CHECK(write_bytes(work / "invalid-utf8.html", invalid_utf8,
        (uint32_t)sizeof(invalid_utf8)));
    HTML50_BAKE_CHECK(write_text(work / "invalid-utf8.athbake",
        "html-profile html5.0\ncss-profile css3\nsource html invalid-utf8.html\nsource css site.css\n"));
    std::filesystem::remove(work / "invalid-utf8.athb", error);
    HTML50_BAKE_CHECK(!error);
    HTML50_BAKE_CHECK(athena_test_paths::invoke(baker, work / "invalid-utf8.athbake",
        work / "invalid-utf8.athb", "--semantic") != 0);
    HTML50_BAKE_CHECK(!std::filesystem::exists(work / "invalid-utf8.athb"));
    const unsigned char nul[] = {'a', 0u, 'b'};
    HTML50_BAKE_CHECK(write_bytes(work / "nul.html", nul, (uint32_t)sizeof(nul)));
    HTML50_BAKE_CHECK(write_text(work / "nul.athbake",
        "html-profile html5.0\ncss-profile css3\nsource html nul.html\nsource css site.css\n"));
    std::filesystem::remove(work / "nul.athb", error);
    HTML50_BAKE_CHECK(!error);
    HTML50_BAKE_CHECK(athena_test_paths::invoke(baker, work / "nul.athbake",
        work / "nul.athb", "--semantic") != 0);
    HTML50_BAKE_CHECK(!std::filesystem::exists(work / "nul.athb"));
    std::printf("html5.0 bake: four deterministic profiles, reversed, CRLF, recovery, malformed UTF-8/NUL rejection: success\n");
    return 0;
#undef HTML50_BAKE_CHECK
}
