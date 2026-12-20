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

#define ATHENA_TEST_CHECK(expression)                              \
    if (!(expression))                                             \
    {                                                              \
        std::printf("bake CLI check failed at line %d\n", __LINE__); \
        return false;                                              \
    }                                                              \
    else                                                           \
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

    void release_package(athena::memory_resource& memory,
        loaded_package& loaded)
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
        const athena_status_t status = athena_package_load(&reader,
            &loaded.package);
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

    bool verify_manifest(const loaded_package& loaded, uint16_t expected_flags,
        athena_source_record_t* records, athena_package_section_view_t& strings)
    {
        ATHENA_TEST_CHECK(loaded.package.header.html_profile ==
            ATHENA_HTML_PROFILE_HTML_5_3);
        ATHENA_TEST_CHECK(loaded.package.header.css_profile ==
            ATHENA_CSS_PROFILE_LEVEL_3_MANIFEST);
        ATHENA_TEST_CHECK(loaded.package.header.document_count == 1u);
        ATHENA_TEST_CHECK(loaded.package.header.default_document_id == 0u);
        athena_package_section_view_t manifest_view;
        ATHENA_TEST_CHECK(section(loaded, ATHENA_PACKAGE_SECTION_SOURCE_MANIFEST,
            manifest_view));
        ATHENA_TEST_CHECK(manifest_view.count == 2u);
        ATHENA_TEST_CHECK(manifest_view.stride == sizeof(athena_source_record_t));
        std::memcpy(records, manifest_view.data, sizeof(athena_source_record_t) * 2u);
        ATHENA_TEST_CHECK(section(loaded, ATHENA_PACKAGE_SECTION_SOURCE_STRINGS,
            strings));
        const char* first = reinterpret_cast<const char*>(strings.data) +
            records[0].path_offset;
        const char* second = reinterpret_cast<const char*>(strings.data) +
            records[1].path_offset;
        ATHENA_TEST_CHECK(std::string(first, records[0].path_size) == "index.html");
        ATHENA_TEST_CHECK(std::string(second, records[1].path_size) ==
            "styles/site.css");
        ATHENA_TEST_CHECK(records[0].kind == ATHENA_SOURCE_KIND_HTML);
        ATHENA_TEST_CHECK(records[1].kind == ATHENA_SOURCE_KIND_CSS);
        ATHENA_TEST_CHECK(records[0].content_id != 0u &&
            records[1].content_id != 0u);
        ATHENA_TEST_CHECK(records[0].source_size != 0u &&
            records[1].source_size != 0u);
        ATHENA_TEST_CHECK(records[0].flags == expected_flags);
        ATHENA_TEST_CHECK(records[1].flags == expected_flags);
        return true;
    }

    bool verify_embedded(const loaded_package& loaded,
        const std::filesystem::path& input, bool runtime)
    {
        athena_source_record_t records[2];
        athena_package_section_view_t strings;
        const uint16_t flags = (uint16_t)(ATHENA_SOURCE_FLAG_EMBEDDED |
            (runtime ? (uint16_t)ATHENA_SOURCE_FLAG_RUNTIME : (uint16_t)0u));
        ATHENA_TEST_CHECK(verify_manifest(loaded, flags, records, strings));
        athena_package_section_view_t sources;
        ATHENA_TEST_CHECK(section(loaded, ATHENA_PACKAGE_SECTION_SOURCES, sources));
        const std::vector<uint8_t> html = canonical_text_bytes(
            read_bytes(input / "index.html"));
        const std::vector<uint8_t> css = canonical_text_bytes(
            read_bytes(input / "styles/site.css"));
        ATHENA_TEST_CHECK(records[0].source_size == html.size());
        ATHENA_TEST_CHECK(records[1].source_size == css.size());
        ATHENA_TEST_CHECK(records[0].source_offset == 0u);
        ATHENA_TEST_CHECK(records[1].source_offset == html.size());
        ATHENA_TEST_CHECK(std::memcmp(sources.data + records[0].source_offset,
            html.data(), html.size()) == 0);
        ATHENA_TEST_CHECK(std::memcmp(sources.data + records[1].source_offset,
            css.data(), css.size()) == 0);
        ATHENA_TEST_CHECK(athena_bake_content_id(html.data(),
            (uint32_t)html.size()) == records[0].content_id);
        ATHENA_TEST_CHECK(athena_bake_content_id(css.data(),
            (uint32_t)css.size()) == records[1].content_id);
        ATHENA_TEST_CHECK(((loaded.package.header.package_flags &
            ATHENA_PACKAGE_HAS_RUNTIME_SOURCES) != 0u) == runtime);
        if (runtime)
        {
            ATHENA_TEST_CHECK((sources.flags &
                ATHENA_PACKAGE_SECTION_RUNTIME_SOURCE) != 0u);
            athena_package_section_t maps;
            ATHENA_TEST_CHECK(athena_package_section_find(&loaded.package.header,
                loaded.package.payload, ATHENA_PACKAGE_SECTION_SOURCE_MAPS,
                &maps) == 0u);
            return true;
        }
        athena_package_section_view_t maps;
        ATHENA_TEST_CHECK(section(loaded, ATHENA_PACKAGE_SECTION_SOURCE_MAPS,
            maps));
        ATHENA_TEST_CHECK(maps.count == 2u &&
            maps.stride == sizeof(athena_source_map_t));
        for (uint16_t index = 0u; index < 2u; ++index)
        {
            athena_source_map_t map;
            std::memcpy(&map, maps.data + index * sizeof(map), sizeof(map));
            ATHENA_TEST_CHECK(map.content_id == records[index].content_id);
            ATHENA_TEST_CHECK(map.target_offset == records[index].source_offset);
            ATHENA_TEST_CHECK(map.source_offset == 0u);
            ATHENA_TEST_CHECK(map.line == 1u && map.column == 1u);
            ATHENA_TEST_CHECK(map.target_section_id ==
                ATHENA_PACKAGE_SECTION_SOURCES);
            ATHENA_TEST_CHECK(map.source_index == index);
        }
        return true;
    }

    bool rejects(const std::filesystem::path& baker,
        const std::filesystem::path& manifest,
        const std::filesystem::path& output, const std::string& options = "")
    {
        std::error_code error;
        std::filesystem::remove(output, error);
        std::filesystem::remove(output.string() + ".tmp", error);
        ATHENA_TEST_CHECK(invoke(baker, manifest, output, options) != 0);
        ATHENA_TEST_CHECK(!std::filesystem::exists(output));
        ATHENA_TEST_CHECK(!std::filesystem::exists(output.string() + ".tmp"));
        return true;
    }

    bool run(const std::filesystem::path& baker,
        const std::filesystem::path& input,
        const std::filesystem::path& work)
    {
        std::error_code error;
        std::filesystem::create_directories(work, error);
        ATHENA_TEST_CHECK(!error);
        const std::filesystem::path manifest = input / "release.athbake";
        const std::filesystem::path first = work / "first.athb";
        const std::filesystem::path second = work / "second.athb";
        const std::filesystem::path debug = work / "debug.athb";
        const std::filesystem::path debug_second = work / "debug-second.athb";
        const std::filesystem::path runtime = work / "runtime.athb";
        const std::filesystem::path legacy = work / "legacy.athb";
        ATHENA_TEST_CHECK(invoke(baker, manifest, first) == 0);
        ATHENA_TEST_CHECK(invoke(baker, manifest, second) == 0);
        ATHENA_TEST_CHECK(same_file(first, second));
        ATHENA_TEST_CHECK(invoke(baker, manifest, debug,
            "--debug-source-maps") == 0);
        ATHENA_TEST_CHECK(invoke(baker, manifest, debug_second,
            "--debug-source-maps") == 0);
        ATHENA_TEST_CHECK(same_file(debug, debug_second));
        ATHENA_TEST_CHECK(invoke(baker, manifest, runtime,
            "--runtime-sources") == 0);
        ATHENA_TEST_CHECK(invoke(baker, manifest, legacy,
            "--html-profile html1.0 --css-profile css1") == 0);

        athena::system_memory_resource memory;
        loaded_package release;
        ATHENA_TEST_CHECK(load_package(first, memory, release));
        athena_source_record_t records[2];
        athena_package_section_view_t strings;
        ATHENA_TEST_CHECK(verify_manifest(release, 0u, records, strings));
        athena_package_section_t missing;
        ATHENA_TEST_CHECK(athena_package_section_find(&release.package.header,
            release.package.payload, ATHENA_PACKAGE_SECTION_SOURCES, &missing) == 0u);
        ATHENA_TEST_CHECK(athena_package_section_find(&release.package.header,
            release.package.payload, ATHENA_PACKAGE_SECTION_SOURCE_MAPS,
            &missing) == 0u);
        release_package(memory, release);

        loaded_package debug_loaded;
        ATHENA_TEST_CHECK(load_package(debug, memory, debug_loaded));
        ATHENA_TEST_CHECK(verify_embedded(debug_loaded, input, false));
        release_package(memory, debug_loaded);
        loaded_package runtime_loaded;
        ATHENA_TEST_CHECK(load_package(runtime, memory, runtime_loaded));
        ATHENA_TEST_CHECK(verify_embedded(runtime_loaded, input, true));
        release_package(memory, runtime_loaded);
        loaded_package legacy_loaded;
        ATHENA_TEST_CHECK(load_package(legacy, memory, legacy_loaded));
        ATHENA_TEST_CHECK(legacy_loaded.package.header.html_profile ==
            ATHENA_HTML_PROFILE_HTML_1_0);
        ATHENA_TEST_CHECK(legacy_loaded.package.header.css_profile ==
            ATHENA_CSS_PROFILE_LEVEL_1);
        release_package(memory, legacy_loaded);
        ATHENA_TEST_CHECK(memory.stats().used_bytes == 0u);

        ATHENA_TEST_CHECK(rejects(baker, input / "duplicate.athbake",
            work / "duplicate.athb"));
        ATHENA_TEST_CHECK(rejects(baker, input / "escape.athbake",
            work / "escape.athb"));
        ATHENA_TEST_CHECK(rejects(baker, input / "missing.athbake",
            work / "missing.athb"));
        ATHENA_TEST_CHECK(rejects(baker, manifest, work / "bad-profile.athb",
            "--html-profile invalid"));
        return true;
    }
}

int main(int argc, char** argv)
{
    if (argc != 4)
    {
        std::fprintf(stderr,
            "usage: athena_bake_cli_smoke <athena_bake> <input-dir> <work-dir>\n");
        return 1;
    }
    if (!run(argv[1], argv[2], argv[3]))
    {
        return 1;
    }
    std::printf("athena bake CLI smoke: success\n");
    return 0;
}
