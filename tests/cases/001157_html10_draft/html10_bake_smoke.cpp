#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "athena.h"
#include "../../support/render_test.h"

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

    bool append_text(char* output, size_t capacity, const char* text)
    {
        const size_t current = std::strlen(output);
        const size_t size = std::strlen(text);
        if (current + size + 1u > capacity) return false;
        std::memcpy(output + current, text, size + 1u);
        return true;
    }

    bool join_path(char* output, size_t capacity, const char* root, const char* leaf)
    {
        output[0] = '\0';
        return append_text(output, capacity, root) && append_text(output, capacity, "/") &&
            append_text(output, capacity, leaf);
    }

    bool path_text(const std::filesystem::path& path, char* output, size_t capacity)
    {
        output[0] = '\0';
#if defined(_WIN32)
        const wchar_t* source = path.c_str();
        size_t index = 0u;
        for (;; ++index)
        {
            if (index + 1u >= capacity || source[index] > 0x7Fu) return false;
            output[index] = (char)source[index];
            if (source[index] == L'\0') return true;
        }
#else
        return append_text(output, capacity, path.c_str());
#endif
    }

    int bake(const std::filesystem::path& baker,
        const std::filesystem::path& manifest, const std::filesystem::path& output,
        bool paint = true)
    {
        char baker_text[4096];
        char manifest_text[4096];
        char output_text[4096];
        char command[12288];
        if (!path_text(baker, baker_text, sizeof(baker_text)) ||
            !path_text(manifest, manifest_text, sizeof(manifest_text)) ||
            !path_text(output, output_text, sizeof(output_text))) return -1;
        command[0] = '\0';
        if (!append_text(command, sizeof(command), "\"") ||
            !append_text(command, sizeof(command), baker_text) ||
            !append_text(command, sizeof(command), "\" --manifest \"") ||
            !append_text(command, sizeof(command), manifest_text) ||
            !append_text(command, sizeof(command), "\" --output \"") ||
            !append_text(command, sizeof(command), output_text) ||
            !append_text(command, sizeof(command), "\"")) return -1;
        if (!append_text(command, sizeof(command), paint ?
            " --paint --viewport 640x480 --font-size 16" : " --semantic")) return -1;
#if defined(_WIN32)
        char quoted[12288];
        quoted[0] = '\0';
        if (!append_text(quoted, sizeof(quoted), "\"") ||
            !append_text(quoted, sizeof(quoted), command) ||
            !append_text(quoted, sizeof(quoted), "\"")) return -1;
        return std::system(quoted);
#else
        return std::system(command);
#endif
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

    bool write_reordered(const std::filesystem::path& output)
    {
        std::ofstream stream(output, std::ios::binary);
        stream << "html-profile html1.0\ncss-profile css1\nsource css site.css\nsource html index.html\n"
            "source resource embedded pixel.rgba\ndepends index.html pixel.rgba prefetch\n";
        return stream.good();
    }

    bool write_invalid(const std::filesystem::path& output)
    {
        std::ofstream stream(output, std::ios::binary);
        stream << "<html><head><nextid></head><h1></h1></html>\n";
        return stream.good();
    }

    bool write_invalid_heading(const std::filesystem::path& output)
    {
        std::ofstream stream(output, std::ios::binary);
        stream << "<html><head><nextid N=\"Z67\"></head><h1></h1></html>\n";
        return stream.good();
    }

    bool write_source(const std::filesystem::path& output, const char* source)
    {
        std::ofstream stream(output, std::ios::binary);
        stream << source;
        return stream.good();
    }

    bool write_oldstyle(const std::filesystem::path& output)
    {
        return write_source(output,
            "<!-- old style -- >\n<TITLE>Legacy</TITLE>\n<H1>Legacy</H1>\n"
            "<IMG><A NAME=\"top\" HREF=\"#bottom\">Jump</A><P>Old  text\n");
    }

    bool write_latin1(const std::filesystem::path& output)
    {
        static const uint8_t source[] = {
            '<', 'h', '1', '>', '&', 'A', 'E', 'l', 'i', 'g', ';', ' ',
            '&', '#', '1', '9', '8', ';', ' ', '&', '#', 'x', 'C', '6', ';', ' ',
            0xC6u, '<', '/', 'h', '1', '>'
        };
        std::ofstream stream(output, std::ios::binary);
        stream.write(reinterpret_cast<const char*>(source), sizeof(source));
        return stream.good();
    }

    bool write_nul(const std::filesystem::path& output)
    {
        static const uint8_t source[] = {'<', 'h', '1', '>', 'x', 0u, '<', '/', 'h', '1', '>'};
        std::ofstream stream(output, std::ios::binary);
        stream.write(reinterpret_cast<const char*>(source), sizeof(source));
        return stream.good();
    }

    bool write_navigation_manifest(const std::filesystem::path& output)
    {
        return write_source(output,
            "html-profile html1.0\ncss-profile css1\ndefault-document index.html\n"
            "document index.html\nsource html index.html\nsource css site.css\n"
            "reference next.html\ndocument next.html\nsource html next.html\n"
            "source css site.css\n");
    }

    bool write_navigation_next(const std::filesystem::path& output)
    {
        return write_source(output,
            "<html><head><title>Next</title></head><body>"
            "<a name=\"bottom\">Bottom</a></body></html>\n");
    }

    athena_status_t open_package(const char* path, uint8_t* bytes, uint32_t capacity,
        athena_package_t* package, athena_test_render_io_t* io)
    {
        FILE* file = std::fopen(path, "rb");
        if (file == 0) return ATHENA_STATUS_IO_ERROR;
        const size_t size = std::fread(bytes, 1u, capacity, file);
        const bool valid = size > ATHENA_BINARY_HEADER_SIZE && feof(file) && !ferror(file);
        if (std::fclose(file) != 0 || !valid) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
        std::memset(io, 0, sizeof(*io));
        io->bytes = bytes;
        io->size = (uint32_t)size;
        athena_package_reader_t reader = {};
        reader.memory = bytes + ATHENA_BINARY_HEADER_SIZE;
        reader.memory_size = (uint32_t)size - ATHENA_BINARY_HEADER_SIZE;
        reader.read_callback = athena_test_render_read;
        reader.user_data = io;
        reader.runtime_flags = ATHENA_PACKAGE_RUNTIME_READ;
        return athena_package_load(&reader, package);
    }

    bool text_equal(athena_text_view_t text, const char* expected)
    {
        const size_t size = std::strlen(expected);
        return text.size == size && std::memcmp(text.data, expected, size) == 0;
    }

    bool find_element(const athena_semantic_image_t* image, const char* name,
        uint16_t document_id, uint16_t* result)
    {
        for (uint16_t index = 0u; index < image->nodes.count; ++index)
        {
            athena_dom_node_t node;
            athena_text_view_t text;
            if (!athena_dom_node(image, index, &node) ||
                (node.flags & ATHENA_DOM_NODE_KIND_MASK) != ATHENA_DOM_NODE_ELEMENT ||
                (document_id != ATHENA_INVALID_ID16 && node.document_id != document_id))
                continue;
            if (athena_semantic_string(image, node.name_id, &text) && text_equal(text, name))
            {
                *result = index;
                return true;
            }
        }
        return false;
    }

    bool expect_attribute(const athena_semantic_image_t* image, uint16_t element,
        const char* name, const char* expected)
    {
        athena_dom_attribute_t attribute;
        athena_text_view_t text;
        return athena_dom_attribute_find(image, element,
            athena_text_view_make(name, (uint32_t)std::strlen(name)), &attribute) &&
            athena_semantic_string(image, attribute.value_id, &text) &&
            text_equal(text, expected);
    }

    bool has_text(const athena_semantic_image_t* image, const char* expected)
    {
        for (uint16_t index = 0u; index < image->nodes.count; ++index)
        {
            athena_dom_node_t node;
            athena_text_view_t text;
            if (athena_dom_node(image, index, &node) &&
                (node.flags & ATHENA_DOM_NODE_KIND_MASK) == ATHENA_DOM_NODE_TEXT &&
                athena_semantic_string(image, node.text_id, &text) &&
                text_equal(text, expected)) return true;
        }
        return false;
    }
}

