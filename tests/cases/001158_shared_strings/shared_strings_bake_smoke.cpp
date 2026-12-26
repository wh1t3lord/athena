#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#define main shared_strings_c_main
#include "shared_strings_smoke.c"
#undef main
#include "../../support/path_test.h"

#include <chrono>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <vector>

namespace
{
    constexpr uint32_t huge_size = 65400u;

    std::vector<uint8_t> read_bytes(const std::filesystem::path& path)
    {
        std::ifstream stream(path, std::ios::binary);
        return std::vector<uint8_t>(std::istreambuf_iterator<char>(stream),
            std::istreambuf_iterator<char>());
    }

    bool write_huge(const std::filesystem::path& directory)
    {
        static const char prefix[] =
            "<!doctype html><html><head><title>Huge</title></head><body><p>";
        static const char suffix[] = "</p></body></html>\n";
        const std::vector<char> text(huge_size, 'x');
        std::ofstream stream(directory / "index.html", std::ios::binary);
        stream.write(prefix, sizeof(prefix) - 1);
        stream.write(text.data(), static_cast<std::streamsize>(text.size()));
        stream.write(suffix, sizeof(suffix) - 1);
        std::ofstream css(directory / "site.css", std::ios::binary);
        css << "body { color: #202020; }\n";
        std::ofstream manifest(directory / "huge.athbake", std::ios::binary);
        manifest << "html-profile html5.3\ncss-profile css3\n"
            "source html index.html\nsource css site.css\n";
        return stream.good() && css.good() && manifest.good();
    }

    bool write_reordered(const std::filesystem::path& directory)
    {
        std::ofstream manifest(directory / "reverse.athbake", std::ios::binary);
        manifest << "html-profile html5.3\ncss-profile css3\n"
            "source css site.css\nsource html index.html\n";
        return manifest.good();
    }

    struct sidecar_io
    {
        const uint8_t* bytes;
        uint32_t size;
        uint16_t reads;
    };

    athena_status_t read_sidecar(void* user, uint16_t resource,
        uint32_t offset, void* destination, uint32_t bytes)
    {
        sidecar_io& io = *static_cast<sidecar_io*>(user);
        (void)resource;
        ++io.reads;
        if (offset > io.size || bytes > io.size - offset) return ATHENA_STATUS_IO_ERROR;
        std::memcpy(destination, io.bytes + offset, bytes);
        return ATHENA_STATUS_SUCCESS;
    }

    athena_status_t acquire(athena_semantic_stream_t& stream, uint16_t section,
        uint16_t record, athena_semantic_stream_view_t& view)
    {
        for (uint16_t attempt = 0u; attempt < 32u; ++attempt)
        {
            const athena_status_t status = athena_semantic_stream_acquire(&stream,
                section, record, 1u, &view);
            if (status != ATHENA_STATUS_PENDING) return status;
            uint16_t completed = 0u;
            const athena_status_t pump = athena_semantic_stream_pump_io(&stream, 8u,
                &completed);
            if (pump != ATHENA_STATUS_SUCCESS) return pump;
        }
        return ATHENA_STATUS_BUSY;
    }

    bool pump(athena_semantic_stream_t& stream)
    {
        uint16_t completed = 0u;
        return athena_semantic_stream_pump_io(&stream, 8u, &completed) ==
            ATHENA_STATUS_SUCCESS;
    }
}

