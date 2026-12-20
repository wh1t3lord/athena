#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "athena.h"

#include <cstdio>
#include <cstring>

#define CHECK(expression)                                             \
    if (!(expression))                                                \
    {                                                                 \
        std::printf("semantic stream check failed at line %d\n", __LINE__); \
        return 1;                                                     \
    }                                                                 \
    else                                                              \
        ((void)0)

namespace
{
    struct package_io
    {
        const uint8_t* bytes;
        uint32_t size;
        uint32_t cursor;
        uint16_t reads;
    };

    struct sidecar_io
    {
        const uint8_t* bytes;
        uint32_t size;
        uint32_t limit;
        athena_semantic_stream_t* stream;
        athena_status_t cancel_status;
        uint16_t fail_resource;
        uint16_t cancel_resource;
        uint16_t last_resource;
        uint16_t reads;
    };

    size_t package_read(void* user, void* destination, uint32_t bytes)
    {
        package_io& io = *static_cast<package_io*>(user);
        if (bytes > io.size - io.cursor)
        {
            bytes = io.size - io.cursor;
        }
        std::memcpy(destination, io.bytes + io.cursor, bytes);
        io.cursor += bytes;
        ++io.reads;
        return bytes;
    }

    athena_status_t sidecar_read(void* user, uint16_t resource,
        uint32_t offset, void* destination, uint32_t bytes)
    {
        sidecar_io& io = *static_cast<sidecar_io*>(user);
        ++io.reads;
        io.last_resource = resource;
        if (resource == io.cancel_resource)
        {
            io.cancel_resource = ATHENA_INVALID_ID16;
            io.cancel_status = athena_semantic_stream_cancel(io.stream, resource);
            std::memset(destination, 0xCD, bytes);
            return ATHENA_STATUS_SUCCESS;
        }
        if ((resource == io.fail_resource) || (offset > io.limit) ||
            (bytes > io.limit - offset))
        {
            return ATHENA_STATUS_IO_ERROR;
        }
        std::memcpy(destination, io.bytes + offset, bytes);
        return ATHENA_STATUS_SUCCESS;
    }

    uint32_t read_file(const char* path, uint8_t* destination, uint32_t capacity)
    {
        FILE* file = std::fopen(path, "rb");
        if (file == 0)
        {
            return 0u;
        }
        const size_t bytes = std::fread(destination, 1u, capacity, file);
        std::fclose(file);
        return (uint32_t)bytes;
    }

    athena_status_t load_package(const uint8_t* bytes, uint32_t size,
        athena_package_t& package, package_io& io)
    {
        athena_package_reader_t reader;
        std::memset(&reader, 0, sizeof(reader));
        std::memset(&io, 0, sizeof(io));
        io.bytes = bytes;
        io.size = size;
        reader.memory = const_cast<uint8_t*>(bytes) + ATHENA_BINARY_HEADER_SIZE;
        reader.memory_size = size - ATHENA_BINARY_HEADER_SIZE;
        reader.read_callback = package_read;
        reader.user_data = &io;
        reader.runtime_flags = ATHENA_PACKAGE_RUNTIME_READ;
        return athena_package_load(&reader, &package);
    }

    athena_status_t open_session(const athena_package_t& package,
        const uint8_t* sidecar, uint32_t sidecar_size, void* memory,
        uint32_t memory_bytes, const athena_semantic_stream_config_t& config,
        athena_semantic_stream_t& stream, sidecar_io& io)
    {
        std::memset(&io, 0, sizeof(io));
        io.bytes = sidecar;
        io.size = sidecar_size;
        io.limit = sidecar_size;
        io.fail_resource = ATHENA_INVALID_ID16;
        io.cancel_resource = ATHENA_INVALID_ID16;
        const athena_status_t status = athena_semantic_stream_open(&package,
            reinterpret_cast<const athena_chunk_file_header_t*>(sidecar),
            sidecar_size, memory, memory_bytes, &config, sidecar_read, &io, &stream);
        if (status == ATHENA_STATUS_SUCCESS)
        {
            io.stream = &stream;
        }
        return status;
    }
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t main_bytes[4096];
    ATHENA_ALIGNAS(64) uint8_t golden_bytes[4096];
    ATHENA_ALIGNAS(64) uint8_t sidecar[4096];
    ATHENA_ALIGNAS(16) uint8_t memory[65536];
    ATHENA_ALIGNAS(16) uint8_t second_memory[65536];
    if (argc != 4)
    {
        return 1;
    }
    const uint32_t main_size = read_file(argv[1], main_bytes, sizeof(main_bytes));
    const uint32_t golden_size = read_file(argv[2], golden_bytes, sizeof(golden_bytes));
    const uint32_t sidecar_size = read_file(argv[3], sidecar, sizeof(sidecar));
    CHECK(main_size == 1024u && golden_size == 2624u && sidecar_size == 1886u);
    CHECK(athena_bake_content_id(main_bytes, main_size) == 0xA6ACFF83u);
    CHECK(athena_bake_content_id(sidecar, sidecar_size) == 0xE1BF0E30u);

