#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "athena.h"

#include <stdio.h>
#include <string.h>

#define ATHENA_TEST_CHECK(expression)                                  \
    if (!(expression))                                                 \
    {                                                                  \
        printf("compatibility check failed at line %d\n", __LINE__);   \
        return 1;                                                      \
    }                                                                  \
    else                                                               \
        ((void)0)

typedef struct io_state_t
{
    const athena_binary_header_t* header;
    const uint8_t* payload;
    uint32_t payload_size;
    uint32_t cursor;
    uint16_t read_calls;
} io_state_t;

static size_t read_callback(void* user_data, void* destination, uint32_t bytes)
{
    io_state_t* io = (io_state_t*)user_data;
    if (io->cursor < ATHENA_BINARY_HEADER_SIZE)
    {
        const uint32_t remaining = ATHENA_BINARY_HEADER_SIZE - io->cursor;
        if (bytes > remaining)
        {
            bytes = remaining;
        }
        memcpy(destination, (const uint8_t*)io->header + io->cursor, bytes);
    }
    else
    {
        const uint32_t payload_cursor = io->cursor - ATHENA_BINARY_HEADER_SIZE;
        if (bytes > io->payload_size - payload_cursor)
        {
            bytes = io->payload_size - payload_cursor;
        }
        if (bytes != 0u)
        {
            memcpy(destination, io->payload + payload_cursor, bytes);
        }
    }
    io->cursor += bytes;
    ++io->read_calls;
    return bytes;
}