int main(int argc, char** argv)
{
#define SHARED_BAKE_CHECK(expression) do { \
    if (!(expression)) { \
        std::fprintf(stderr, "shared strings bake check failed at line %d\n", __LINE__); \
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
    SHARED_BAKE_CHECK(!error && !golden.empty());
    ATHENA_ALIGNAS(64) uint8_t golden_bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    SHARED_BAKE_CHECK(golden.size() <= sizeof(golden_bytes));
    std::memcpy(golden_bytes, golden.data(), golden.size());
    athena_package_t golden_package;
    athena_semantic_image_t golden_image;
    athena_test_render_io_t golden_io;
    SHARED_BAKE_CHECK(shared_open(argv[3], golden_bytes, (uint32_t)sizeof(golden_bytes),
        &golden_package, &golden_image, &golden_io) == ATHENA_STATUS_SUCCESS);
    SHARED_BAKE_CHECK(athena_test_paths::invoke(baker, input / "shared.athbake",
        work / "first.athb", "--semantic") == 0);
    SHARED_BAKE_CHECK(write_reordered(work));
    std::filesystem::copy_file(input / "index.html", work / "index.html",
        std::filesystem::copy_options::overwrite_existing, error);
    SHARED_BAKE_CHECK(!error);
    std::filesystem::copy_file(input / "site.css", work / "site.css",
        std::filesystem::copy_options::overwrite_existing, error);
    SHARED_BAKE_CHECK(!error);
    SHARED_BAKE_CHECK(athena_test_paths::invoke(baker, work / "reverse.athbake",
        work / "reverse.athb", "--semantic") == 0);
    SHARED_BAKE_CHECK(read_bytes(work / "first.athb") == golden &&
        read_bytes(work / "reverse.athb") == golden);

    const athena_text_view_t target = athena_text_view_from_z("LGKDIUXG");
    uint16_t expected_id = ATHENA_INVALID_ID16;
    SHARED_BAKE_CHECK(athena_semantic_string_find(&golden_image, target, &expected_id));
    constexpr uint32_t repetitions = 32768u;
    uint32_t checksum = 0u;
    const auto stack_start = std::chrono::steady_clock::now();
    for (uint32_t index = 0u; index < repetitions; ++index)
        checksum += shared_stack_find(&golden_image, target);
    const auto stack_end = std::chrono::steady_clock::now();
    for (uint32_t index = 0u; index < repetitions; ++index)
    {
        uint16_t found = ATHENA_INVALID_ID16;
        SHARED_BAKE_CHECK(athena_semantic_string_find(&golden_image, target, &found));
        checksum += found;
    }
    const auto binary_end = std::chrono::steady_clock::now();
    SHARED_BAKE_CHECK(checksum == static_cast<uint32_t>(expected_id) * repetitions * 2u);
    const uint64_t stack_us = static_cast<uint64_t>(std::chrono::duration_cast<
        std::chrono::microseconds>(stack_end - stack_start).count());
    const uint64_t binary_us = static_cast<uint64_t>(std::chrono::duration_cast<
        std::chrono::microseconds>(binary_end - stack_end).count());

    SHARED_BAKE_CHECK(write_huge(work));
    SHARED_BAKE_CHECK(athena_test_paths::invoke(baker, work / "huge.athbake",
        work / "huge.athb", "--semantic-stream --chunk-bytes 256") == 0);
    const std::vector<uint8_t> main_bytes = read_bytes(work / "huge.athb");
    const std::vector<uint8_t> sidecar = read_bytes(work / "huge.athb.chunks");
    SHARED_BAKE_CHECK(main_bytes.size() > ATHENA_BINARY_HEADER_SIZE &&
        main_bytes.size() < 16384u && sidecar.size() > huge_size);
    ATHENA_ALIGNAS(64) uint8_t package_bytes[16384];
    std::memcpy(package_bytes, main_bytes.data(), main_bytes.size());
    athena_package_t package;
    athena_test_render_io_t package_io = {};
    package_io.bytes = package_bytes;
    package_io.size = static_cast<uint32_t>(main_bytes.size());
    athena_package_reader_t reader = {};
    reader.memory = package_bytes + ATHENA_BINARY_HEADER_SIZE;
    reader.memory_size = static_cast<uint32_t>(main_bytes.size()) - ATHENA_BINARY_HEADER_SIZE;
    reader.read_callback = athena_test_render_read;
    reader.user_data = &package_io;
    reader.runtime_flags = ATHENA_PACKAGE_RUNTIME_READ;
    SHARED_BAKE_CHECK(athena_package_load(&reader, &package) == ATHENA_STATUS_SUCCESS);
    SHARED_BAKE_CHECK(package.read_calls == 2u && package_io.read_calls == 2u);
    athena_package_section_t string_table_section;
    SHARED_BAKE_CHECK(athena_package_section_find(&package.header, package.payload,
        ATHENA_PACKAGE_SECTION_STRING_TABLE, &string_table_section));

    athena_test_render_buffer_t sidecar_storage = {0, 0};
    SHARED_BAKE_CHECK(athena_test_render_allocate(&sidecar_storage,
        static_cast<uint32_t>(sidecar.size()), 64u));
    std::memcpy(sidecar_storage.data, sidecar.data(), sidecar.size());
    sidecar_io sidecar_state = {sidecar_storage.data, static_cast<uint32_t>(sidecar.size()), 0u};
    athena_semantic_stream_config_t config = athena_semantic_stream_config_create();
    uint32_t layout_bytes = 0u;
    uint16_t alignment = 0u;
    SHARED_BAKE_CHECK(athena_semantic_stream_layout(&config, &layout_bytes, &alignment) ==
        ATHENA_STATUS_SUCCESS && layout_bytes <= 65536u);
    ATHENA_ALIGNAS(16) uint8_t memory[65536];
    athena_semantic_stream_t stream;
    const athena_status_t stream_open_status = athena_semantic_stream_open(&package,
        reinterpret_cast<const athena_chunk_file_header_t*>(sidecar_storage.data),
        static_cast<uint32_t>(sidecar.size()), memory, layout_bytes, &config,
        read_sidecar, &sidecar_state, &stream);
    if (stream_open_status != ATHENA_STATUS_SUCCESS)
        std::fprintf(stderr, "stream open: %s\n", athena_status_string(stream_open_status));
    SHARED_BAKE_CHECK(stream_open_status == ATHENA_STATUS_SUCCESS);

    athena_interned_string_t huge = {};
    uint16_t huge_id = ATHENA_INVALID_ID16;
    for (uint16_t index = 0u; index < string_table_section.count; ++index)
    {
        athena_semantic_stream_view_t view;
        SHARED_BAKE_CHECK(acquire(stream, ATHENA_PACKAGE_SECTION_STRING_TABLE,
            index, view) == ATHENA_STATUS_SUCCESS);
        athena_interned_string_t record;
        SHARED_BAKE_CHECK(view.first_record <= index &&
            index < view.first_record + view.record_count);
        std::memcpy(&record, view.data + (index - view.first_record) * sizeof(record),
            sizeof(record));
        if (record.size > huge.size)
        {
            huge = record;
            huge_id = index;
        }
        SHARED_BAKE_CHECK(athena_semantic_stream_release_view(&stream, &view) ==
            ATHENA_STATUS_SUCCESS);
    }
    SHARED_BAKE_CHECK(huge_id != ATHENA_INVALID_ID16 && huge.size == huge_size &&
        huge.offset + huge.size <= 65535u);
    athena_semantic_stream_stats_t stats = {};
    for (uint16_t pass = 0u; pass < 8u; ++pass)
    {
        athena_semantic_stream_range_t range;
        SHARED_BAKE_CHECK(athena_semantic_stream_range_start(&stream,
            ATHENA_PACKAGE_SECTION_STRINGS, huge.offset, huge.size, 1u, 0u, &range) ==
            ATHENA_STATUS_SUCCESS);
        uint32_t received = 0u;
        athena_status_t status = ATHENA_STATUS_SUCCESS;
        while (status == ATHENA_STATUS_SUCCESS || status == ATHENA_STATUS_PENDING)
        {
            athena_semantic_stream_view_t view;
            status = athena_semantic_stream_range_next(&stream, &range, &view);
            if (status == ATHENA_STATUS_PENDING)
            {
                SHARED_BAKE_CHECK(pump(stream));
                continue;
            }
            if (status != ATHENA_STATUS_SUCCESS) break;
            SHARED_BAKE_CHECK(view.bytes != 0u && view.bytes <= huge.size - received);
            for (uint16_t index = 0u; index < view.bytes; ++index)
                SHARED_BAKE_CHECK(view.data[index] == static_cast<uint8_t>('x'));
            if (pass == 0u && received == 0u)
            {
                athena_semantic_stream_view_t other;
                SHARED_BAKE_CHECK(athena_semantic_stream_range_next(&stream, &range,
                    &other) == ATHENA_STATUS_BUSY);
            }
            received += view.bytes;
            SHARED_BAKE_CHECK(athena_semantic_stream_release_view(&stream, &view) ==
                ATHENA_STATUS_SUCCESS);
        }
        SHARED_BAKE_CHECK(status == ATHENA_STATUS_END_OF_STREAM && received == huge.size);
        SHARED_BAKE_CHECK(athena_semantic_stream_get_stats(&stream, &stats) ==
            ATHENA_STATUS_SUCCESS && stats.resident_chunks <= config.slot_count &&
            stats.leased_chunks == 0u);
    }
    SHARED_BAKE_CHECK(stats.evictions != 0u && stats.hits != 0u && stats.misses != 0u);
    athena_semantic_stream_release(&stream);
    athena_test_render_free(&sidecar_storage);
    std::printf("shared strings: collision 0x1B75C11C, huge %u bytes, stack %llu us, "
        "binary %llu us, evictions %u, memory %u bytes: success\n",
        static_cast<unsigned int>(huge_size),
        static_cast<unsigned long long>(stack_us),
        static_cast<unsigned long long>(binary_us),
        static_cast<unsigned int>(stats.evictions),
        static_cast<unsigned int>(layout_bytes));
    return 0;
#undef SHARED_BAKE_CHECK
}