    athena_package_t package;
    athena_package_t golden_package;
    package_io io;
    package_io golden_io;
    CHECK(load_package(main_bytes, main_size, package, io) == ATHENA_STATUS_SUCCESS);
    CHECK(package.read_calls == 2u && io.reads == 2u);
    CHECK(load_package(golden_bytes, golden_size, golden_package, golden_io) ==
        ATHENA_STATUS_SUCCESS);
    athena_semantic_image_t golden_image;
    CHECK(athena_semantic_open(&golden_package, &golden_image) == ATHENA_STATUS_SUCCESS);
    athena_semantic_image_t rejected_image;
    CHECK(athena_semantic_open(&package, &rejected_image) ==
        ATHENA_STATUS_UNSUPPORTED_FORMAT);
    athena_package_section_t section;
    athena_package_section_view_t section_view;
    CHECK(athena_package_section_find(&package.header, package.payload,
        ATHENA_PACKAGE_SECTION_DOM, &section));
    CHECK(athena_package_section_view(&package.header, package.payload, &section,
        &section_view) == ATHENA_STATUS_UNSUPPORTED_FEATURE);

    athena_semantic_stream_config_t config = athena_semantic_stream_config_create();
    uint32_t layout_bytes = 0u;
    uint16_t alignment = 0u;
    CHECK(athena_semantic_stream_layout(&config, &layout_bytes, &alignment) ==
        ATHENA_STATUS_SUCCESS);
    CHECK(layout_bytes <= sizeof(memory) && alignment == 16u);
    athena_semantic_stream_t stream;
    sidecar_io sidecar_state;
    CHECK(open_session(package, sidecar, sidecar_size, memory, layout_bytes, config,
        stream, sidecar_state) == ATHENA_STATUS_SUCCESS);
    CHECK(open_session(package, sidecar, sidecar_size - 1u, memory, layout_bytes,
        config, stream, sidecar_state) == ATHENA_STATUS_INVALID_ARGUMENT);
    CHECK(open_session(package, sidecar, sidecar_size, memory, layout_bytes - 1u,
        config, stream, sidecar_state) == ATHENA_STATUS_INVALID_ARGUMENT);
    CHECK(open_session(package, sidecar, sidecar_size, memory, layout_bytes, config,
        stream, sidecar_state) == ATHENA_STATUS_SUCCESS);

