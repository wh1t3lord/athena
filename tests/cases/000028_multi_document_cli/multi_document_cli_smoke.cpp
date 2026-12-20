#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#define ATHENA_PACKAGE_LOADER_ENABLED 1
#define ATHENA_BAKER_ENABLED 1
#include "athena.h"
#include "../../support/text_test.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#define ATHENA_TEST_CHECK(expression)                                    \
    if (!(expression))                                                   \
    {                                                                    \
        std::printf("multi-document CLI check failed at line %d\n", __LINE__); \
        return false;                                                    \
    }                                                                    \
    else                                                                 \
        ((void)0)

namespace
{
    size_t file_read(void* user_data, void* destination, uint32_t bytes)
    {
        return std::fread(destination, 1u, bytes, static_cast<FILE*>(user_data));
    }

    struct loaded_package
    {
        void* storage;
        uint32_t allocated;
        athena_package_t package;
    };

    void release_package(athena::memory_resource& memory, loaded_package& loaded)
    {
        if (loaded.storage != 0)
        {
            memory.deallocate(loaded.storage, loaded.allocated, 64u);
        }
        loaded.storage = 0;
        loaded.allocated = 0u;
    }

    bool load_package(const std::filesystem::path& path,
        athena::memory_resource& memory, loaded_package& loaded)
    {
        loaded.storage = 0;
        loaded.allocated = 0u;
        std::error_code error;
        const uintmax_t size = std::filesystem::file_size(path, error);
        ATHENA_TEST_CHECK(!error && (size >= 64u) && (size <= 0xFFFFFFFFu));
        loaded.storage = memory.allocate((uint32_t)size, 64u);
        ATHENA_TEST_CHECK(loaded.storage != 0);
        loaded.allocated = (uint32_t)size;
        FILE* file = std::fopen(path.string().c_str(), "rb");
        ATHENA_TEST_CHECK(file != 0);
        athena_package_reader_t reader;
        memset(&reader, 0, sizeof(reader));
        reader.memory = loaded.storage;
        reader.memory_size = loaded.allocated;
        reader.read_callback = file_read;
        reader.user_data = file;
        reader.runtime_flags = ATHENA_PACKAGE_RUNTIME_READ;
        const athena_status_t status = athena_package_load(&reader, &loaded.package);
        std::fclose(file);
        ATHENA_TEST_CHECK(status == ATHENA_STATUS_SUCCESS);
        ATHENA_TEST_CHECK(loaded.package.read_calls == 2u);
        return true;
    }

    bool section(const loaded_package& loaded, uint16_t id,
        athena_package_section_view_t& view)
    {
        athena_package_section_t record;
        ATHENA_TEST_CHECK(athena_package_section_find(&loaded.package.header,
            loaded.package.payload, id, &record) != 0u);
        ATHENA_TEST_CHECK(athena_package_section_view(&loaded.package.header,
            loaded.package.payload, &record, &view) == ATHENA_STATUS_SUCCESS);
        return true;
    }

    std::vector<uint8_t> read_bytes(const std::filesystem::path& path)
    {
        std::ifstream stream(path, std::ios::binary);
        return std::vector<uint8_t>(std::istreambuf_iterator<char>(stream),
            std::istreambuf_iterator<char>());
    }

    bool same_file(const std::filesystem::path& left,
        const std::filesystem::path& right)
    {
        const std::vector<uint8_t> a = read_bytes(left);
        const std::vector<uint8_t> b = read_bytes(right);
        ATHENA_TEST_CHECK(!a.empty() && (a == b));
        return true;
    }

    int invoke(const std::filesystem::path& baker,
        const std::filesystem::path& manifest,
        const std::filesystem::path& output, const std::string& options = "")
    {
        std::string command = "\"" + baker.string() + "\" --manifest \"" +
            manifest.string() + "\" --output \"" + output.string() + "\"";
        if (!options.empty())
        {
            command += " " + options;
        }
#if defined(_WIN32)
        command = "\"" + command + "\"";
#endif
        return std::system(command.c_str());
    }

