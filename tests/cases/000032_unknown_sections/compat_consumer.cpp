#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#define ATHENA_BAKER_ENABLED 1
#define ATHENA_PACKAGE_LOADER_ENABLED 1
#include "athena.h"

#include <cstdio>
#include <cstring>

#define ATHENA_TEST_CHECK(expression)                                  \
    if (!(expression))                                                 \
    {                                                                  \
        std::printf("unknown section check failed at line %d\n", __LINE__); \
        return 1;                                                      \
    }                                                                  \
    else                                                               \
        ((void)0)

namespace
{
    struct io_state
    {
        const athena_binary_header_t* header;
        const uint8_t* payload;
        uint32_t payload_size;
        uint32_t cursor;
        uint16_t read_calls;
    };

    size_t read_callback(void* user_data, void* destination, uint32_t bytes)
    {
        io_state& io = *static_cast<io_state*>(user_data);
        if (io.cursor < ATHENA_BINARY_HEADER_SIZE)
        {
            const uint32_t remaining = ATHENA_BINARY_HEADER_SIZE - io.cursor;
            if (bytes > remaining)
            {
                bytes = remaining;
            }
            std::memcpy(destination,
                reinterpret_cast<const uint8_t*>(io.header) + io.cursor, bytes);
        }
        else
        {
            const uint32_t payload_cursor = io.cursor - ATHENA_BINARY_HEADER_SIZE;
            if (bytes > io.payload_size - payload_cursor)
            {
                bytes = io.payload_size - payload_cursor;
            }
            if (bytes != 0u)
            {
                std::memcpy(destination, io.payload + payload_cursor, bytes);
            }
        }
        io.cursor += bytes;
        ++io.read_calls;
        return bytes;
    }

    athena_status_t load_package(const athena_binary_header_t* header,
        const uint8_t* payload, uint32_t payload_size,
        athena_package_t& package, io_state& io)
    {
        athena_package_reader_t reader;
        std::memset(&reader, 0, sizeof(reader));
        std::memset(&io, 0, sizeof(io));
        io.header = header;
        io.payload = payload;
        io.payload_size = payload_size;
        reader.memory = const_cast<uint8_t*>(payload);
        reader.memory_size = payload_size;
        reader.read_callback = read_callback;
        reader.user_data = &io;
        reader.runtime_flags = ATHENA_PACKAGE_RUNTIME_READ;
        return athena_package_load(&reader, &package);
    }