    athena_semantic_stream_view_t views[4];
    CHECK(athena_semantic_stream_acquire(&stream, ATHENA_PACKAGE_SECTION_DOM,
        0u, 1u, &views[0]) == ATHENA_STATUS_PENDING);
    CHECK(sidecar_state.reads == 0u && views[0].bytes == 240u);
    CHECK(athena_semantic_stream_acquire(&stream, ATHENA_PACKAGE_SECTION_DOM,
        11u, 1u, &views[1]) == ATHENA_STATUS_PENDING);
    CHECK(athena_semantic_stream_acquire(&stream, ATHENA_PACKAGE_SECTION_DOM,
        30u, 9u, &views[3]) == ATHENA_STATUS_PENDING);
    uint16_t completed = 0u;
    CHECK(athena_semantic_stream_pump_io(&stream, 1u, &completed) ==
        ATHENA_STATUS_SUCCESS && completed == 1u && sidecar_state.last_resource == 3u);
    CHECK(athena_semantic_stream_pump_io(&stream, 1u, &completed) ==
        ATHENA_STATUS_SUCCESS && completed == 1u && sidecar_state.last_resource == 0u);
    CHECK(athena_semantic_stream_pump_io(&stream, 1u, &completed) ==
        ATHENA_STATUS_SUCCESS && completed == 1u && sidecar_state.last_resource == 1u);
    CHECK(athena_semantic_stream_acquire(&stream, ATHENA_PACKAGE_SECTION_DOM,
        0u, 1u, &views[0]) == ATHENA_STATUS_SUCCESS);
    CHECK(views[0].data != 0 && views[0].bytes == 240u);
    const athena_dom_node_t* root = reinterpret_cast<const athena_dom_node_t*>(views[0].data);
    CHECK(root->flags == ATHENA_DOM_NODE_DOCUMENT && root->first_child == 1u);
    CHECK(athena_semantic_stream_release_view(&stream, &views[0]) == ATHENA_STATUS_SUCCESS);
    CHECK(athena_semantic_stream_acquire(&stream, ATHENA_PACKAGE_SECTION_DOM,
        11u, 1u, &views[1]) == ATHENA_STATUS_SUCCESS);
    CHECK(views[1].first_record == 10u);
    const athena_dom_node_t* node = reinterpret_cast<const athena_dom_node_t*>(views[1].data);
    CHECK(node[1].document_id == 0u && node[1].parent != ATHENA_INVALID_ID16);
    CHECK(athena_semantic_stream_release_view(&stream, &views[1]) == ATHENA_STATUS_SUCCESS);

    const uint16_t records[] = {0u, 11u, 20u, 30u};
    for (uint16_t index = 0u; index < 4u; ++index)
    {
        athena_status_t acquire_status = athena_semantic_stream_acquire(&stream,
            ATHENA_PACKAGE_SECTION_DOM, records[index], 1u, &views[index]);
        if (acquire_status == ATHENA_STATUS_PENDING)
        {
            CHECK(athena_semantic_stream_pump_io(&stream, 8u, &completed) ==
                ATHENA_STATUS_SUCCESS);
            acquire_status = athena_semantic_stream_acquire(&stream,
                ATHENA_PACKAGE_SECTION_DOM, records[index], 1u, &views[index]);
        }
        CHECK(acquire_status == ATHENA_STATUS_SUCCESS);
    }
    athena_semantic_stream_stats_t stats;
    CHECK(athena_semantic_stream_get_stats(&stream, &stats) == ATHENA_STATUS_SUCCESS);
    CHECK(stats.resident_chunks == 4u && stats.leased_chunks == 4u);
    CHECK(athena_semantic_stream_prefetch(&stream, 4u, 1u, 0u) == ATHENA_STATUS_BUSY);
    CHECK(athena_semantic_stream_cancel(&stream, 0u) == ATHENA_STATUS_BUSY);
    for (uint16_t index = 0u; index < 4u; ++index)
    {
        CHECK(athena_semantic_stream_release_view(&stream, &views[index]) ==
            ATHENA_STATUS_SUCCESS);
    }
    CHECK(athena_semantic_stream_prefetch(&stream, 4u, 1u, 0u) ==
        ATHENA_STATUS_PENDING);
    CHECK(athena_semantic_stream_pump_io(&stream, 8u, &completed) ==
        ATHENA_STATUS_SUCCESS);
    CHECK(athena_semantic_stream_cancel(&stream, 4u) == ATHENA_STATUS_SUCCESS);
    CHECK(athena_semantic_stream_acquire(&stream, ATHENA_PACKAGE_SECTION_CSS,
        0u, 1u, &views[0]) == ATHENA_STATUS_PENDING);
    CHECK(athena_semantic_stream_pump_io(&stream, 8u, &completed) ==
        ATHENA_STATUS_SUCCESS);
    CHECK(athena_semantic_stream_acquire(&stream, ATHENA_PACKAGE_SECTION_CSS,
        0u, 1u, &views[0]) == ATHENA_STATUS_SUCCESS && views[0].record_count == 4u);
    CHECK(athena_semantic_stream_release_view(&stream, &views[0]) == ATHENA_STATUS_SUCCESS);
    CHECK(athena_semantic_stream_get_stats(&stream, &stats) == ATHENA_STATUS_SUCCESS);
    CHECK(stats.evictions >= 1u && stats.resident_chunks <= 4u && stats.hits >= 5u);