    bool rejects(const std::filesystem::path& baker,
        const std::filesystem::path& manifest,
        const std::filesystem::path& output)
    {
        std::error_code error;
        std::filesystem::remove(output, error);
        std::filesystem::remove(output.string() + ".tmp", error);
        ATHENA_TEST_CHECK(invoke(baker, manifest, output) != 0);
        ATHENA_TEST_CHECK(!std::filesystem::exists(output));
        ATHENA_TEST_CHECK(!std::filesystem::exists(output.string() + ".tmp"));
        return true;
    }

    bool check_mapping(const athena_document_source_t& actual,
        const athena_document_source_t& expected)
    {
        ATHENA_TEST_CHECK(actual.document_id == expected.document_id);
        ATHENA_TEST_CHECK(actual.slot == expected.slot);
        ATHENA_TEST_CHECK(actual.source_index == expected.source_index);
        ATHENA_TEST_CHECK(actual.kind == expected.kind);
        return true;
    }

    bool verify_documents(const loaded_package& loaded,
        const athena_source_record_t* records,
        const athena_package_section_view_t& strings)
    {
        athena_document_record_t document;
        athena_package_section_view_t sources;
        ATHENA_TEST_CHECK(loaded.package.header.document_count == 2u);
        ATHENA_TEST_CHECK(loaded.package.header.default_document_id == 1u);
        ATHENA_TEST_CHECK(athena_package_document_find(&loaded.package, 0u,
            &document) != 0u);
        ATHENA_TEST_CHECK(document.document_id == 0u && document.name_size == 5u);
        ATHENA_TEST_CHECK(std::memcmp(strings.data + document.name_offset,
            "admin", 5u) == 0);
        ATHENA_TEST_CHECK(document.html_source_index == 0u);
        ATHENA_TEST_CHECK(document.first_source_index == 0u);
        ATHENA_TEST_CHECK(document.source_count == 3u);
        ATHENA_TEST_CHECK(document.style_count == 1u && document.resource_count == 1u);
        ATHENA_TEST_CHECK(document.flags == (ATHENA_DOCUMENT_FLAG_SHARED_STYLES |
            ATHENA_DOCUMENT_FLAG_SHARED_RESOURCES));
        ATHENA_TEST_CHECK(athena_package_document_sources(&loaded.package,
            &document, &sources) == ATHENA_STATUS_SUCCESS);
        ATHENA_TEST_CHECK(sources.count == 3u);
        const athena_document_source_t admin_expected[] = {
            {0u, 0u, 0u, ATHENA_SOURCE_KIND_HTML},
            {0u, 1u, 4u, ATHENA_SOURCE_KIND_CSS},
            {0u, 2u, 1u, ATHENA_SOURCE_KIND_RESOURCE}};
        for (uint16_t index = 0u; index < 3u; ++index)
        {
            athena_document_source_t actual;
            std::memcpy(&actual, sources.data + index * sizeof(actual), sizeof(actual));
            ATHENA_TEST_CHECK(check_mapping(actual, admin_expected[index]));
        }

        ATHENA_TEST_CHECK(athena_package_document_find(&loaded.package, 1u,
            &document) != 0u);
        ATHENA_TEST_CHECK(document.document_id == 1u && document.name_size == 4u);
        ATHENA_TEST_CHECK(std::memcmp(strings.data + document.name_offset,
            "home", 4u) == 0);
        ATHENA_TEST_CHECK(document.html_source_index == 3u);
        ATHENA_TEST_CHECK(document.first_source_index == 3u);
        ATHENA_TEST_CHECK(document.source_count == 4u);
        ATHENA_TEST_CHECK(document.style_count == 2u && document.resource_count == 1u);
        ATHENA_TEST_CHECK(document.flags == (ATHENA_DOCUMENT_FLAG_DEFAULT |
            ATHENA_DOCUMENT_FLAG_SHARED_STYLES | ATHENA_DOCUMENT_FLAG_SHARED_RESOURCES));
        ATHENA_TEST_CHECK(athena_package_document_sources(&loaded.package,
            &document, &sources) == ATHENA_STATUS_SUCCESS);
        ATHENA_TEST_CHECK(sources.count == 4u);
        const athena_document_source_t home_expected[] = {
            {1u, 0u, 3u, ATHENA_SOURCE_KIND_HTML},
            {1u, 1u, 2u, ATHENA_SOURCE_KIND_CSS},
            {1u, 2u, 4u, ATHENA_SOURCE_KIND_CSS},
            {1u, 3u, 1u, ATHENA_SOURCE_KIND_RESOURCE}};
        for (uint16_t index = 0u; index < 4u; ++index)
        {
            athena_document_source_t actual;
            std::memcpy(&actual, sources.data + index * sizeof(actual), sizeof(actual));
            ATHENA_TEST_CHECK(check_mapping(actual, home_expected[index]));
        }

        athena_document_reference_t reference;
        ATHENA_TEST_CHECK(athena_package_document_navigate(&loaded.package, 0u, 1u,
            &reference) != 0u);
        ATHENA_TEST_CHECK(reference.source_index == 0u &&
            reference.relation == ATHENA_DOCUMENT_RELATION_NAVIGATION);
        ATHENA_TEST_CHECK(athena_package_document_navigate(&loaded.package, 1u, 0u,
            &reference) != 0u);
        ATHENA_TEST_CHECK(reference.source_index == 3u);
        ATHENA_TEST_CHECK(athena_package_document_navigate(&loaded.package, 2u, 0u,
            &reference) == 0u);
        ATHENA_TEST_CHECK(records[1].flags & ATHENA_SOURCE_FLAG_SHARED);
        ATHENA_TEST_CHECK(records[4].flags & ATHENA_SOURCE_FLAG_SHARED);
        ATHENA_TEST_CHECK((records[0].flags & ATHENA_SOURCE_FLAG_SHARED) == 0u);
        ATHENA_TEST_CHECK((records[2].flags & ATHENA_SOURCE_FLAG_SHARED) == 0u);
        ATHENA_TEST_CHECK((records[3].flags & ATHENA_SOURCE_FLAG_SHARED) == 0u);
        return true;
    }