    athena_bake_section_input_t input(uint16_t id, uint16_t flags,
        uint16_t stride, uint32_t size, uint16_t count, const void* data)
    {
        athena_bake_section_input_t input;
        std::memset(&input, 0, sizeof(input));
        input.section.id = id;
        input.section.flags = flags;
        input.section.version = ATHENA_PACKAGE_SECTION_VERSION;
        input.section.stride = stride;
        input.section.size = size;
        input.section.count = count;
        input.section.chunk_count = count != 0u ? 1u : 0u;
        input.section.alignment = stride;
        input.data = data;
        return input;
    }
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t golden[512];
    ATHENA_ALIGNAS(64) uint8_t generated[512];
    athena_package_t package;
    io_state io;
    if (argc != 2)
    {
        std::fprintf(stderr, "usage: athena_unknown_sections_smoke <golden.athb>\n");
        return 1;
    }
    {
        FILE* file = std::fopen(argv[1], "rb");
        ATHENA_TEST_CHECK(file != 0);
        const size_t bytes = std::fread(golden, 1u, sizeof(golden), file);
        std::fclose(file);
        ATHENA_TEST_CHECK(bytes == 384u);
    }
    ATHENA_TEST_CHECK(load_package(
        reinterpret_cast<athena_binary_header_t*>(golden),
        golden + ATHENA_BINARY_HEADER_SIZE,
        (uint32_t)384u - ATHENA_BINARY_HEADER_SIZE, package, io) ==
        ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    ATHENA_TEST_CHECK(package.header.section_count == 6u);
    athena_document_record_t document;
    ATHENA_TEST_CHECK(athena_package_document_find(&package, 0u, &document) != 0u);
    athena_resource_record_t resource;
    ATHENA_TEST_CHECK(athena_resource_find(&package, 1u, &resource) != 0u);
    ATHENA_TEST_CHECK(resource.mode == ATHENA_RESOURCE_MODE_METADATA);

    const uint8_t dom[] = {1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u};
    const uint8_t optional[] = {9u, 10u, 11u, 12u};
    athena_bake_section_input_t inputs[2];
    inputs[0] = input(ATHENA_PACKAGE_SECTION_DOM,
        ATHENA_PACKAGE_SECTION_REQUIRED, 4u, sizeof(dom), 2u, dom);
    inputs[1] = input(0x9000u, 0x4000u, 2u, sizeof(optional), 2u, optional);
    athena_bake_config_t config = athena_bake_config_create();
    config.document_count = 0u;
    config.default_document_id = ATHENA_INVALID_ID16;
    config.runtime_flags = ATHENA_BAKE_RUNTIME_WRITE;
    athena_bake_plan_t plan;
    ATHENA_TEST_CHECK(athena_bake_measure(&config, inputs, 2u, &plan) ==
        ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(athena_bake_write(&plan, inputs, generated,
        sizeof(generated)) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(athena_package_directory_validate(&plan.header,
        generated + ATHENA_BINARY_HEADER_SIZE, plan.header.payload_size) ==
        ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(load_package(&plan.header,
        generated + ATHENA_BINARY_HEADER_SIZE, plan.header.payload_size,
        package, io) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    athena_package_section_t section;
    ATHENA_TEST_CHECK(athena_package_section_find(&package.header,
        package.payload, ATHENA_PACKAGE_SECTION_DOM, &section) != 0u);
    ATHENA_TEST_CHECK(athena_package_section_find(&package.header,
        package.payload, 0x9000u, &section) != 0u);

    const athena_binary_header_t required_header = plan.header;
    inputs[1].section.flags = ATHENA_PACKAGE_SECTION_REQUIRED | 0x4000u;
    ATHENA_TEST_CHECK(athena_bake_measure(&config, inputs, 2u, &plan) ==
        ATHENA_STATUS_UNSUPPORTED_SECTION);
    ATHENA_TEST_CHECK(athena_bake_write(&plan, inputs, generated,
        sizeof(generated)) == ATHENA_STATUS_INVALID_ARGUMENT);
    {
        athena_package_section_t unknown;
        std::memcpy(&unknown, generated + ATHENA_BINARY_HEADER_SIZE +
            ATHENA_PACKAGE_SECTION_RECORD_SIZE, sizeof(unknown));
        unknown.flags = ATHENA_PACKAGE_SECTION_REQUIRED | 0x4000u;
        std::memcpy(generated + ATHENA_BINARY_HEADER_SIZE +
            ATHENA_PACKAGE_SECTION_RECORD_SIZE, &unknown, sizeof(unknown));
    }
    ATHENA_TEST_CHECK(load_package(&required_header,
        generated + ATHENA_BINARY_HEADER_SIZE, required_header.payload_size,
        package, io) == ATHENA_STATUS_UNSUPPORTED_SECTION);
    ATHENA_TEST_CHECK(package.read_calls == 2u && io.read_calls == 2u);

    config.optional_features[ATHENA_FEATURE_WORD_COUNT - 1u] = 0x8000u;
    inputs[1].section.flags = 0x4000u;
    ATHENA_TEST_CHECK(athena_bake_measure(&config, inputs, 2u, &plan) ==
        ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(athena_bake_write(&plan, inputs, generated,
        sizeof(generated)) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(load_package(&plan.header,
        generated + ATHENA_BINARY_HEADER_SIZE, plan.header.payload_size,
        package, io) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(package.read_calls == 2u && io.read_calls == 2u);

    config.required_features[ATHENA_FEATURE_WORD_COUNT - 1u] = 0x8000u;
    ATHENA_TEST_CHECK(athena_bake_measure(&config, inputs, 2u, &plan) ==
        ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(athena_bake_write(&plan, inputs, generated,
        sizeof(generated)) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(athena_binary_header_validate(&plan.header) ==
        ATHENA_STATUS_NOT_COMPILED);
    ATHENA_TEST_CHECK(load_package(&plan.header,
        generated + ATHENA_BINARY_HEADER_SIZE, plan.header.payload_size,
        package, io) == ATHENA_STATUS_NOT_COMPILED);
    ATHENA_TEST_CHECK(package.read_calls == 1u && io.read_calls == 1u);

    config.required_features[ATHENA_FEATURE_WORD_COUNT - 1u] = 0u;
    plan.header.format_minor = (uint16_t)(ATHENA_BINARY_FORMAT_MINOR + 1u);
    ATHENA_TEST_CHECK(athena_bake_write(&plan, inputs, generated,
        sizeof(generated)) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(load_package(&plan.header,
        generated + ATHENA_BINARY_HEADER_SIZE, plan.header.payload_size,
        package, io) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
    ATHENA_TEST_CHECK(package.read_calls == 1u && io.read_calls == 1u);

#if __cplusplus >= 202002L
    std::printf("athena unknown sections smoke: success (C++20)\n");
#else
    std::printf("athena unknown sections smoke: success (C++11)\n");
#endif
    return 0;
}