    athena_semantic_stream_range_t range;
    CHECK(athena_semantic_stream_range_start(&stream, ATHENA_PACKAGE_SECTION_DOM,
        0u, golden_image.nodes.size, 1u, 0u, &range) == ATHENA_STATUS_SUCCESS);
    athena_semantic_stream_range_t other_range;
    CHECK(athena_semantic_stream_range_start(&stream, ATHENA_PACKAGE_SECTION_STRINGS,
        0u, 10u, 1u, 0u, &other_range) == ATHENA_STATUS_BUSY);
    CHECK(athena_semantic_stream_range_next(&stream, &other_range, &views[0]) ==
        ATHENA_STATUS_INVALID_STATE);
    uint32_t received = 0u;
    athena_status_t range_status = ATHENA_STATUS_SUCCESS;
    while (range_status == ATHENA_STATUS_SUCCESS || range_status == ATHENA_STATUS_PENDING)
    {
        range_status = athena_semantic_stream_range_next(&stream, &range, &views[0]);
        if (range_status == ATHENA_STATUS_PENDING)
        {
            CHECK(athena_semantic_stream_pump_io(&stream, 8u, &completed) ==
                ATHENA_STATUS_SUCCESS);
            continue;
        }
        if (range_status == ATHENA_STATUS_SUCCESS)
        {
            CHECK(views[0].bytes <= golden_image.nodes.size - received);
            CHECK(std::memcmp(views[0].data, golden_image.nodes.data + received,
                views[0].bytes) == 0);
            CHECK(athena_semantic_stream_range_next(&stream, &range, &views[1]) ==
                ATHENA_STATUS_BUSY);
            received += views[0].bytes;
            CHECK(athena_semantic_stream_release_view(&stream, &views[0]) ==
                ATHENA_STATUS_SUCCESS);
        }
    }
    CHECK(range_status == ATHENA_STATUS_END_OF_STREAM && received == golden_image.nodes.size);
    CHECK(athena_semantic_stream_range_start(&stream, ATHENA_PACKAGE_SECTION_STRINGS,
        0u, golden_image.strings.size, 1u, 0u, &range) == ATHENA_STATUS_SUCCESS);
    received = 0u;
    range_status = ATHENA_STATUS_SUCCESS;
    while (range_status == ATHENA_STATUS_SUCCESS || range_status == ATHENA_STATUS_PENDING)
    {
        range_status = athena_semantic_stream_range_next(&stream, &range, &views[0]);
        if (range_status == ATHENA_STATUS_PENDING)
        {
            CHECK(athena_semantic_stream_pump_io(&stream, 8u, &completed) ==
                ATHENA_STATUS_SUCCESS);
        }
        else if (range_status == ATHENA_STATUS_SUCCESS)
        {
            CHECK(views[0].bytes <= golden_image.strings.size - received);
            CHECK(std::memcmp(views[0].data, golden_image.strings.data + received,
                views[0].bytes) == 0);
            received += views[0].bytes;
            CHECK(athena_semantic_stream_release_view(&stream, &views[0]) ==
                ATHENA_STATUS_SUCCESS);
        }
    }
    CHECK(range_status == ATHENA_STATUS_END_OF_STREAM &&
        received == golden_image.strings.size);
    CHECK(athena_semantic_stream_cancel(&stream, 5u) == ATHENA_STATUS_SUCCESS);
    CHECK(athena_semantic_stream_range_start(&stream, ATHENA_PACKAGE_SECTION_STRINGS,
        0u, golden_image.strings.size, 1u, 0u, &range) == ATHENA_STATUS_SUCCESS);
    CHECK(athena_semantic_stream_range_next(&stream, &range, &views[0]) ==
        ATHENA_STATUS_PENDING);
    CHECK(athena_semantic_stream_range_cancel(&stream, &range) == ATHENA_STATUS_SUCCESS);
    CHECK(athena_semantic_stream_pump_io(&stream, 8u, &completed) ==
        ATHENA_STATUS_SUCCESS);
    athena_semantic_stream_release(&stream);

