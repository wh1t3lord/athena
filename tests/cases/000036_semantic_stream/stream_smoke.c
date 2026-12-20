#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "athena.h"

#include <stdio.h>
#include <string.h>

#define CHECK(expression)                                           \
    if (!(expression))                                              \
    {                                                               \
        printf("stream C99 check failed at line %d\n", __LINE__); \
        return 1;                                                   \
    }                                                               \
    else                                                            \
        ((void)0)

typedef struct package_io_t
{
    const uint8_t* bytes;
    uint32_t size;
    uint32_t cursor;
    uint16_t reads;
} package_io_t;

typedef struct sidecar_io_t
{
    const uint8_t* bytes;
    uint32_t size;
    uint16_t reads;
} sidecar_io_t;

static size_t package_read(void* user, void* destination, uint32_t bytes)
{
    package_io_t* io = (package_io_t*)user;
    if (bytes > io->size - io->cursor)
    {
        bytes = io->size - io->cursor;
    }
    memcpy(destination, io->bytes + io->cursor, bytes);
    io->cursor += bytes;
    ++io->reads;
    return bytes;
}

static athena_status_t sidecar_read(void* user, uint16_t resource,
    uint32_t offset, void* destination, uint32_t bytes)
{
    sidecar_io_t* io = (sidecar_io_t*)user;
    (void)resource;
    ++io->reads;
    if ((offset > io->size) || (bytes > io->size - offset))
    {
        return ATHENA_STATUS_IO_ERROR;
    }
    memcpy(destination, io->bytes + offset, bytes);
    return ATHENA_STATUS_SUCCESS;
}

static athena_status_t load_package(const uint8_t* bytes, uint32_t size,
    athena_package_t* package, package_io_t* io)
{
    athena_package_reader_t reader;
    memset(&reader, 0, sizeof(reader));
    memset(io, 0, sizeof(*io));
    io->bytes = bytes;
    io->size = size;
    reader.memory = (void*)(bytes + ATHENA_BINARY_HEADER_SIZE);
    reader.memory_size = size - ATHENA_BINARY_HEADER_SIZE;
    reader.read_callback = package_read;
    reader.user_data = io;
    reader.runtime_flags = ATHENA_PACKAGE_RUNTIME_READ;
    return athena_package_load(&reader, package);
}

static uint32_t read_file(const char* path, uint8_t* destination, uint32_t capacity)
{
    FILE* file = fopen(path, "rb");
    size_t bytes;
    if (file == 0)
    {
        return 0u;
    }
    bytes = fread(destination, 1u, capacity, file);
    fclose(file);
    return (uint32_t)bytes;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t main_bytes[4096];
    ATHENA_ALIGNAS(64) uint8_t sidecar[4096];
    ATHENA_ALIGNAS(16) uint8_t memory[65536];
    uint32_t main_size;
    uint32_t sidecar_size;
    athena_package_t package;
    package_io_t io;
    sidecar_io_t sidecar_state;
    athena_semantic_stream_config_t config;
    athena_semantic_stream_t stream;
    athena_semantic_stream_view_t view;
    athena_semantic_stream_stats_t stats;
    uint32_t layout_bytes = 0u;
    uint16_t alignment = 0u;
    uint16_t completed = 0u;
    if (argc != 3)
    {
        return 1;
    }
    main_size = read_file(argv[1], main_bytes, sizeof(main_bytes));
    sidecar_size = read_file(argv[2], sidecar, sizeof(sidecar));
    CHECK(main_size == 1024u && sidecar_size == 1886u);
    CHECK(load_package(main_bytes, main_size, &package, &io) == ATHENA_STATUS_SUCCESS);
    CHECK(package.read_calls == 2u && io.reads == 2u);
    memset(&sidecar_state, 0, sizeof(sidecar_state));
    sidecar_state.bytes = sidecar;
    sidecar_state.size = sidecar_size;
    config = athena_semantic_stream_config_create();
    CHECK(athena_semantic_stream_layout(&config, &layout_bytes, &alignment) ==
        ATHENA_STATUS_SUCCESS);
    CHECK(layout_bytes <= sizeof(memory));
    CHECK(athena_semantic_stream_open(&package,
        (const athena_chunk_file_header_t*)sidecar, sidecar_size,
        memory, layout_bytes, &config, sidecar_read, &sidecar_state, &stream) ==
        ATHENA_STATUS_SUCCESS);
    CHECK(athena_semantic_stream_acquire(&stream, ATHENA_PACKAGE_SECTION_DOM,
        0u, 1u, &view) == ATHENA_STATUS_PENDING);
    CHECK(sidecar_state.reads == 0u);
    CHECK(athena_semantic_stream_pump_io(&stream, 8u, &completed) ==
        ATHENA_STATUS_SUCCESS && sidecar_state.reads == 1u);
    CHECK(athena_semantic_stream_acquire(&stream, ATHENA_PACKAGE_SECTION_DOM,
        0u, 1u, &view) == ATHENA_STATUS_SUCCESS);
    CHECK(((const athena_dom_node_t*)view.data)->flags == ATHENA_DOM_NODE_DOCUMENT);
    CHECK(athena_semantic_stream_release_view(&stream, &view) == ATHENA_STATUS_SUCCESS);
    CHECK(athena_semantic_stream_get_stats(&stream, &stats) == ATHENA_STATUS_SUCCESS);
    CHECK(stats.resident_chunks == 1u && stats.leased_chunks == 0u &&
        stats.free_slots == config.slot_count - 1u);

    {
        athena_semantic_stream_range_t range;
        uint32_t received = 0u;
        athena_status_t status = athena_semantic_stream_range_start(&stream,
            ATHENA_PACKAGE_SECTION_DOM, 0u, 816u, 1u, 0u, &range);
        CHECK(status == ATHENA_STATUS_SUCCESS);
        while ((status == ATHENA_STATUS_SUCCESS) || (status == ATHENA_STATUS_PENDING))
        {
            status = athena_semantic_stream_range_next(&stream, &range, &view);
            if (status == ATHENA_STATUS_PENDING)
            {
                CHECK(athena_semantic_stream_pump_io(&stream, 8u, &completed) ==
                    ATHENA_STATUS_SUCCESS);
            }
            else if (status == ATHENA_STATUS_SUCCESS)
            {
                received += view.bytes;
                CHECK(athena_semantic_stream_release_view(&stream, &view) ==
                    ATHENA_STATUS_SUCCESS);
            }
        }
        CHECK(status == ATHENA_STATUS_END_OF_STREAM && received == 816u);
    }
    CHECK(athena_semantic_stream_get_stats(&stream, &stats) == ATHENA_STATUS_SUCCESS);
    CHECK(stats.hits >= 1u && stats.misses >= 4u && stats.leased_chunks == 0u);
    athena_semantic_stream_release(&stream);
    printf("athena semantic stream C99 smoke: success\n");
    return 0;
}
