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
#include <initializer_list>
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
                (index == 0u || bytes[index - 1u] != static_cast<uint8_t>('\r')))
                stream.put('\r');
            stream.put(static_cast<char>(bytes[index]));
        }
        return stream.good();
    }
}

int main(int argc, char** argv)
{
#define HTML32_BAKE_CHECK(expression) do { \
    if (!(expression)) { \
        std::fprintf(stderr, "html3.2 bake check failed at line %d\n", __LINE__); \
        return 1; \
    } \
} while (false)
    if (argc != 5) return 1;
    const std::filesystem::path baker = argv[1];
    const std::filesystem::path input = argv[2];
    const std::filesystem::path golden_path = argv[3];
    const std::filesystem::path work = argv[4];
    const std::vector<uint8_t> golden = read_bytes(golden_path);
    HTML32_BAKE_CHECK(!golden.empty());
    std::error_code error;
    std::filesystem::create_directories(work, error);
    HTML32_BAKE_CHECK(!error);
    for (uint16_t iteration = 0u; iteration < 2u; ++iteration)
    {
        const std::filesystem::path output = work /
            (iteration == 0u ? "first.athb" : "second.athb");
        HTML32_BAKE_CHECK(athena_test_paths::invoke(baker, input / "tables.athbake", output,
            "--paint --viewport 640x480 --font-size 16") == 0);
        HTML32_BAKE_CHECK(read_bytes(output) == golden);
    }
    HTML32_BAKE_CHECK(write_text(work / "reverse.athbake",
        "html-profile html3.2\ncss-profile css3\nsource resource embedded pixel.rgba\nsource css site.css\nsource html index.html\ndepends index.html pixel.rgba prefetch\n"));
    std::filesystem::copy_file(input / "index.html", work / "index.html",
        std::filesystem::copy_options::overwrite_existing, error);
    HTML32_BAKE_CHECK(!error);
    std::filesystem::copy_file(input / "site.css", work / "site.css",
        std::filesystem::copy_options::overwrite_existing, error);
    HTML32_BAKE_CHECK(!error);
    std::filesystem::copy_file(input / "pixel.rgba", work / "pixel.rgba",
        std::filesystem::copy_options::overwrite_existing, error);
    HTML32_BAKE_CHECK(!error);
    HTML32_BAKE_CHECK(athena_test_paths::invoke(baker, work / "reverse.athbake",
        work / "reverse.athb", "--paint --viewport 640x480 --font-size 16") == 0);
    HTML32_BAKE_CHECK(read_bytes(work / "reverse.athb") == golden);
    const std::filesystem::path crlf = work / "crlf";
    std::filesystem::create_directories(crlf, error);
    HTML32_BAKE_CHECK(!error);
    for (const char* name : {"index.html", "site.css", "tables.athbake"})
        HTML32_BAKE_CHECK(write_crlf(input / name, crlf / name));
    std::filesystem::copy_file(input / "pixel.rgba", crlf / "pixel.rgba",
        std::filesystem::copy_options::overwrite_existing, error);
    HTML32_BAKE_CHECK(!error);
    HTML32_BAKE_CHECK(athena_test_paths::invoke(baker, crlf / "tables.athbake",
        work / "crlf.athb", "--paint --viewport 640x480 --font-size 16") == 0);
    HTML32_BAKE_CHECK(read_bytes(work / "crlf.athb") == golden);

    struct rejection { const char* name; const char* text; };
    static const rejection cases[] = {
        {"unclosed-table", "<title>T</title><table><tr><td>X"},
        {"no-rows", "<title>T</title><table></table>"},
        {"caption-after-row", "<title>T</title><table><tr><td>X</tr><caption>Y</caption></table>"},
        {"two-captions", "<title>T</title><table><caption>A</caption><caption>B</caption><tr><td>X</table>"},
        {"table-text", "<title>T</title><table>text<tr><td>X</table>"},
        {"row-text", "<title>T</title><table><tr>text<td>X</table>"},
        {"cell-outside", "<title>T</title><td>X</td>"},
        {"row-outside", "<title>T</title><tr><td>X</tr>"},
        {"zero-rowspan", "<title>T</title><table><tr><td rowspan=\"0\">X</table>"},
        {"zero-colspan", "<title>T</title><table><tr><td colspan=\"0\">X</table>"},
        {"large-colspan", "<title>T</title><table><tr><td colspan=\"256\">X</table>"},
        {"span-past-end", "<title>T</title><table><tr><td rowspan=\"2\">X</td></tr></table>"},
        {"nested-form", "<title>T</title><form><table><tr><td><form></form></td></tr></table></form>"},
        {"nextid", "<title>T</title><nextid n=\"1\">"},
        {"missing-applet-code", "<title>T</title><applet width=\"4\" height=\"4\"></applet>"},
        {"missing-applet-width", "<title>T</title><applet code=\"x\" height=\"4\"></applet>"},
        {"missing-area-alt", "<title>T</title><map><area href=\"x\"></map>"},
        {"missing-param-name", "<title>T</title><applet code=\"x\" width=\"4\" height=\"4\"><param value=\"y\"></applet>"},
        {"relative-basefont", "<title>T</title><basefont size=\"+1\">"},
        {"bad-color", "<title>T</title><font color=\"#GG0000\">X</font>"},
        {"apos", "<title>T</title>&apos;"},
        {"html20-doctype", "<!DOCTYPE HTML PUBLIC \"-//IETF//DTD HTML 2.0//EN\"><title>T</title>"},
        {"bad-font-size", "<title>T</title><font size=\"0\">X</font>"},
        {"missing-title", "<table><tr><td>X</table>"},
        {"table-summary", "<title>T</title><table summary=\"x\"><tr><td>X</table>"},
        {"bad-shape", "<title>T</title><map><area shape=\"default\" alt=\"x\"></map>"}
    };
    for (uint16_t index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index)
    {
        HTML32_BAKE_CHECK(write_text(work / "invalid.html", cases[index].text));
        HTML32_BAKE_CHECK(write_text(work / "invalid.athbake",
            "html-profile html3.2\ncss-profile css3\nsource html invalid.html\nsource css site.css\n"));
        std::filesystem::remove(work / "invalid.athb", error);
        HTML32_BAKE_CHECK(!error);
        if (athena_test_paths::invoke(baker, work / "invalid.athbake",
            work / "invalid.athb", "--paint") == 0)
        {
            std::fprintf(stderr, "html3.2 invalid document accepted: %s\n", cases[index].name);
            return 1;
        }
        HTML32_BAKE_CHECK(!std::filesystem::exists(work / "invalid.athb"));
    }
    const unsigned char invalid_utf8[] = {0xC0u, 0xAFu};
    HTML32_BAKE_CHECK(write_bytes(work / "invalid-utf8.html", invalid_utf8,
        (uint32_t)sizeof(invalid_utf8)));
    HTML32_BAKE_CHECK(write_text(work / "invalid-utf8.athbake",
        "html-profile html3.2\ncss-profile css3\nsource html invalid-utf8.html\nsource css site.css\n"));
    std::filesystem::remove(work / "invalid-utf8.athb", error);
    HTML32_BAKE_CHECK(!error);
    HTML32_BAKE_CHECK(athena_test_paths::invoke(baker, work / "invalid-utf8.athbake",
        work / "invalid-utf8.athb", "--semantic") != 0);
    HTML32_BAKE_CHECK(!std::filesystem::exists(work / "invalid-utf8.athb"));
    std::printf("html3.2 bake: deterministic, reversed, CRLF, 26 rejections: success\n");
    return 0;
#undef HTML32_BAKE_CHECK
}