    config.read_ahead = 1u;
    CHECK(open_session(package, sidecar, sidecar_size, memory, layout_bytes, config,
        stream, sidecar_state) == ATHENA_STATUS_SUCCESS);
    CHECK(athena_semantic_stream_acquire(&stream, ATHENA_PACKAGE_SECTION_DOM,
        0u, 9u, &views[0]) == ATHENA_STATUS_PENDING);
    CHECK(athena_semantic_stream_get_stats(&stream, &stats) == ATHENA_STATUS_SUCCESS);
    CHECK(stats.misses == 2u && stats.pending_requests == 2u);
    CHECK(athena_semantic_stream_pump_io(&stream, 1u, &completed) ==
        ATHENA_STATUS_SUCCESS && sidecar_state.last_resource == 0u);
    CHECK(athena_semantic_stream_pump_io(&stream, 1u, &completed) ==
        ATHENA_STATUS_SUCCESS && sidecar_state.last_resource == 1u);
    CHECK(athena_semantic_stream_acquire(&stream, ATHENA_PACKAGE_SECTION_DOM,
        11u, 1u, &views[0]) == ATHENA_STATUS_SUCCESS && sidecar_state.reads == 2u);
    CHECK(athena_semantic_stream_release_view(&stream, &views[0]) == ATHENA_STATUS_SUCCESS);
    athena_semantic_stream_release(&stream);

    config.read_ahead = 0u;
    CHECK(open_session(package, sidecar, sidecar_size, memory, layout_bytes, config,
        stream, sidecar_state) == ATHENA_STATUS_SUCCESS);
    sidecar_state.fail_resource = 2u;
    CHECK(athena_semantic_stream_prefetch(&stream, 2u, 1u, 0u) == ATHENA_STATUS_PENDING);
    CHECK(athena_semantic_stream_pump_io(&stream, 8u, &completed) == ATHENA_STATUS_IO_ERROR);
    sidecar_state.fail_resource = ATHENA_INVALID_ID16;
    CHECK(athena_semantic_stream_acquire(&stream, ATHENA_PACKAGE_SECTION_DOM,
        20u, 1u, &views[0]) == ATHENA_STATUS_PENDING);
    CHECK(athena_semantic_stream_pump_io(&stream, 8u, &completed) == ATHENA_STATUS_SUCCESS);
    CHECK(athena_semantic_stream_acquire(&stream, ATHENA_PACKAGE_SECTION_DOM,
        20u, 1u, &views[0]) == ATHENA_STATUS_SUCCESS);
    CHECK(athena_semantic_stream_release_view(&stream, &views[0]) == ATHENA_STATUS_SUCCESS);
    sidecar_state.limit = sidecar_size - 1u;
    CHECK(athena_semantic_stream_prefetch(&stream, 14u, 1u, 0u) == ATHENA_STATUS_PENDING);
    CHECK(athena_semantic_stream_pump_io(&stream, 8u, &completed) == ATHENA_STATUS_IO_ERROR);
    athena_semantic_stream_release(&stream);

    CHECK(open_session(package, sidecar, sidecar_size, memory, layout_bytes, config,
        stream, sidecar_state) == ATHENA_STATUS_SUCCESS);
    sidecar_state.cancel_resource = 2u;
    CHECK(athena_semantic_stream_acquire(&stream, ATHENA_PACKAGE_SECTION_DOM,
        20u, 1u, &views[0]) == ATHENA_STATUS_PENDING);
    const uint16_t cancelled_generation = views[0].generation;
    CHECK(athena_semantic_stream_pump_io(&stream, 8u, &completed) == ATHENA_STATUS_SUCCESS);
    CHECK(sidecar_state.cancel_status == ATHENA_STATUS_SUCCESS);
    CHECK(athena_semantic_stream_acquire(&stream, ATHENA_PACKAGE_SECTION_DOM,
        20u, 1u, &views[0]) == ATHENA_STATUS_PENDING);
    CHECK(views[0].generation != cancelled_generation);
    CHECK(athena_semantic_stream_pump_io(&stream, 8u, &completed) == ATHENA_STATUS_SUCCESS);
    CHECK(athena_semantic_stream_acquire(&stream, ATHENA_PACKAGE_SECTION_DOM,
        20u, 1u, &views[0]) == ATHENA_STATUS_SUCCESS);
    CHECK(views[0].data[0] != 0xCDu && views[0].data[1] != 0xCDu);
    CHECK(athena_semantic_stream_release_view(&stream, &views[0]) == ATHENA_STATUS_SUCCESS);
    athena_semantic_stream_release(&stream);

