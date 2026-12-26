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
#define XHTML_BAKE_CHECK(expression) do { \
    if (!(expression)) { \
        std::fprintf(stderr, "xhtml bake check failed at line %d\n", __LINE__); \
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
    const char* const names[] = {"strict", "transitional", "frameset", "xhtml11"};
    const std::filesystem::path work = argv[7];
    std::error_code error;
    std::filesystem::create_directories(work, error);
    XHTML_BAKE_CHECK(!error);
    for (uint16_t profile = 0u; profile < 4u; ++profile)
    {
        const std::vector<uint8_t> golden = read_bytes(goldens[profile]);
        XHTML_BAKE_CHECK(!golden.empty());
        for (uint16_t iteration = 0u; iteration < 2u; ++iteration)
        {
            const std::filesystem::path output = work /
                (iteration == 0u ? "first.athb" : "second.athb");
            XHTML_BAKE_CHECK(athena_test_paths::invoke(baker,
                input / (std::filesystem::path(names[profile]) += ".athbake"), output,
                "--paint --viewport 640x480 --font-size 16") == 0);
            XHTML_BAKE_CHECK(read_bytes(output) == golden);
        }
        char manifest[512];
        const int length = std::snprintf(manifest, sizeof(manifest),
            profile == 3u ?
                "html-profile xhtml1.1\ncss-profile css3\nsource css site.css\nsource html %s.html\n" :
                (profile == 0u ?
                    "html-profile xhtml1.0\ncss-profile css3\nsource resource embedded pixel.rgba\nsource css site.css\nsource html %s.html\ndepends %s.html pixel.rgba prefetch\n" :
                    "html-profile xhtml1.0\ncss-profile css3\nsource css site.css\nsource html %s.html\n"),
            names[profile], names[profile]);
        XHTML_BAKE_CHECK(length > 0 && static_cast<size_t>(length) < sizeof(manifest));
        XHTML_BAKE_CHECK(write_text(work / "reverse.athbake", manifest));
        for (const char* suffix : {".html", ".css", ".rgba"})
        {
            const char* source = suffix[1] == 'h' ? names[profile] :
                suffix[1] == 'c' ? "site" : "pixel";
            std::filesystem::copy_file(input / (std::filesystem::path(source) += suffix),
                work / (std::filesystem::path(source) += suffix),
                std::filesystem::copy_options::overwrite_existing, error);
            XHTML_BAKE_CHECK(!error);
        }
        XHTML_BAKE_CHECK(athena_test_paths::invoke(baker, work / "reverse.athbake",
            work / "reverse.athb", "--paint --viewport 640x480 --font-size 16") == 0);
        XHTML_BAKE_CHECK(read_bytes(work / "reverse.athb") == golden);
        const std::filesystem::path crlf = work / "crlf";
        std::filesystem::create_directories(crlf, error);
        XHTML_BAKE_CHECK(!error);
        const std::filesystem::path source_html = std::filesystem::path(names[profile]) += ".html";
        const std::filesystem::path source_manifest = std::filesystem::path(names[profile]) += ".athbake";
        for (const std::filesystem::path& name : {source_html, source_manifest,
            std::filesystem::path("site.css")})
            XHTML_BAKE_CHECK(write_crlf(input / name, crlf / name));
        std::filesystem::copy_file(input / "pixel.rgba", crlf / "pixel.rgba",
            std::filesystem::copy_options::overwrite_existing, error);
        XHTML_BAKE_CHECK(!error);
        XHTML_BAKE_CHECK(athena_test_paths::invoke(baker, crlf / source_manifest,
            work / "crlf.athb", "--paint --viewport 640x480 --font-size 16") == 0);
        XHTML_BAKE_CHECK(read_bytes(work / "crlf.athb") == golden);
    }

    struct rejection { const char* name; const char* text; uint8_t xhtml11; };
    static const rejection cases[] = {
        {"raw-missing-namespace", "<?xml version=\"1.0\"?><!DOCTYPE html PUBLIC \"-//W3C//DTD XHTML 1.0 Strict//EN\" \"http://www.w3.org/TR/xhtml1/DTD/xhtml1-strict.dtd\"><html><head><title>T</title></head><body /></html>", 0u},
        {"raw-wrong-namespace", "<!DOCTYPE html PUBLIC \"-//W3C//DTD XHTML 1.0 Strict//EN\" \"http://www.w3.org/TR/xhtml1/DTD/xhtml1-strict.dtd\"><html xmlns=\"urn:wrong\"><head><title>T</title></head><body /></html>", 0u},
        {"raw-nested-namespace", "<!DOCTYPE html PUBLIC \"-//W3C//DTD XHTML 1.0 Strict//EN\" \"http://www.w3.org/TR/xhtml1/DTD/xhtml1-strict.dtd\"><html xmlns=\"http://www.w3.org/1999/xhtml\"><head><title>T</title></head><body xmlns=\"http://www.w3.org/1999/xhtml\" /></html>", 0u},
        {"raw-missing-doctype", "<html xmlns=\"http://www.w3.org/1999/xhtml\"><head><title>T</title></head><body /></html>", 0u},
        {"raw-html401-doctype", "<!DOCTYPE HTML PUBLIC \"-//W3C//DTD HTML 4.01//EN\"><html xmlns=\"http://www.w3.org/1999/xhtml\"><head><title>T</title></head><body /></html>", 0u},
        {"raw-wrong-system-id", "<!DOCTYPE html PUBLIC \"-//W3C//DTD XHTML 1.0 Strict//EN\" \"xhtml1-strict.dtd\"><html xmlns=\"http://www.w3.org/1999/xhtml\"><head><title>T</title></head><body /></html>", 0u},
        {"raw-xhtml10-as-11", "<!DOCTYPE html PUBLIC \"-//W3C//DTD XHTML 1.0 Strict//EN\" \"http://www.w3.org/TR/xhtml1/DTD/xhtml1-strict.dtd\"><html xmlns=\"http://www.w3.org/1999/xhtml\"><head><title>T</title></head><body /></html>", 1u},
        {"raw-prefixed-root", "<!DOCTYPE html PUBLIC \"-//W3C//DTD XHTML 1.0 Strict//EN\" \"http://www.w3.org/TR/xhtml1/DTD/xhtml1-strict.dtd\"><xhtml:html xmlns:xhtml=\"http://www.w3.org/1999/xhtml\"><head><title>T</title></head><body /></xhtml:html>", 0u},
        {"upper-element", "<P>X</P>", 0u},
        {"upper-attribute", "<p ID=\"x\">X</p>", 0u},
        {"upper-enumerated", "<p dir=\"LTR\">X</p>", 0u},
        {"mismatched-end", "<p>X</span></p>", 0u},
        {"missing-end", "<p>X", 0u},
        {"void-missing-end", "<br>", 0u},
        {"unquoted-attribute", "<p id=x>X</p>", 0u},
        {"minimized-attribute", "<form action=\"x\"><input name=\"x\" disabled /></form>", 0u},
        {"empty-boolean", "<form action=\"x\"><input name=\"x\" disabled=\"\" /></form>", 0u},
        {"wrong-boolean", "<form action=\"x\"><input name=\"x\" disabled=\"true\" /></form>", 0u},
        {"duplicate-attribute", "<p id=\"x\" id=\"y\">X</p>", 0u},
        {"duplicate-id", "<p id=\"x\">A</p><p id=\"x\">B</p>", 0u},
        {"invalid-id", "<p id=\"1bad\">X</p>", 0u},
        {"unknown-entity", "<p>&unknown;</p>", 0u},
        {"unterminated-entity", "<p>&amp</p>", 0u},
        {"upper-hex-marker", "<p>&#X41;</p>", 0u},
        {"upper-hex-digit", "<p>&#x3A9;</p>", 0u},
        {"nul-reference", "<p>&#0;</p>", 0u},
        {"surrogate-reference", "<p>&#xD800;</p>", 0u},
        {"noncharacter-reference", "<p>&#xFFFF;</p>", 0u},
        {"form-feed", "<p>A\fB</p>", 0u},
        {"raw-script-less-than", "<script type=\"text/javascript\">if (1 < 2) {}</script>", 0u},
        {"raw-style-less-than", "<style type=\"text/css\">p < q { color: #000000; }</style>", 0u},
        {"unterminated-cdata", "<p><![CDATA[X</p>", 0u},
        {"raw-cdata-close", "<p>X]]>Y</p>", 0u},
        {"comment-double-dash", "<!-- bad -- comment --><p>X</p>", 0u},
        {"reserved-pi", "<?xml version=\"1.1\"?><p>X</p>", 0u},
        {"nested-anchor", "<p><a href=\"x\"><span><a href=\"y\">X</a></span></a></p>", 0u},
        {"nested-pre-exclusion", "<pre><span><big>X</big></span></pre>", 0u},
        {"nested-button-control", "<button><div><input name=\"x\" /></div></button>", 0u},
        {"nested-label", "<label><span><label>X</label></span></label>", 0u},
        {"nested-form", "<form action=\"x\"><div><form action=\"y\"></form></div></form>", 0u},
        {"mixed-table-sections", "<table><tbody><tr><td>A</td></tr></tbody><tr><td>B</td></tr></table>", 0u},
        {"empty-table", "<table></table>", 0u},
        {"empty-table-row", "<table><tr></tr></table>", 0u},
        {"missing-image-alt", "<img src=\"pixel.rgba\" />", 0u},
        {"missing-form-action", "<form><input name=\"x\" /></form>", 0u},
        {"strict-target", "<p><a href=\"x\" target=\"frame\">X</a></p>", 0u},
        {"strict-legacy", "<p><font>X</font></p>", 0u},
        {"xhtml11-frame", "<frameset><frame src=\"x\" /></frameset>", 1u},
        {"xhtml11-anchor-name", "<p><a name=\"x\" href=\"#x\">X</a></p>", 1u},
        {"xhtml11-target", "<p><a href=\"x\" target=\"frame\">X</a></p>", 1u},
        {"xhtml11-empty-ruby", "<p><ruby></ruby></p>", 1u},
        {"xhtml11-invalid-ruby", "<p><ruby><rt>X</rt></ruby></p>", 1u},
        {"xhtml11-invalid-rbspan", "<p><ruby><rbc><rb>A</rb></rbc><rtc><rt rbspan=\"0\">B</rt></rtc></ruby></p>", 1u},
        {"raw-leading-declaration-space", " <?xml version=\"1.0\"?><!DOCTYPE html PUBLIC \"-//W3C//DTD XHTML 1.0 Strict//EN\" \"http://www.w3.org/TR/xhtml1/DTD/xhtml1-strict.dtd\"><html xmlns=\"http://www.w3.org/1999/xhtml\"><head><title>T</title></head><body /></html>", 0u},
        {"caption-after-direct-row", "<table><tr><td>A</td></tr><caption>X</caption></table>", 0u},
        {"column-after-direct-row", "<table><tr><td>A</td></tr><col /></table>", 0u},
        {"head-after-direct-row", "<table><tr><td>A</td></tr><thead><tr><td>B</td></tr></thead></table>", 0u},
        {"foot-after-direct-row", "<table><tr><td>A</td></tr><tfoot><tr><td>B</td></tr></tfoot></table>", 0u},
        {"xhtml11-stray-ruby-part", "<p><rb>X</rb></p>", 1u},
        {"xhtml11-ruby-text", "<p><ruby><rbc>bad<rb>A</rb></rbc><rtc><rt>B</rt></rtc></ruby></p>", 1u}
    };
    for (uint16_t index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index)
    {
        char document[2048];
        const char* text = cases[index].text;
        if (std::strncmp(cases[index].name, "raw-", 4u) != 0)
        {
            const char* public_id = cases[index].xhtml11 != 0u ?
                "-//W3C//DTD XHTML 1.1//EN" : "-//W3C//DTD XHTML 1.0 Strict//EN";
            const char* system_id = cases[index].xhtml11 != 0u ?
                "http://www.w3.org/MarkUp/DTD/xhtml11.dtd" :
                "http://www.w3.org/TR/xhtml1/DTD/xhtml1-strict.dtd";
            const int length = std::snprintf(document, sizeof(document),
                "<?xml version=\"1.0\"?><!DOCTYPE html PUBLIC \"%s\" \"%s\">"
                "<html xmlns=\"http://www.w3.org/1999/xhtml\"><head><title>T</title></head>"
                "<body>%s</body></html>", public_id, system_id, text);
            XHTML_BAKE_CHECK(length > 0 && static_cast<size_t>(length) < sizeof(document));
            text = document;
        }
        XHTML_BAKE_CHECK(write_text(work / "invalid.html", text));
        const int length = std::snprintf(document, sizeof(document),
            "html-profile %s\ncss-profile css3\nsource html invalid.html\nsource css site.css\n",
            cases[index].xhtml11 != 0u ? "xhtml1.1" : "xhtml1.0");
        XHTML_BAKE_CHECK(length > 0 && static_cast<size_t>(length) < sizeof(document) &&
            write_text(work / "invalid.athbake", document));
        std::filesystem::copy_file(input / "site.css", work / "site.css",
            std::filesystem::copy_options::overwrite_existing, error);
        XHTML_BAKE_CHECK(!error);
        std::filesystem::remove(work / "invalid.athb", error);
        XHTML_BAKE_CHECK(!error);
        if (athena_test_paths::invoke(baker, work / "invalid.athbake",
            work / "invalid.athb", "--semantic") == 0)
        {
            std::fprintf(stderr, "xhtml invalid document accepted: %s\n", cases[index].name);
            return 1;
        }
        XHTML_BAKE_CHECK(!std::filesystem::exists(work / "invalid.athb"));
    }
    XHTML_BAKE_CHECK(write_text(work / "invalid.html",
        "<?xml version=\"1.0\"?><!DOCTYPE html PUBLIC \"-//W3C//DTD XHTML 1.0 Strict//EN\" "
        "\"http://www.w3.org/TR/xhtml1/DTD/xhtml1-strict.dtd\"><html xmlns=\"http://www.w3.org/1999/xhtml\">"
        "<head><title>T</title></head><body><p /><br></br></body></html>"));
    XHTML_BAKE_CHECK(write_text(work / "invalid.athbake",
        "html-profile xhtml1.0\ncss-profile css3\nsource html invalid.html\nsource css site.css\n"));
    XHTML_BAKE_CHECK(athena_test_paths::invoke(baker, work / "invalid.athbake",
        work / "valid-empty.athb", "--paint") == 0);
    XHTML_BAKE_CHECK(write_text(work / "invalid.html",
        "<?xml version=\"1.0\"?><!DOCTYPE html PUBLIC \"-//W3C//DTD XHTML 1.0 Strict//EN\" "
        "\"http://www.w3.org/TR/xhtml1/DTD/xhtml1-strict.dtd\"><html xmlns=\"http://www.w3.org/1999/xhtml\">"
        "<head><title>T</title><link rel=\"stylesheet\" /></head><body><form action=\"submit\">"
        "<select><option selected=\"selected\">X</option></select>"
        "<textarea rows=\"1\" cols=\"1\"></textarea><object><param value=\"x\" /></object>"
        "<fieldset><p>X</p></fieldset></form></body></html>"));
    XHTML_BAKE_CHECK(athena_test_paths::invoke(baker, work / "invalid.athbake",
        work / "valid-optional-attributes.athb", "--paint") == 0);
    const unsigned char invalid_utf8[] = {0xC0u, 0xAFu};
    XHTML_BAKE_CHECK(write_bytes(work / "invalid-utf8.html", invalid_utf8,
        (uint32_t)sizeof(invalid_utf8)));
    XHTML_BAKE_CHECK(write_text(work / "invalid-utf8.athbake",
        "html-profile xhtml1.0\ncss-profile css3\nsource html invalid-utf8.html\nsource css site.css\n"));
    std::filesystem::remove(work / "invalid-utf8.athb", error);
    XHTML_BAKE_CHECK(!error);
    XHTML_BAKE_CHECK(athena_test_paths::invoke(baker, work / "invalid-utf8.athbake",
        work / "invalid-utf8.athb", "--semantic") != 0);
    XHTML_BAKE_CHECK(!std::filesystem::exists(work / "invalid-utf8.athb"));
    std::printf("xhtml bake: four deterministic profiles, reversed, CRLF, %u rejections, explicit empty ends: success\n",
        (unsigned int)(sizeof(cases) / sizeof(cases[0])));
    return 0;
#undef XHTML_BAKE_CHECK
}
