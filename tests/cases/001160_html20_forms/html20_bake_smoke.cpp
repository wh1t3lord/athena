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
                (index == 0u || bytes[index - 1u] != static_cast<uint8_t>('\r')))
                stream.put('\r');
            stream.put(static_cast<char>(bytes[index]));
        }
        return stream.good();
    }

    int bake(const std::filesystem::path& baker, const std::filesystem::path& manifest,
        const std::filesystem::path& output, const char* options)
    {
        return athena_test_paths::invoke(baker, manifest, output, options);
    }
}

int main(int argc, char** argv)
{
#define HTML20_BAKE_CHECK(expression) do { \
    if (!(expression)) { \
        std::fprintf(stderr, "html2.0 bake check failed at line %d\n", __LINE__); \
        return 1; \
    } \
} while (false)
    if (argc != 6) return 1;
    const std::filesystem::path baker = argv[1];
    const std::filesystem::path input = argv[2];
    const std::filesystem::path work = argv[5];
    const std::vector<uint8_t> golden = read_bytes(argv[3]);
    const std::vector<uint8_t> fallback = read_bytes(argv[4]);
    HTML20_BAKE_CHECK(!golden.empty() && !fallback.empty());
    std::error_code error;
    std::filesystem::create_directories(work, error);
    HTML20_BAKE_CHECK(!error);
    HTML20_BAKE_CHECK(bake(baker, input / "forms.athbake", work / "first.athb",
        "--paint --viewport 640x480 --font-size 16") == 0);
    HTML20_BAKE_CHECK(bake(baker, input / "forms.athbake", work / "second.athb",
        "--paint --viewport 640x480 --font-size 16") == 0);
    HTML20_BAKE_CHECK(read_bytes(work / "first.athb") == golden &&
        read_bytes(work / "second.athb") == golden);
    HTML20_BAKE_CHECK(write_text(work / "reverse.athbake",
        "html-profile html2.0\ncss-profile css3\nsource css site.css\nsource html index.html\n"));
    HTML20_BAKE_CHECK(std::filesystem::copy_file(input / "index.html", work / "index.html",
        std::filesystem::copy_options::overwrite_existing, error) == true && !error);
    HTML20_BAKE_CHECK(std::filesystem::copy_file(input / "site.css", work / "site.css",
        std::filesystem::copy_options::overwrite_existing, error) == true && !error);
    HTML20_BAKE_CHECK(bake(baker, work / "reverse.athbake", work / "reverse.athb",
        "--paint --viewport 640x480 --font-size 16") == 0);
    HTML20_BAKE_CHECK(read_bytes(work / "reverse.athb") == golden);
    const std::filesystem::path crlf = work / "crlf";
    std::filesystem::create_directories(crlf, error);
    HTML20_BAKE_CHECK(!error);
    HTML20_BAKE_CHECK(write_crlf(input / "index.html", crlf / "index.html"));
    HTML20_BAKE_CHECK(write_crlf(input / "site.css", crlf / "site.css"));
    HTML20_BAKE_CHECK(write_crlf(input / "forms.athbake", crlf / "forms.athbake"));
    HTML20_BAKE_CHECK(bake(baker, crlf / "forms.athbake", work / "crlf.athb",
        "--paint --viewport 640x480 --font-size 16") == 0);
    HTML20_BAKE_CHECK(read_bytes(work / "crlf.athb") == golden);
    HTML20_BAKE_CHECK(bake(baker, input / "fallback.athbake", work / "fallback.athb",
        "--paint --viewport 640x480 --font-size 16") == 0);
    HTML20_BAKE_CHECK(read_bytes(work / "fallback.athb") == fallback);

    HTML20_BAKE_CHECK(write_text(work / "strict.html",
        "<!DOCTYPE HTML PUBLIC \"-//IETF//DTD HTML 2.0 Strict//EN\">"
        "<title>Strict</title><p>Text</p>"));
    HTML20_BAKE_CHECK(write_text(work / "strict.athbake",
        "html-profile html2.0\ncss-profile css3\nsource html strict.html\nsource css site.css\n"));
    HTML20_BAKE_CHECK(bake(baker, work / "strict.athbake", work / "strict.athb", "--semantic") == 0);
    HTML20_BAKE_CHECK(write_text(work / "level1.html",
        "<!DOCTYPE HTML PUBLIC \"-//IETF//DTD HTML 2.0 Level 1//EN\">"
        "<title>Level 1</title><p>Text</p>"));
    HTML20_BAKE_CHECK(write_text(work / "level1.athbake",
        "html-profile html2.0\ncss-profile css3\nsource html level1.html\nsource css site.css\n"));
    HTML20_BAKE_CHECK(bake(baker, work / "level1.athbake", work / "level1.athb", "--semantic") == 0);
    HTML20_BAKE_CHECK(write_text(work / "raw-whitespace.html",
        "<title>A &lt; B</title \t>"
        "<form><input type=\"TEXT\" name=\"upper\"><textarea name=\"q\" rows=\"2\" cols=\"4\">Text</TEXTAREA \n></form>"
        "<!-- document structure -- \t>"));
    HTML20_BAKE_CHECK(write_text(work / "raw-whitespace.athbake",
        "html-profile html2.0\ncss-profile css3\nsource html raw-whitespace.html\nsource css site.css\n"));
    HTML20_BAKE_CHECK(bake(baker, work / "raw-whitespace.athbake",
        work / "raw-whitespace.athb", "--semantic") == 0);
    HTML20_BAKE_CHECK(write_text(work / "raw-whitespace-repeat.athbake",
        "html-profile html2.0\ncss-profile css3\nsource html raw-whitespace.html\nsource css site.css\n"));
    HTML20_BAKE_CHECK(bake(baker, work / "raw-whitespace-repeat.athbake",
        work / "raw-whitespace-repeat.athb", "--semantic") == 0);
    HTML20_BAKE_CHECK(read_bytes(work / "raw-whitespace.athb") ==
        read_bytes(work / "raw-whitespace-repeat.athb"));

    struct rejection
    {
        const char* name;
        const char* text;
    };
    static const rejection cases[] = {
        {"missing-title", "<p>Text</p>"},
        {"missing-img-src", "<title>T</title><img alt=\"x\">"},
        {"missing-input-name", "<title>T</title><form><input value=\"x\"></form>"},
        {"missing-hidden-name", "<title>T</title><form><input type=\"hidden\" value=\"x\"></form>"},
        {"missing-image-src", "<title>T</title><form><input type=\"image\" name=\"x\"></form>"},
        {"missing-checkbox-value", "<title>T</title><form><input type=\"checkbox\" name=\"x\"></form>"},
        {"missing-textarea-rows", "<title>T</title><form><textarea name=\"x\" cols=\"4\"></textarea></form>"},
        {"empty-select", "<title>T</title><form><select name=\"x\"></select></form>"},
        {"duplicate-anchor", "<title>T</title><a name=\"x\"></a><a name=\"x\"></a>"},
        {"nested-anchor", "<title>T</title><a href=\"x\"><a href=\"y\"></a></a>"},
        {"unlinked-ismap", "<title>T</title><img src=\"pixel.rgba\" ismap>"},
        {"multiple-radio", "<title>T</title><form><input type=\"radio\" name=\"g\" value=\"a\" checked><input type=\"radio\" name=\"g\" value=\"b\" checked></form>"},
        {"multiple-radio-outside-form", "<title>T</title><input type=\"radio\" name=\"g\" value=\"a\" checked><input type=\"radio\" name=\"g\" value=\"b\" checked>"},
        {"nested-form", "<title>T</title><form><form></form></form>"},
        {"unknown-input-type", "<title>T</title><form><input type=\"file\" name=\"x\"></form>"},
        {"unknown-attribute", "<title>T</title><p align=\"center\">Text</p>"},
        {"apos", "<title>&apos;</title>"},
        {"level1-form", "<!DOCTYPE HTML PUBLIC \"-//IETF//DTD HTML 2.0 Level 1//EN\"><title>T</title><form><input name=\"x\"></form>"},
        {"strict-xmp", "<!DOCTYPE HTML PUBLIC \"-//IETF//DTD HTML 2.0 Strict//EN\"><title>T</title><xmp>Text</xmp>"},
        {"strict-level1-plaintext", "<!DOCTYPE HTML PUBLIC \"-//IETF//DTD HTML 2.0 Strict Level 1//EN\"><title>T</title><plaintext>Text</plaintext>"},
        {"unclosed-form", "<title>T</title><form><input name=\"x\">"},
        {"bad-enctype", "<title>T</title><form enctype=\"text/plain\"><input name=\"x\"></form>"},
        {"missing-link-href", "<head><title>T</title><link rel=\"stylesheet\"></head><p>Text</p>"},
        {"select-text", "<title>T</title><form><select name=\"x\">text<option>A</select></form>"},
        {"unknown-doctype", "<!DOCTYPE HTML PUBLIC \"-//IETF//DTD HTML 3.0//EN\"><title>T</title><p>Text</p>"}
    };
    for (uint16_t index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index)
    {
        char filename[64];
        char manifest[80];
        const int name_result = std::snprintf(filename, sizeof(filename), "invalid-%02u.html", index);
        const int manifest_result = std::snprintf(manifest, sizeof(manifest), "invalid-%02u.athbake", index);
        HTML20_BAKE_CHECK(name_result > 0 && manifest_result > 0);
        HTML20_BAKE_CHECK(write_text(work / filename, cases[index].text));
        HTML20_BAKE_CHECK(write_text(work / manifest,
            "html-profile html2.0\ncss-profile css3\nsource html invalid.html\nsource css site.css\n"));
        const std::filesystem::path html = work / "invalid.html";
        HTML20_BAKE_CHECK(write_text(html, cases[index].text));
        std::filesystem::remove(work / "invalid.athb", error);
        HTML20_BAKE_CHECK(!error);
        if (bake(baker, work / manifest, work / "invalid.athb", "--semantic") == 0)
        {
            std::fprintf(stderr, "html2.0 invalid document accepted: %s\n", cases[index].name);
            return 1;
        }
        HTML20_BAKE_CHECK(!std::filesystem::exists(work / "invalid.athb"));
    }
    const unsigned char invalid_utf8[] = {0xC0u, 0xAFu};
    HTML20_BAKE_CHECK(write_bytes(work / "invalid-utf8.html", invalid_utf8,
        (uint32_t)sizeof(invalid_utf8)));
    HTML20_BAKE_CHECK(write_text(work / "invalid-utf8.athbake",
        "html-profile html2.0\ncss-profile css3\nsource html invalid-utf8.html\nsource css site.css\n"));
    std::filesystem::remove(work / "invalid-utf8.athb", error);
    HTML20_BAKE_CHECK(!error);
    HTML20_BAKE_CHECK(bake(baker, work / "invalid-utf8.athbake", work / "invalid-utf8.athb",
        "--semantic") != 0);
    HTML20_BAKE_CHECK(!std::filesystem::exists(work / "invalid-utf8.athb"));
    std::printf("html2.0 bake: deterministic, CRLF, strict/level/raw-end variants, 26 rejections: success\n");
    return 0;
#undef HTML20_BAKE_CHECK
}
