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
        std::printf("resource CLI check failed at line %d\n", __LINE__); \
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
        std::filesystem::remove(output.string() + ".resources", error);
        ATHENA_TEST_CHECK(invoke(baker, manifest, output) != 0);
        ATHENA_TEST_CHECK(!std::filesystem::exists(output));
        ATHENA_TEST_CHECK(!std::filesystem::exists(output.string() + ".tmp"));
        ATHENA_TEST_CHECK(!std::filesystem::exists(output.string() + ".resources"));
        return true;
    }

    struct external_state
    {
        const uint8_t* sidecar;
        uint32_t last_offset;
        uint16_t calls;
        uint16_t max_read;
        std::string path;
    };

    size_t external_read(void* user_data,
        const athena_resource_record_t* resource, athena_text_view_t path,
        uint32_t offset, void* destination, uint32_t bytes)
    {
        external_state& state = *static_cast<external_state*>(user_data);
        ++state.calls;
        state.last_offset = offset;
        state.path.assign(path.data, path.size);
        const uint8_t* source = resource->mode == ATHENA_RESOURCE_MODE_EXTERNAL_BAKED ?
            state.sidecar + offset :
            reinterpret_cast<const uint8_t*>("RUN!!") + offset;
        if ((state.max_read != 0u) && (bytes > state.max_read))
        {
            bytes = state.max_read;
        }
        std::memcpy(destination, source, bytes);
        return bytes;
    }

    bool verify_package(const loaded_package& loaded,
        const std::filesystem::path& input,
        const std::filesystem::path& sidecar_path, bool debug)
    {
        const uint32_t html_size = (uint32_t)canonical_text_bytes(
            read_bytes(input / "index.html")).size();
        const uint32_t css_size = (uint32_t)canonical_text_bytes(
            read_bytes(input / "site.css")).size();
        ATHENA_TEST_CHECK((loaded.package.header.package_flags &
            ATHENA_PACKAGE_HAS_EXTERNAL_RESOURCES) != 0u);
        ATHENA_TEST_CHECK((loaded.package.header.package_flags &
            ATHENA_PACKAGE_REQUIRES_PRELOAD) != 0u);
        ATHENA_TEST_CHECK((loaded.package.header.package_flags &
            ATHENA_PACKAGE_SELF_CONTAINED) == 0u);
        athena_package_section_view_t resources_view;
        ATHENA_TEST_CHECK(section(loaded, ATHENA_PACKAGE_SECTION_RESOURCES,
            resources_view));
        ATHENA_TEST_CHECK(resources_view.count == 5u &&
            resources_view.stride == sizeof(athena_resource_record_t));
        athena_resource_record_t records[5];
        std::memcpy(records, resources_view.data, sizeof(records));
        const uint16_t modes[] = {ATHENA_RESOURCE_MODE_EMBEDDED,
            ATHENA_RESOURCE_MODE_METADATA, ATHENA_RESOURCE_MODE_EXTERNAL_BAKED,
            ATHENA_RESOURCE_MODE_EXTERNAL_RUNTIME, ATHENA_RESOURCE_MODE_METADATA};
        const uint32_t sizes[] = {4u, html_size, 6u, 5u, css_size};
        const uint32_t offsets[] = {0u, debug ? 4u : 0u, 16u, 0u,
            debug ? 4u + html_size : 0u};
        for (uint16_t index = 0u; index < 5u; ++index)
        {
            ATHENA_TEST_CHECK(records[index].resource_index == index);
            ATHENA_TEST_CHECK(records[index].source_index == index);
            ATHENA_TEST_CHECK(records[index].mode == modes[index]);
            ATHENA_TEST_CHECK(records[index].data_size == sizes[index]);
            ATHENA_TEST_CHECK(records[index].data_offset == offsets[index]);
            if ((index == 0u) || (debug && (index != 2u) && (index != 3u)))
            {
                ATHENA_TEST_CHECK(records[index].target_section_id ==
                    ATHENA_PACKAGE_SECTION_SOURCES);
            }
            else
            {
                ATHENA_TEST_CHECK(records[index].target_section_id == 0u);
            }
        }
        ATHENA_TEST_CHECK(records[0].dependency_count == 0u);
        ATHENA_TEST_CHECK(records[1].first_dependency_index == 0u &&
            records[1].dependency_count == 1u &&
            (records[1].flags & ATHENA_RESOURCE_FLAG_PREFETCH) != 0u);
        ATHENA_TEST_CHECK(records[2].first_dependency_index == 1u &&
            records[2].dependency_count == 1u);
        ATHENA_TEST_CHECK(records[3].dependency_count == 0u);
        ATHENA_TEST_CHECK(records[4].first_dependency_index == 2u &&
            records[4].dependency_count == 2u &&
            (records[4].flags & ATHENA_RESOURCE_FLAG_PREFETCH) != 0u);
        ATHENA_TEST_CHECK(athena_resource_find_content(&loaded.package,
            athena_bake_content_id("PACKED", 6u), &records[2]) != 0u);
        ATHENA_TEST_CHECK(records[2].resource_index == 2u);
        ATHENA_TEST_CHECK(athena_resource_find(&loaded.package, 0u, &records[0]) != 0u);
        athena_resource_data_view_t embedded;
        ATHENA_TEST_CHECK(athena_resource_data(&loaded.package, &records[0], &embedded) ==
            ATHENA_STATUS_SUCCESS);
        ATHENA_TEST_CHECK(embedded.size == 4u &&
            std::memcmp(embedded.data, "FONT", 4u) == 0);
        ATHENA_TEST_CHECK(athena_resource_data(&loaded.package, &records[2], &embedded) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        athena_package_section_view_t dependencies;
        ATHENA_TEST_CHECK(athena_resource_dependencies(&loaded.package, &records[4],
            &dependencies) == ATHENA_STATUS_SUCCESS);
        ATHENA_TEST_CHECK(dependencies.count == 2u);
        const athena_resource_dependency_t expected[] = {
            {4u, 0u, ATHENA_RESOURCE_DEPENDENCY_USES, 0u},
            {4u, 2u, (uint16_t)(ATHENA_RESOURCE_DEPENDENCY_USES |
                ATHENA_RESOURCE_DEPENDENCY_PREFETCH), 0u}};
        ATHENA_TEST_CHECK(std::memcmp(dependencies.data, expected,
            sizeof(expected)) == 0);
        ATHENA_TEST_CHECK(athena_resource_find(&loaded.package, 9u, &records[0]) == 0u);

        const std::vector<uint8_t> sidecar = read_bytes(sidecar_path);
        ATHENA_TEST_CHECK(sidecar.size() == 22u);
        athena_resource_file_header_t header;
        std::memcpy(&header, sidecar.data(), sizeof(header));
        ATHENA_TEST_CHECK(std::memcmp(header.magic, "ATHR", 4u) == 0);
        ATHENA_TEST_CHECK(header.format_version == 1u && header.resource_count == 1u);
        ATHENA_TEST_CHECK(header.payload_size == 6u && header.reserved == 0u);
        ATHENA_TEST_CHECK(std::memcmp(sidecar.data() + 16u, "PACKED", 6u) == 0);
        external_state state;
        state.sidecar = sidecar.data();
        state.last_offset = 0u;
        state.calls = 0u;
        state.max_read = 0u;
        ATHENA_TEST_CHECK(athena_resource_find(&loaded.package, 2u, &records[2]) != 0u);
        uint8_t baked[3];
        ATHENA_TEST_CHECK(athena_resource_read(&loaded.package, &records[2], 1u,
            baked, 3u, external_read, &state) == ATHENA_STATUS_SUCCESS);
        ATHENA_TEST_CHECK(std::memcmp(baked, "ACK", 3u) == 0);
        ATHENA_TEST_CHECK(state.calls == 1u && state.last_offset == 17u);
        ATHENA_TEST_CHECK(state.path == "packed.bin");
        ATHENA_TEST_CHECK(athena_resource_find(&loaded.package, 3u, &records[3]) != 0u);
        uint8_t runtime[5];
        ATHENA_TEST_CHECK(athena_resource_read(&loaded.package, &records[3], 0u,
            runtime, 5u, external_read, &state) == ATHENA_STATUS_SUCCESS);
        ATHENA_TEST_CHECK(std::memcmp(runtime, "RUN!!", 5u) == 0);
        ATHENA_TEST_CHECK(state.calls == 2u && state.last_offset == 0u);
        ATHENA_TEST_CHECK(state.path == "runtime/missing.bin");
        state.max_read = 1u;
        ATHENA_TEST_CHECK(athena_resource_read(&loaded.package, &records[3], 0u,
            runtime, 5u, external_read, &state) == ATHENA_STATUS_IO_ERROR);
        ATHENA_TEST_CHECK(state.calls == 3u);

        athena_package_section_view_t manifest;
        ATHENA_TEST_CHECK(section(loaded, ATHENA_PACKAGE_SECTION_SOURCE_MANIFEST,
            manifest));
        athena_source_record_t sources[5];
        std::memcpy(sources, manifest.data, sizeof(sources));
        ATHENA_TEST_CHECK(sources[3].content_id == 0u && sources[3].source_size == 5u);
        if (!debug)
        {
            athena_package_section_t maps;
            ATHENA_TEST_CHECK(athena_package_section_find(&loaded.package.header,
                loaded.package.payload, ATHENA_PACKAGE_SECTION_SOURCE_MAPS, &maps) == 0u);
            return true;
        }
        athena_package_section_view_t maps;
        ATHENA_TEST_CHECK(section(loaded, ATHENA_PACKAGE_SECTION_SOURCE_MAPS, maps));
        ATHENA_TEST_CHECK(maps.count == 5u);
        for (uint16_t index = 0u; index < 5u; ++index)
        {
            athena_source_map_t map;
            std::memcpy(&map, maps.data + index * sizeof(map), sizeof(map));
            ATHENA_TEST_CHECK(map.content_id == sources[index].content_id);
            ATHENA_TEST_CHECK(map.target_offset == offsets[index]);
            const uint16_t target = (index == 2u || index == 3u) ?
                (uint16_t)0u : (uint16_t)ATHENA_PACKAGE_SECTION_SOURCES;
            ATHENA_TEST_CHECK(map.target_section_id == target);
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
        ATHENA_TEST_CHECK(invoke(baker, input / "resources.athbake", first) == 0);
        ATHENA_TEST_CHECK(invoke(baker, input / "reordered.athbake", second) == 0);
        ATHENA_TEST_CHECK(same_file(first, second));
        ATHENA_TEST_CHECK(same_file(first.string() + ".resources",
            second.string() + ".resources"));
        ATHENA_TEST_CHECK(invoke(baker, input / "resources.athbake", debug,
            "--debug-source-maps") == 0);
        ATHENA_TEST_CHECK(invoke(baker, input / "reordered.athbake", debug_second,
            "--debug-source-maps") == 0);
        ATHENA_TEST_CHECK(same_file(debug, debug_second));
        ATHENA_TEST_CHECK(same_file(debug.string() + ".resources",
            debug_second.string() + ".resources"));
        athena::system_memory_resource memory;
        loaded_package release;
        ATHENA_TEST_CHECK(load_package(first, memory, release));
        ATHENA_TEST_CHECK(verify_package(release, input,
            std::filesystem::path(first.string() + ".resources"), false));
        release_package(memory, release);
        loaded_package debug_loaded;
        ATHENA_TEST_CHECK(load_package(debug, memory, debug_loaded));
        ATHENA_TEST_CHECK(verify_package(debug_loaded, input,
            std::filesystem::path(debug.string() + ".resources"), true));
        release_package(memory, debug_loaded);
        ATHENA_TEST_CHECK(memory.stats().used_bytes == 0u);
        const char* invalid[] = {"cycle.athbake", "missing-dependency.athbake",
            "missing-baked.athbake", "bad-mode.athbake", "bad-size.athbake"};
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
            "usage: athena_resource_cli_smoke <athena_bake> <input-dir> <work-dir>\n");
        return 1;
    }
    if (!run(argv[1], argv[2], argv[3]))
    {
        return 1;
    }
    std::printf("athena resource CLI smoke: success\n");
    return 0;
}