    bool verify_sources(const loaded_package& loaded,
        const std::filesystem::path& input, bool embedded,
        athena_source_record_t* records, athena_package_section_view_t& strings)
    {
        athena_package_section_view_t manifest;
        ATHENA_TEST_CHECK(section(loaded, ATHENA_PACKAGE_SECTION_SOURCE_MANIFEST,
            manifest));
        ATHENA_TEST_CHECK(manifest.count == 5u &&
            manifest.stride == sizeof(athena_source_record_t));
        std::memcpy(records, manifest.data, sizeof(athena_source_record_t) * 5u);
        ATHENA_TEST_CHECK(section(loaded, ATHENA_PACKAGE_SECTION_SOURCE_STRINGS,
            strings));
        const char* expected[] = {"admin.html", "admin.txt", "home.css",
            "index.html", "shared/site.css"};
        const char* files[] = {"admin.html", "admin.txt", "home.css",
            "index.html", "shared/site.css"};
        for (uint16_t index = 0u; index < 5u; ++index)
        {
            ATHENA_TEST_CHECK(std::string(
                reinterpret_cast<const char*>(strings.data) + records[index].path_offset,
                records[index].path_size) == expected[index]);
            const bool expect_embedded = embedded ||
                (records[index].kind == ATHENA_SOURCE_KIND_RESOURCE);
            ATHENA_TEST_CHECK(((records[index].flags &
                ATHENA_SOURCE_FLAG_EMBEDDED) != 0u) == expect_embedded);
            if (expect_embedded)
            {
                athena_package_section_view_t data;
                ATHENA_TEST_CHECK(section(loaded, ATHENA_PACKAGE_SECTION_SOURCES, data));
                const std::vector<uint8_t> bytes = records[index].kind ==
                    ATHENA_SOURCE_KIND_RESOURCE ? read_bytes(input / files[index]) :
                    canonical_text_bytes(read_bytes(input / files[index]));
                ATHENA_TEST_CHECK(records[index].source_size == bytes.size());
                ATHENA_TEST_CHECK(std::memcmp(data.data + records[index].source_offset,
                    bytes.data(), bytes.size()) == 0);
            }
        }
        if (!embedded)
        {
            athena_package_section_t missing;
            ATHENA_TEST_CHECK(athena_package_section_find(&loaded.package.header,
                loaded.package.payload, ATHENA_PACKAGE_SECTION_SOURCE_MAPS, &missing) == 0u);
            return true;
        }
        athena_package_section_view_t maps;
        ATHENA_TEST_CHECK(section(loaded, ATHENA_PACKAGE_SECTION_SOURCE_MAPS, maps));
        ATHENA_TEST_CHECK(maps.count == 5u &&
            maps.stride == sizeof(athena_source_map_t));
        for (uint16_t index = 0u; index < 5u; ++index)
        {
            athena_source_map_t map;
            std::memcpy(&map, maps.data + index * sizeof(map), sizeof(map));
            ATHENA_TEST_CHECK(map.content_id == records[index].content_id);
            ATHENA_TEST_CHECK(map.target_offset == records[index].source_offset);
            ATHENA_TEST_CHECK(map.source_index == index);
        }
        return true;
    }