static athena_status_t load_package(const athena_binary_header_t* header,
    const uint8_t* payload, uint32_t payload_size, athena_package_t* package,
    io_state_t* io)
{
    athena_package_reader_t reader;
    memset(&reader, 0, sizeof(reader));
    memset(io, 0, sizeof(*io));
    io->header = header;
    io->payload = payload;
    io->payload_size = payload_size;
    reader.memory = (void*)payload;
    reader.memory_size = payload_size;
    reader.read_callback = read_callback;
    reader.user_data = io;
    reader.runtime_flags = ATHENA_PACKAGE_RUNTIME_READ;
    return athena_package_load(&reader, package);
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t file[512];
    athena_binary_header_t* file_header = (athena_binary_header_t*)file;
    athena_package_t package;
    io_state_t io;
    athena_document_record_t document;
    athena_resource_record_t resource;
    size_t file_size;
    if (argc != 2)
    {
        fprintf(stderr, "usage: athena_compatibility_smoke <golden.athb>\n");
        return 1;
    }
    {
        FILE* input = fopen(argv[1], "rb");
        if (input == 0)
        {
            return 1;
        }
        file_size = fread(file, 1u, sizeof(file), input);
        fclose(input);
    }
    ATHENA_TEST_CHECK(file_size == 384u);
    ATHENA_TEST_CHECK(athena_bake_content_id(file, (uint32_t)file_size) ==
        0x0A6184C2u);
    ATHENA_TEST_CHECK(load_package(file_header, file + ATHENA_BINARY_HEADER_SIZE,
        (uint32_t)file_size - ATHENA_BINARY_HEADER_SIZE, &package, &io) ==
        ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    ATHENA_TEST_CHECK(package.header.header_size == ATHENA_BINARY_HEADER_SIZE);
    ATHENA_TEST_CHECK(package.header.format_major == ATHENA_BINARY_FORMAT_MAJOR);
    ATHENA_TEST_CHECK(package.header.format_minor == ATHENA_BINARY_FORMAT_MINOR);
    ATHENA_TEST_CHECK(package.header.format_patch == ATHENA_BINARY_FORMAT_PATCH);
    ATHENA_TEST_CHECK(package.header.serialization_abi ==
        ATHENA_BINARY_SERIALIZATION_ABI);
    ATHENA_TEST_CHECK(package.header.directory_version ==
        ATHENA_BINARY_DIRECTORY_VERSION);
    ATHENA_TEST_CHECK(package.header.document_count == 1u);
    ATHENA_TEST_CHECK(package.header.default_document_id == 0u);
    ATHENA_TEST_CHECK(package.header.section_count == 6u);
    ATHENA_TEST_CHECK(package.payload == file + ATHENA_BINARY_HEADER_SIZE);
    ATHENA_TEST_CHECK(athena_package_document_find(&package, 0u, &document) != 0u);
    ATHENA_TEST_CHECK((document.flags & ATHENA_DOCUMENT_FLAG_DEFAULT) != 0u);
    ATHENA_TEST_CHECK(athena_resource_find(&package, 0u, &resource) != 0u);
    ATHENA_TEST_CHECK(resource.mode == ATHENA_RESOURCE_MODE_METADATA);

    {
        athena_binary_header_t header = athena_binary_header_create();
        ATHENA_TEST_CHECK(athena_binary_header_validate(&header) ==
            ATHENA_STATUS_SUCCESS);
        header.format_patch = (uint16_t)(ATHENA_BINARY_FORMAT_PATCH + 7u);
        ATHENA_TEST_CHECK(athena_binary_header_validate(&header) ==
            ATHENA_STATUS_SUCCESS);
        header = athena_binary_header_create();
        header.format_minor = 0u;
        header.payload_size = 0u;
        header.payload_alignment = 64u;
        ATHENA_TEST_CHECK(load_package(&header, file + ATHENA_BINARY_HEADER_SIZE,
            0u, &package, &io) == ATHENA_STATUS_SUCCESS);
        ATHENA_TEST_CHECK(package.read_calls == 1u && io.read_calls == 1u);
        header = athena_binary_header_create();
        header.format_minor = (uint16_t)(ATHENA_BINARY_FORMAT_MINOR + 1u);
        ATHENA_TEST_CHECK(load_package(&header, file + ATHENA_BINARY_HEADER_SIZE,
            (uint32_t)file_size - ATHENA_BINARY_HEADER_SIZE, &package, &io) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        ATHENA_TEST_CHECK(package.read_calls == 1u && io.read_calls == 1u);
        header = athena_binary_header_create();
        header.format_major = (uint16_t)(ATHENA_BINARY_FORMAT_MAJOR + 1u);
        ATHENA_TEST_CHECK(athena_binary_header_validate(&header) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        ATHENA_TEST_CHECK(load_package(&header, file + ATHENA_BINARY_HEADER_SIZE,
            (uint32_t)file_size - ATHENA_BINARY_HEADER_SIZE, &package, &io) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        ATHENA_TEST_CHECK(package.read_calls == 1u && io.read_calls == 1u);
        header = athena_binary_header_create();
        header.directory_version = (uint16_t)(ATHENA_BINARY_DIRECTORY_VERSION + 1u);
        ATHENA_TEST_CHECK(athena_binary_header_validate(&header) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        ATHENA_TEST_CHECK(load_package(&header, file + ATHENA_BINARY_HEADER_SIZE,
            (uint32_t)file_size - ATHENA_BINARY_HEADER_SIZE, &package, &io) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        ATHENA_TEST_CHECK(package.read_calls == 1u && io.read_calls == 1u);
        header = athena_binary_header_create();
        header.serialization_abi++;
        ATHENA_TEST_CHECK(athena_binary_header_validate(&header) ==
            ATHENA_STATUS_UNSUPPORTED_ABI);
        ATHENA_TEST_CHECK(load_package(&header, file + ATHENA_BINARY_HEADER_SIZE,
            (uint32_t)file_size - ATHENA_BINARY_HEADER_SIZE, &package, &io) ==
            ATHENA_STATUS_UNSUPPORTED_ABI);
        ATHENA_TEST_CHECK(package.read_calls == 1u && io.read_calls == 1u);
        header = athena_binary_header_create();
        header.header_size++;
        ATHENA_TEST_CHECK(athena_binary_header_validate(&header) ==
            ATHENA_STATUS_UNSUPPORTED_VERSION);
        header = athena_binary_header_create();
        header.optional_features[ATHENA_FEATURE_WORD_COUNT - 1u] = 0x8000u;
        ATHENA_TEST_CHECK(athena_binary_header_validate(&header) ==
            ATHENA_STATUS_SUCCESS);
        header.required_features[ATHENA_FEATURE_WORD_COUNT - 1u] = 0x8000u;
        ATHENA_TEST_CHECK(athena_binary_header_validate(&header) ==
            ATHENA_STATUS_NOT_COMPILED);
        ATHENA_TEST_CHECK(load_package(&header, file + ATHENA_BINARY_HEADER_SIZE,
            (uint32_t)file_size - ATHENA_BINARY_HEADER_SIZE, &package, &io) ==
            ATHENA_STATUS_NOT_COMPILED);
        ATHENA_TEST_CHECK(package.read_calls == 1u && io.read_calls == 1u);
        {
            athena_bake_config_t bake_config = athena_bake_config_create();
            athena_bake_plan_t bake_plan;
            bake_config.document_count = 0u;
            bake_config.default_document_id = ATHENA_INVALID_ID16;
            bake_config.runtime_flags = ATHENA_BAKE_RUNTIME_WRITE;
            ATHENA_TEST_CHECK(athena_bake_measure(&bake_config, 0,
                ATHENA_PACKAGE_MAX_SECTIONS + 1u, &bake_plan) ==
                ATHENA_STATUS_UNSUPPORTED_FORMAT);
            header.required_features[ATHENA_FEATURE_WORD_COUNT - 1u] = 0u;
            header.section_count = ATHENA_PACKAGE_MAX_SECTIONS + 1u;
            ATHENA_TEST_CHECK(athena_package_directory_validate(&header, 0, 0u) ==
                ATHENA_STATUS_UNSUPPORTED_FORMAT);
        }
    }

    printf("athena compatibility smoke: success\n");
    return 0;
}
