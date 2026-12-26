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
#define HTML401_BAKE_CHECK(expression) do { \
    if (!(expression)) { \
        std::fprintf(stderr, "html4.01 bake check failed at line %d\n", __LINE__); \
        return 1; \
    } \
} while (false)
    if (argc != 7) return 1;
    const std::filesystem::path baker = argv[1];
    const std::filesystem::path input = argv[2];
    const std::filesystem::path goldens[] = {
        std::filesystem::path(argv[3]), std::filesystem::path(argv[4]),
        std::filesystem::path(argv[5])
    };
    const char* const names[] = {"strict", "transitional", "frameset"};
    const std::filesystem::path work = argv[6];
    std::error_code error;
    std::filesystem::create_directories(work, error);
    HTML401_BAKE_CHECK(!error);
    for (uint16_t profile = 0u; profile < 3u; ++profile)
    {
        const std::vector<uint8_t> golden = read_bytes(goldens[profile]);
        HTML401_BAKE_CHECK(!golden.empty());
        for (uint16_t iteration = 0u; iteration < 2u; ++iteration)
        {
            const std::filesystem::path output = work /
                (iteration == 0u ? "first.athb" : "second.athb");
            HTML401_BAKE_CHECK(athena_test_paths::invoke(baker,
                input / (std::filesystem::path(names[profile]) += ".athbake"), output,
                "--paint --viewport 640x480 --font-size 16") == 0);
            HTML401_BAKE_CHECK(read_bytes(output) == golden);
        }
        char manifest[512];
        int length;
        if (profile == 0u)
            length = std::snprintf(manifest, sizeof(manifest),
                "html-profile html4.01\ncss-profile css3\nsource resource embedded pixel.rgba\nsource css site.css\nsource html %s.html\ndepends %s.html pixel.rgba prefetch\n",
                names[profile], names[profile]);
        else
            length = std::snprintf(manifest, sizeof(manifest),
                "html-profile html4.01\ncss-profile css3\nsource css site.css\nsource html %s.html\n",
                names[profile]);
        HTML401_BAKE_CHECK(length > 0 && static_cast<size_t>(length) < sizeof(manifest));
        HTML401_BAKE_CHECK(write_text(work / "reverse.athbake", manifest));
        for (const char* suffix : {".html", ".css", ".rgba"})
        {
            const char* source = suffix[1] == 'h' ? names[profile] :
                suffix[1] == 'c' ? "site" : "pixel";
            std::filesystem::copy_file(input / (std::filesystem::path(source) += suffix),
                work / (std::filesystem::path(source) += suffix),
                std::filesystem::copy_options::overwrite_existing, error);
            HTML401_BAKE_CHECK(!error);
        }
        HTML401_BAKE_CHECK(athena_test_paths::invoke(baker, work / "reverse.athbake",
            work / "reverse.athb", "--paint --viewport 640x480 --font-size 16") == 0);
        HTML401_BAKE_CHECK(read_bytes(work / "reverse.athb") == golden);
        const std::filesystem::path crlf = work / "crlf";
        std::filesystem::create_directories(crlf, error);
        HTML401_BAKE_CHECK(!error);
        const std::filesystem::path source_html = std::filesystem::path(names[profile]) += ".html";
        const std::filesystem::path source_manifest = std::filesystem::path(names[profile]) += ".athbake";
        for (const std::filesystem::path& name : {source_html, source_manifest,
            std::filesystem::path("site.css")})
            HTML401_BAKE_CHECK(write_crlf(input / name, crlf / name));
        std::filesystem::copy_file(input / "pixel.rgba", crlf / "pixel.rgba",
            std::filesystem::copy_options::overwrite_existing, error);
        HTML401_BAKE_CHECK(!error);
        HTML401_BAKE_CHECK(athena_test_paths::invoke(baker, crlf / source_manifest,
            work / "crlf.athb", "--paint --viewport 640x480 --font-size 16") == 0);
        HTML401_BAKE_CHECK(read_bytes(work / "crlf.athb") == golden);
    }

    struct rejection { const char* name; const char* profile; const char* text; };
    static const rejection cases[] = {
        {"html20-doctype", "strict", "<!DOCTYPE HTML PUBLIC \"-//IETF//DTD HTML 2.0//EN\"><html><head><title>T</title></head><body></body></html>"},
        {"deprecated-font", "strict", "<html><head><title>T</title></head><body><font>X</font></body></html>"},
        {"paragraph-align", "strict", "<html><head><title>T</title></head><body><p align=\"center\">X</p></body></html>"},
        {"body-color", "strict", "<html><head><title>T</title></head><body bgcolor=\"#FFFFFF\"></body></html>"},
        {"table-align", "strict", "<html><head><title>T</title></head><body><table align=\"center\"><tr><td>X</table></body></html>"},
        {"duplicate-id", "strict", "<html><head><title>T</title></head><body><p id=\"x\">A</p><p id=\"x\">B</p></body></html>"},
        {"optgroup-label", "strict", "<html><head><title>T</title></head><body><form><select name=\"x\"><optgroup><option>X</select></form></body></html>"},
        {"bdo-dir", "strict", "<html><head><title>T</title></head><body><bdo>X</bdo></body></html>"},
        {"script-type", "strict", "<html><head><title>T</title><script>X</script></head><body></body></html>"},
        {"style-type", "strict", "<html><head><title>T</title><style>p{color:#000000}</style></head><body></body></html>"},
        {"param-name", "strict", "<html><head><title>T</title></head><body><object><param value=\"x\"></object></body></html>"},
        {"button-type", "strict", "<html><head><title>T</title></head><body><button type=\"bad\">X</button></body></html>"},
        {"input-type", "strict", "<html><head><title>T</title></head><body><form><input name=\"x\" type=\"bad\"></form></body></html>"},
        {"empty-table", "strict", "<html><head><title>T</title></head><body><table></table></body></html>"},
        {"caption-after-row", "strict", "<html><head><title>T</title></head><body><table><tr><td>X</tr><caption>Y</caption></table></body></html>"},
        {"column-after-row", "strict", "<html><head><title>T</title></head><body><table><tr><td>X</tr><col></table></body></html>"},
        {"section-caption", "strict", "<html><head><title>T</title></head><body><table><tbody><caption>X</caption><tr><td>Y</tbody></table></body></html>"},
        {"empty-tbody", "strict", "<html><head><title>T</title></head><body><table><tbody></tbody></table></body></html>"},
        {"two-thead", "strict", "<html><head><title>T</title></head><body><table><thead><tr><td>A</thead><thead><tr><td>B</thead><tbody><tr><td>C</tbody></table></body></html>"},
        {"foot-after-body", "strict", "<html><head><title>T</title></head><body><table><tbody><tr><td>A</tbody><tfoot><tr><td>B</tfoot></table></body></html>"},
        {"head-after-body", "strict", "<html><head><title>T</title></head><body><table><tbody><tr><td>A</tbody><thead><tr><td>B</thead></table></body></html>"},
        {"span-across-groups", "strict", "<html><head><title>T</title></head><body><table><tbody><tr><td rowspan=\"2\">A</tbody><tbody><tr><td>B</tbody></table></body></html>"},
        {"zero-rowspan", "strict", "<html><head><title>T</title></head><body><table><tr><td rowspan=\"0\">X</table></body></html>"},
        {"zero-colspan", "strict", "<html><head><title>T</title></head><body><table><tr><td colspan=\"0\">X</table></body></html>"},
        {"bad-frame", "strict", "<html><head><title>T</title></head><body><table frame=\"bad\"><tr><td>X</table></body></html>"},
        {"bad-rules", "strict", "<html><head><title>T</title></head><body><table rules=\"bad\"><tr><td>X</table></body></html>"},
        {"bad-scope", "strict", "<html><head><title>T</title></head><body><table><tr><th scope=\"bad\">X</table></body></html>"},
        {"nested-form", "strict", "<html><head><title>T</title></head><body><form><table><tr><td><form></form></td></tr></table></form></body></html>"},
        {"unknown-attribute", "strict", "<html><head><title>T</title></head><body><p unknown=\"x\">X</p></body></html>"},
        {"missing-img-alt", "strict", "<html><head><title>T</title></head><body><img src=\"pixel.rgba\"></body></html>"},
        {"missing-form-action", "strict", "<html><head><title>T</title></head><body><form><input name=\"x\"></form></body></html>"},
        {"missing-area-alt", "strict", "<html><head><title>T</title></head><body><map name=\"x\"><area href=\"next\"></map></body></html>"},
        {"missing-fieldset-legend", "strict", "<html><head><title>T</title></head><body><fieldset><p>X</p></fieldset></body></html>"},
        {"bad-direction", "transitional", "<!DOCTYPE HTML PUBLIC \"-//W3C//DTD HTML 4.01 Transitional//EN\"><html><head><title>T</title></head><body><p dir=\"up\">X</p></body></html>"},
        {"bad-applet-width", "transitional", "<!DOCTYPE HTML PUBLIC \"-//W3C//DTD HTML 4.01 Transitional//EN\"><html><head><title>T</title></head><body><applet code=\"x\" width=\"bad\" height=\"4\"></applet></body></html>"},
        {"root-body", "frameset", "<!DOCTYPE HTML PUBLIC \"-//W3C//DTD HTML 4.01 Frameset//EN\"><html><head><title>T</title></head><body><p>X</p></body></html>"},
        {"empty-frameset", "frameset", "<!DOCTYPE HTML PUBLIC \"-//W3C//DTD HTML 4.01 Frameset//EN\"><html><head><title>T</title></head><frameset></frameset></html>"},
        {"noframes-before-frame", "frameset", "<!DOCTYPE HTML PUBLIC \"-//W3C//DTD HTML 4.01 Frameset//EN\"><html><head><title>T</title></head><frameset><noframes><body>X</body></noframes><frame src=\"x\"></frameset></html>"}
    };
    for (uint16_t index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index)
    {
        char manifest[128];
        HTML401_BAKE_CHECK(write_text(work / "invalid.html", cases[index].text));
        const int length = std::snprintf(manifest, sizeof(manifest),
            "html-profile html4.01\ncss-profile css3\nsource html invalid.html\nsource css site.css\n");
        HTML401_BAKE_CHECK(length > 0 && static_cast<size_t>(length) < sizeof(manifest) &&
            write_text(work / "invalid.athbake", manifest));
        std::filesystem::copy_file(input / "site.css", work / "site.css",
            std::filesystem::copy_options::overwrite_existing, error);
        HTML401_BAKE_CHECK(!error);
        std::filesystem::remove(work / "invalid.athb", error);
        HTML401_BAKE_CHECK(!error);
        if (athena_test_paths::invoke(baker, work / "invalid.athbake",
            work / "invalid.athb", "--paint") == 0)
        {
            std::fprintf(stderr, "html4.01 invalid document accepted: %s\n", cases[index].name);
            return 1;
        }
        HTML401_BAKE_CHECK(!std::filesystem::exists(work / "invalid.athb"));
    }
    const unsigned char invalid_utf8[] = {0xC0u, 0xAFu};
    HTML401_BAKE_CHECK(write_bytes(work / "invalid-utf8.html", invalid_utf8,
        (uint32_t)sizeof(invalid_utf8)));
    HTML401_BAKE_CHECK(write_text(work / "invalid-utf8.athbake",
        "html-profile html4.01\ncss-profile css3\nsource html invalid-utf8.html\nsource css site.css\n"));
    std::filesystem::remove(work / "invalid-utf8.athb", error);
    HTML401_BAKE_CHECK(!error);
    HTML401_BAKE_CHECK(athena_test_paths::invoke(baker, work / "invalid-utf8.athbake",
        work / "invalid-utf8.athb", "--semantic") != 0);
    HTML401_BAKE_CHECK(!std::filesystem::exists(work / "invalid-utf8.athb"));
    std::printf("html4.01 bake: three deterministic profiles, reversed, CRLF, 38 rejections: success\n");
    return 0;
#undef HTML401_BAKE_CHECK
}