    athena_semantic_stream_t second_stream;
    sidecar_io second_state;
    CHECK(open_session(package, sidecar, sidecar_size, memory, layout_bytes, config,
        stream, sidecar_state) == ATHENA_STATUS_SUCCESS);
    CHECK(open_session(package, sidecar, sidecar_size, second_memory, layout_bytes, config,
        second_stream, second_state) == ATHENA_STATUS_SUCCESS);
    CHECK(athena_semantic_stream_acquire(&stream, ATHENA_PACKAGE_SECTION_DOM,
        0u, 1u, &views[0]) == ATHENA_STATUS_PENDING);
    CHECK(athena_semantic_stream_acquire(&second_stream, ATHENA_PACKAGE_SECTION_DOM,
        11u, 1u, &views[1]) == ATHENA_STATUS_PENDING);
    CHECK(athena_semantic_stream_pump_io(&second_stream, 8u, &completed) ==
        ATHENA_STATUS_SUCCESS && second_state.last_resource == 1u);
    CHECK(athena_semantic_stream_pump_io(&stream, 8u, &completed) ==
        ATHENA_STATUS_SUCCESS && sidecar_state.last_resource == 0u);
    CHECK(athena_semantic_stream_acquire(&stream, ATHENA_PACKAGE_SECTION_DOM,
        0u, 1u, &views[0]) == ATHENA_STATUS_SUCCESS);
    CHECK(athena_semantic_stream_acquire(&second_stream, ATHENA_PACKAGE_SECTION_DOM,
        11u, 1u, &views[1]) == ATHENA_STATUS_SUCCESS);
    CHECK(views[0].data != views[1].data);
    CHECK(athena_semantic_stream_release_view(&stream, &views[0]) == ATHENA_STATUS_SUCCESS);
    CHECK(athena_semantic_stream_release_view(&second_stream, &views[1]) == ATHENA_STATUS_SUCCESS);
    athena_semantic_stream_release(&stream);
    athena_semantic_stream_release(&second_stream);

    config.runtime_flags = 0u;
    CHECK(open_session(package, sidecar, sidecar_size, memory, layout_bytes, config,
        stream, sidecar_state) == ATHENA_STATUS_SUCCESS);
    CHECK(athena_semantic_stream_acquire(&stream, ATHENA_PACKAGE_SECTION_DOM,
        0u, 1u, &views[0]) == ATHENA_STATUS_INVALID_STATE);
    CHECK(athena_semantic_stream_set_enabled(&stream, 1u) == ATHENA_STATUS_SUCCESS);
    CHECK(athena_semantic_stream_acquire(&stream, ATHENA_PACKAGE_SECTION_DOM,
        0u, 1u, &views[0]) == ATHENA_STATUS_PENDING);
    CHECK(athena_semantic_stream_pump_io(&stream, 8u, &completed) == ATHENA_STATUS_SUCCESS);
    CHECK(athena_semantic_stream_acquire(&stream, ATHENA_PACKAGE_SECTION_DOM,
        0u, 1u, &views[0]) == ATHENA_STATUS_SUCCESS);
    CHECK(athena_semantic_stream_release_view(&stream, &views[0]) == ATHENA_STATUS_SUCCESS);
    athena_semantic_stream_release(&stream);

    CHECK(athena_package_section_find(&package.header, package.payload,
        ATHENA_PACKAGE_SECTION_CHUNK_DIRECTORY, &section));
    athena_semantic_chunk_t chunk;
    std::memcpy(&chunk, package.payload + section.offset, sizeof(chunk));
    chunk.offset = 0xFFFFFF00u;
    std::memcpy(main_bytes + ATHENA_BINARY_HEADER_SIZE + section.offset, &chunk,
        sizeof(chunk));
    CHECK(open_session(package, sidecar, sidecar_size, memory, layout_bytes, config,
        stream, sidecar_state) == ATHENA_STATUS_UNSUPPORTED_FORMAT);

#if __cplusplus >= 202002L
    std::printf("athena semantic stream smoke: success (C++20)\n");
#else
    std::printf("athena semantic stream smoke: success (C++11)\n");
#endif
    return 0;
}