int main(int argc, char** argv)
{
#define HTML10_BAKE_CHECK(expression) do { \
    if (!(expression)) { \
        std::fprintf(stderr, "html1.0 bake check failed at line %d\n", __LINE__); \
        return 1; \
    } \
} while (false)
    if (argc != 5) return 1;
    const std::filesystem::path baker = argv[1];
    const std::filesystem::path input = argv[2];
    const std::vector<uint8_t> golden = read_bytes(argv[3]);
    const std::filesystem::path work = argv[4];
    char first[4096];
    char second[4096];
    char reordered[4096];
    HTML10_BAKE_CHECK(golden.size() == 17024u);
    std::error_code error;
    std::filesystem::create_directories(work, error);
    HTML10_BAKE_CHECK(!error);
    HTML10_BAKE_CHECK(join_path(first, sizeof(first), argv[4], "first.athb"));
    HTML10_BAKE_CHECK(join_path(second, sizeof(second), argv[4], "second.athb"));
    HTML10_BAKE_CHECK(join_path(reordered, sizeof(reordered), argv[4], "reordered.athb"));
    const std::filesystem::path manifest = input / "html10.athbake";
    HTML10_BAKE_CHECK(bake(baker, manifest, first) == 0);
    HTML10_BAKE_CHECK(bake(baker, manifest, second) == 0);
    HTML10_BAKE_CHECK(read_bytes(first) == golden);
    HTML10_BAKE_CHECK(read_bytes(second) == golden);
    const std::filesystem::path reordered_manifest = work / "reordered.athbake";
    std::filesystem::copy_file(input / "index.html", work / "index.html",
        std::filesystem::copy_options::overwrite_existing, error);
    HTML10_BAKE_CHECK(!error);
    std::filesystem::copy_file(input / "site.css", work / "site.css",
        std::filesystem::copy_options::overwrite_existing, error);
    HTML10_BAKE_CHECK(!error);
    std::filesystem::copy_file(input / "pixel.rgba", work / "pixel.rgba",
        std::filesystem::copy_options::overwrite_existing, error);
    HTML10_BAKE_CHECK(!error);
    HTML10_BAKE_CHECK(write_reordered(reordered_manifest));
    HTML10_BAKE_CHECK(bake(baker, reordered_manifest, reordered) == 0);
    HTML10_BAKE_CHECK(read_bytes(reordered) == golden);
    const std::filesystem::path crlf = work / "crlf";
    std::filesystem::create_directories(crlf, error);
    HTML10_BAKE_CHECK(!error);
    HTML10_BAKE_CHECK(write_crlf(input / "index.html", crlf / "index.html"));
    HTML10_BAKE_CHECK(write_crlf(input / "site.css", crlf / "site.css"));
    HTML10_BAKE_CHECK(write_crlf(manifest, crlf / "html10.athbake"));
    std::filesystem::copy_file(input / "pixel.rgba", crlf / "pixel.rgba",
        std::filesystem::copy_options::overwrite_existing, error);
    HTML10_BAKE_CHECK(!error);
    const std::filesystem::path crlf_output = work / "crlf.athb";
    HTML10_BAKE_CHECK(bake(baker, crlf / "html10.athbake", crlf_output) == 0);
    HTML10_BAKE_CHECK(read_bytes(crlf_output) == golden);
    const std::filesystem::path invalid = work / "index.html";
    HTML10_BAKE_CHECK(write_invalid(invalid));
    std::filesystem::copy_file(input / "site.css", work / "site.css",
        std::filesystem::copy_options::overwrite_existing, error);
    HTML10_BAKE_CHECK(!error);
    const std::filesystem::path invalid_manifest = work / "invalid.athbake";
    std::filesystem::copy_file(manifest, invalid_manifest,
        std::filesystem::copy_options::overwrite_existing, error);
    HTML10_BAKE_CHECK(!error);
    const std::filesystem::path rejected = work / "rejected.athb";
    std::filesystem::remove(rejected, error);
    HTML10_BAKE_CHECK(bake(baker, invalid_manifest, rejected) != 0);
    HTML10_BAKE_CHECK(!std::filesystem::exists(rejected));
    HTML10_BAKE_CHECK(write_invalid_heading(work / "index.html"));
    std::filesystem::remove(rejected, error);
    HTML10_BAKE_CHECK(bake(baker, invalid_manifest, rejected) != 0);
    HTML10_BAKE_CHECK(!std::filesystem::exists(rejected));
    struct rejection_case
    {
        const char* name;
        const char* source;
    };
    static const rejection_case rejections[] = {
        {"nextid-name", "<html><head><nextid N=\"two words\"></head></html>"},
        {"duplicate-title", "<html><head><title>A</title><title>B</title></head></html>"},
        {"nested-inline", "<b><i>x</i></b>"},
        {"nested-anchor", "<a><a>x</a></a>"},
        {"pre-image", "<pre><img src=\"x.rgba\"></pre>"},
        {"missing-image", "<img src=\"missing.rgba\">"},
        {"duplicate-anchor", "<a name=\"x\">one</a><a name=\"x\">two</a>"},
        {"unknown-element", "<unknown>x</unknown>"},
        {"unknown-attribute", "<p id=\"x\">"},
        {"empty-list", "<ul></ul>"},
        {"empty-quote", "<blockquote></blockquote>"},
        {"heading-paragraph", "<h1><p></h1>"},
        {"head-body", "<html><head><body></body></head></html>"},
        {"invalid-width", "<pre width=\"wide\">x</pre>"},
        {"invalid-anchor-name", "<a name=\"two words\">x</a>"},
        {"mismatched-end", "<html><body><em>x</body></html>"},
        {"unknown-entity", "<h1>&undeclared;</h1>"},
        {"xml-entity", "<h1>&apos;</h1>"},
        {"numeric-overflow", "<h1>&#256;</h1>"}
    };
    for (uint16_t index = 0u; index < sizeof(rejections) / sizeof(rejections[0]); ++index)
    {
        HTML10_BAKE_CHECK(write_source(work / "index.html", rejections[index].source));
        std::filesystem::remove(rejected, error);
        HTML10_BAKE_CHECK(bake(baker, invalid_manifest, rejected) != 0);
        HTML10_BAKE_CHECK(!std::filesystem::exists(rejected));
    }
    HTML10_BAKE_CHECK(write_nul(work / "index.html"));
    std::filesystem::remove(rejected, error);
    HTML10_BAKE_CHECK(bake(baker, invalid_manifest, rejected) != 0);
    HTML10_BAKE_CHECK(!std::filesystem::exists(rejected));
    char latin1_output[4096];
    HTML10_BAKE_CHECK(join_path(latin1_output, sizeof(latin1_output), argv[4], "latin1.athb"));
    HTML10_BAKE_CHECK(write_latin1(work / "index.html"));
    HTML10_BAKE_CHECK(bake(baker, invalid_manifest, latin1_output) == 0);
    char oldstyle_output[4096];
    HTML10_BAKE_CHECK(join_path(oldstyle_output, sizeof(oldstyle_output), argv[4], "oldstyle.athb"));
    HTML10_BAKE_CHECK(write_oldstyle(work / "index.html"));
    HTML10_BAKE_CHECK(bake(baker, invalid_manifest, oldstyle_output) == 0);
    ATHENA_ALIGNAS(64) uint8_t bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    athena_package_t package;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    HTML10_BAKE_CHECK(athena_test_render_open(first, bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    HTML10_BAKE_CHECK(package.read_calls == 2u && io.read_calls == 2u &&
        package.header.html_profile == ATHENA_HTML_PROFILE_HTML_1_0);
    HTML10_BAKE_CHECK(open_package(latin1_output, bytes, (uint32_t)sizeof(bytes),
        &package, &io) == ATHENA_STATUS_SUCCESS);
    athena_semantic_image_t semantic = {};
    HTML10_BAKE_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    HTML10_BAKE_CHECK(has_text(&semantic, "\xC3\x86 \xC3\x86 \xC3\x86 \xC3\x86"));
    HTML10_BAKE_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    HTML10_BAKE_CHECK(athena_test_render_open(oldstyle_output, bytes,
        (uint32_t)sizeof(bytes), &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    HTML10_BAKE_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    HTML10_BAKE_CHECK(athena_layout_open(&package, 0, &frame.layout) == ATHENA_STATUS_SUCCESS);
    HTML10_BAKE_CHECK(semantic.nodes.count == 14u && frame.layout.texts.count == 6u &&
        package.read_calls == 2u && io.read_calls == 2u);
    uint16_t element = 0u;
    athena_dom_node_t node;
    athena_dom_attribute_t attribute;
    HTML10_BAKE_CHECK(find_element(&semantic, "html", 0u, &element));
    HTML10_BAKE_CHECK(athena_dom_node(&semantic, element, &node) && node.parent == 0u);
    HTML10_BAKE_CHECK(find_element(&semantic, "img", 0u, &element));
    HTML10_BAKE_CHECK(!athena_dom_attribute_find(&semantic, element,
        athena_text_view_make("src", 3u), &attribute));
    HTML10_BAKE_CHECK(find_element(&semantic, "a", 0u, &element));
    HTML10_BAKE_CHECK(expect_attribute(&semantic, element, "name", "top"));
    HTML10_BAKE_CHECK(expect_attribute(&semantic, element, "href", "#bottom"));
    HTML10_BAKE_CHECK(has_text(&semantic, "Old  text\n"));
    HTML10_BAKE_CHECK(has_text(&semantic, "Legacy"));
    char navigation_manifest[4096];
    char navigation_output[4096];
    HTML10_BAKE_CHECK(join_path(navigation_manifest, sizeof(navigation_manifest), argv[4],
        "navigation.athbake"));
    HTML10_BAKE_CHECK(join_path(navigation_output, sizeof(navigation_output), argv[4],
        "navigation.athb"));
    HTML10_BAKE_CHECK(write_navigation_manifest(work / "navigation.athbake"));
    HTML10_BAKE_CHECK(write_source(work / "index.html",
        "<html><head><title>Home</title><base href=\"https://example.test/\">"
        "<link href=\"next.html\" rel=\"next\"></head><body>"
        "<a name=\"top\" href=\"next.html#bottom\">Next</a></body></html>\n"));
    HTML10_BAKE_CHECK(write_navigation_next(work / "next.html"));
    HTML10_BAKE_CHECK(bake(baker, navigation_manifest, navigation_output, false) == 0);
    HTML10_BAKE_CHECK(open_package(navigation_output, bytes, (uint32_t)sizeof(bytes),
        &package, &io) == ATHENA_STATUS_SUCCESS);
    HTML10_BAKE_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    HTML10_BAKE_CHECK(package.header.document_count == 2u &&
        package.header.default_document_id == 0u &&
        package.read_calls == 2u && io.read_calls == 2u);
    athena_document_record_t home_document;
    athena_document_record_t next_document;
    athena_document_reference_t reference;
    HTML10_BAKE_CHECK(athena_package_document_find(&package, 0u, &home_document));
    HTML10_BAKE_CHECK(athena_package_document_find(&package, 1u, &next_document));
    HTML10_BAKE_CHECK(athena_package_document_navigate(&package, 0u, 1u, &reference));
    HTML10_BAKE_CHECK(reference.relation == ATHENA_DOCUMENT_RELATION_NAVIGATION &&
        reference.source_index == home_document.html_source_index);
    HTML10_BAKE_CHECK(!athena_package_document_navigate(&package, 1u, 0u, &reference));
    athena_package_section_view_t sources;
    HTML10_BAKE_CHECK(athena_package_document_sources(&package, &home_document, &sources) ==
        ATHENA_STATUS_SUCCESS && sources.count == 2u);
    HTML10_BAKE_CHECK(athena_package_document_sources(&package, &next_document, &sources) ==
        ATHENA_STATUS_SUCCESS && sources.count == 2u);
    uint16_t home_root = 0u;
    uint16_t next_root = 0u;
    HTML10_BAKE_CHECK(athena_dom_document_root(&semantic, 0u, &home_root));
    HTML10_BAKE_CHECK(athena_dom_document_root(&semantic, 1u, &next_root) &&
        next_root > home_root);
    HTML10_BAKE_CHECK(find_element(&semantic, "base", 0u, &element));
    HTML10_BAKE_CHECK(expect_attribute(&semantic, element, "href", "https://example.test/"));
    HTML10_BAKE_CHECK(find_element(&semantic, "a", 1u, &element));
    HTML10_BAKE_CHECK(expect_attribute(&semantic, element, "name", "bottom"));
    std::printf("html1.0 bake: deterministic, 22 rejections, Latin-1, old-style, "
        "two-document navigation and two reads: success\n");
    return 0;
#undef HTML10_BAKE_CHECK
}