    bool run(const std::filesystem::path& baker,
        const std::filesystem::path& input,
        const std::filesystem::path& work)
    {
        std::error_code error;
        std::filesystem::create_directories(work, error);
        ATHENA_TEST_CHECK(!error);
        const std::filesystem::path first = work / "first.athb";
        const std::filesystem::path second = work / "second.athb";
        const std::filesystem::path debug = work / "debug.athb";
        const std::filesystem::path debug_second = work / "debug-second.athb";
        ATHENA_TEST_CHECK(invoke(baker, input / "multi.athbake", first) == 0);
        ATHENA_TEST_CHECK(invoke(baker, input / "reordered.athbake", second) == 0);
        ATHENA_TEST_CHECK(same_file(first, second));
        ATHENA_TEST_CHECK(invoke(baker, input / "multi.athbake", debug,
            "--debug-source-maps") == 0);
        ATHENA_TEST_CHECK(invoke(baker, input / "reordered.athbake", debug_second,
            "--debug-source-maps") == 0);
        ATHENA_TEST_CHECK(same_file(debug, debug_second));

        athena::system_memory_resource memory;
        athena_source_record_t records[5];
        athena_package_section_view_t strings;
        loaded_package release;
        ATHENA_TEST_CHECK(load_package(first, memory, release));
        ATHENA_TEST_CHECK(verify_sources(release, input, false, records, strings));
        ATHENA_TEST_CHECK(verify_documents(release, records, strings));
        release_package(memory, release);
        loaded_package debug_loaded;
        ATHENA_TEST_CHECK(load_package(debug, memory, debug_loaded));
        ATHENA_TEST_CHECK(verify_sources(debug_loaded, input, true, records, strings));
        ATHENA_TEST_CHECK(verify_documents(debug_loaded, records, strings));
        release_package(memory, debug_loaded);
        ATHENA_TEST_CHECK(memory.stats().used_bytes == 0u);

        const char* invalid[] = {"duplicate-document.athbake", "missing-default.athbake",
            "missing-reference.athbake", "missing-html.athbake",
            "duplicate-reference.athbake", "duplicate-html.athbake"};
        for (uint16_t index = 0u; index < sizeof(invalid) / sizeof(invalid[0]); ++index)
        {
            ATHENA_TEST_CHECK(rejects(baker, input / invalid[index],
                work / (std::string(invalid[index]) + ".athb")));
        }
        return true;
    }
}

int main(int argc, char** argv)
{
    if (argc != 4)
    {
        std::fprintf(stderr,
            "usage: athena_multi_document_cli_smoke <athena_bake> <input-dir> <work-dir>\n");
        return 1;
    }
    if (!run(argv[1], argv[2], argv[3]))
    {
        return 1;
    }
    std::printf("athena multi-document CLI smoke: success\n");
    return 0;
}
