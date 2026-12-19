#include "athena.h"

#include <stdio.h>
#include <string.h>

#define ATHENA_TEST_CHECK(expression)                                  \
    if (!(expression))                                                 \
    {                                                                  \
        printf("bake writer check failed at line %d\n", __LINE__);     \
        return 1;                                                      \
    }                                                                  \
    else                                                               \
        ((void)0)

typedef struct io_state_t
{
    const uint8_t* file;
    uint32_t file_size;
    uint32_t cursor;
    uint16_t read_calls;
} io_state_t;

static size_t read_file(void* user_data, void* destination, uint32_t bytes)
{
    io_state_t* io = (io_state_t*)user_data;
    uint32_t remaining = io->file_size - io->cursor;
    if (bytes > remaining)
    {
        bytes = remaining;
    }
    if (bytes != 0u)
    {
        memcpy(destination, io->file + io->cursor, bytes);
        io->cursor += bytes;
    }
    ++io->read_calls;
    return bytes;
}

static athena_bake_section_input_t make_input(uint16_t id, uint16_t flags,
    uint16_t stride, uint32_t size, uint16_t count, uint16_t chunks,
    uint16_t alignment, const void* data)
{
    athena_bake_section_input_t input;
    memset(&input, 0, sizeof(input));
    input.section.id = id;
    input.section.flags = flags;
    input.section.version = ATHENA_PACKAGE_SECTION_VERSION;
    input.section.stride = stride;
    input.section.size = size;
    input.section.count = count;
    input.section.chunk_count = chunks;
    input.section.alignment = alignment;
    input.data = data;
    return input;
}

int main(void)
{
    ATHENA_ALIGNAS(64) uint8_t first[512];
    ATHENA_ALIGNAS(64) uint8_t second[512];
    uint8_t dom[16];
    athena_source_record_t source;
    athena_bake_section_input_t inputs[3];
    athena_bake_config_t config = athena_bake_config_create();
    athena_bake_plan_t plan;
    athena_bake_plan_t second_plan;
    uint32_t index;
    for (index = 0u; index < sizeof(dom); ++index)
    {
        dom[index] = (uint8_t)(index + 1u);
    }
    memset(&source, 0, sizeof(source));
    source.content_id = athena_bake_content_id(dom, (uint32_t)sizeof(dom));
    source.path_size = 9u;
    source.kind = ATHENA_SOURCE_KIND_HTML;
    source.flags = ATHENA_SOURCE_FLAG_EMBEDDED;
    source.source_size = sizeof(dom);
    inputs[0] = make_input(ATHENA_PACKAGE_SECTION_DOM,
        ATHENA_PACKAGE_SECTION_REQUIRED | ATHENA_PACKAGE_SECTION_CHUNKED, 8u,
        sizeof(dom), 2u, 2u, 8u, dom);
    inputs[1] = make_input(ATHENA_PACKAGE_SECTION_SOURCE_MANIFEST, 0u,
        (uint16_t)sizeof(source), (uint32_t)sizeof(source), 1u, 1u, 16u,
        &source);
    inputs[2] = make_input(ATHENA_PACKAGE_SECTION_SOURCE_MAPS, 0u,
        (uint16_t)sizeof(athena_source_map_t), 0u, 0u, 0u, 8u, 0);

    ATHENA_TEST_CHECK(athena_bake_content_id("hello", 5u) == 0x4F9F2CABu);
    ATHENA_TEST_CHECK(athena_bake_content_id(0, 0u) == 0x811C9DC5u);
    ATHENA_TEST_CHECK(athena_bake_content_id(0, 1u) == 0u);
    ATHENA_TEST_CHECK(config.runtime_flags == 0u);
    ATHENA_TEST_CHECK(athena_bake_measure(&config, inputs, 3u, &plan) ==
        ATHENA_STATUS_INVALID_ARGUMENT);
    config.runtime_flags = ATHENA_BAKE_RUNTIME_WRITE;
    ATHENA_TEST_CHECK(athena_bake_measure(&config, inputs, 3u, &plan) ==
        ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(plan.output_size == 192u);
    ATHENA_TEST_CHECK(plan.header.payload_size == 128u);
    ATHENA_TEST_CHECK(plan.header.section_count == 3u);
    ATHENA_TEST_CHECK(plan.header.document_count == 1u);
    ATHENA_TEST_CHECK(plan.header.default_document_id == 0u);
    ATHENA_TEST_CHECK(plan.header.reserved[0] == 72u);
    ATHENA_TEST_CHECK(athena_bake_write(&plan, inputs, first, sizeof(first)) ==
        ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(athena_bake_measure(&config, inputs, 3u, &second_plan) ==
        ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(memcmp(&plan, &second_plan, sizeof(plan)) == 0);
    ATHENA_TEST_CHECK(athena_bake_write(
        &second_plan, inputs, second, sizeof(second)) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(memcmp(first, second, plan.output_size) == 0);
    ATHENA_TEST_CHECK(first[64u + 72u] == 1u);
    ATHENA_TEST_CHECK(first[64u + 88u] == 0u);
    ATHENA_TEST_CHECK(first[64u + 95u] == 0u);

    {
        io_state_t io;
        athena_package_reader_t reader;
        athena_package_t package;
        athena_package_section_t record;
        athena_package_section_view_t view;
        memset(&io, 0, sizeof(io));
        memset(&reader, 0, sizeof(reader));
        io.file = first;
        io.file_size = plan.output_size;
        reader.memory = first + ATHENA_BINARY_HEADER_SIZE;
        reader.memory_size = plan.header.payload_size;
        reader.read_callback = read_file;
        reader.user_data = &io;
        reader.runtime_flags = ATHENA_PACKAGE_RUNTIME_READ;
        ATHENA_TEST_CHECK(athena_package_load(&reader, &package) ==
            ATHENA_STATUS_SUCCESS);
        ATHENA_TEST_CHECK(package.read_calls == 2u && io.read_calls == 2u);
        ATHENA_TEST_CHECK(package.payload == first + ATHENA_BINARY_HEADER_SIZE);
        ATHENA_TEST_CHECK(athena_package_section_find(&package.header,
            package.payload, ATHENA_PACKAGE_SECTION_DOM, &record) != 0u);
        ATHENA_TEST_CHECK(record.offset == 72u && record.size == 16u);
        ATHENA_TEST_CHECK(athena_package_section_view(&package.header,
            package.payload, &record, &view) == ATHENA_STATUS_SUCCESS);
        ATHENA_TEST_CHECK(view.data == package.payload + 72u);
        ATHENA_TEST_CHECK(memcmp(view.data, dom, sizeof(dom)) == 0);
        ATHENA_TEST_CHECK(athena_package_section_find(&package.header,
            package.payload, ATHENA_PACKAGE_SECTION_SOURCE_MANIFEST, &record) != 0u);
        ATHENA_TEST_CHECK(record.offset == 96u);
        ATHENA_TEST_CHECK(athena_package_section_find(&package.header,
            package.payload, ATHENA_PACKAGE_SECTION_SOURCE_MAPS, &record) != 0u);
        ATHENA_TEST_CHECK(athena_package_section_view(&package.header,
            package.payload, &record, &view) == ATHENA_STATUS_SUCCESS);
        ATHENA_TEST_CHECK(view.data == 0 && view.size == 0u && view.count == 0u);
    }

    {
        athena_bake_section_input_t invalid = inputs[0];
        athena_bake_section_input_t pair[2];
        pair[0] = inputs[1];
        pair[1] = inputs[0];
        ATHENA_TEST_CHECK(athena_bake_measure(&config, pair, 2u, &second_plan) ==
            ATHENA_STATUS_INVALID_ARGUMENT);
        pair[1] = pair[0];
        ATHENA_TEST_CHECK(athena_bake_measure(&config, pair, 2u, &second_plan) ==
            ATHENA_STATUS_INVALID_ARGUMENT);
        invalid.data = 0;
        ATHENA_TEST_CHECK(athena_bake_measure(&config, &invalid, 1u, &second_plan) ==
            ATHENA_STATUS_INVALID_ARGUMENT);
        invalid = inputs[0];
        invalid.section.offset = 8u;
        ATHENA_TEST_CHECK(athena_bake_measure(&config, &invalid, 1u, &second_plan) ==
            ATHENA_STATUS_INVALID_ARGUMENT);
        invalid = inputs[0];
        invalid.section.stride = 0u;
        ATHENA_TEST_CHECK(athena_bake_measure(&config, &invalid, 1u, &second_plan) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        invalid = inputs[0];
        invalid.section.alignment = 3u;
        ATHENA_TEST_CHECK(athena_bake_measure(&config, &invalid, 1u, &second_plan) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        invalid = inputs[0];
        invalid.section.flags = ATHENA_PACKAGE_SECTION_EXTERNAL;
        ATHENA_TEST_CHECK(athena_bake_measure(&config, &invalid, 1u, &second_plan) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        invalid = inputs[2];
        invalid.section.flags = ATHENA_PACKAGE_SECTION_REQUIRED;
        ATHENA_TEST_CHECK(athena_bake_measure(&config, &invalid, 1u, &second_plan) ==
            ATHENA_STATUS_UNSUPPORTED_SECTION);
    }

    ATHENA_TEST_CHECK(athena_bake_write(&plan, inputs, first, 64u) ==
        ATHENA_STATUS_OUT_OF_MEMORY);
    ATHENA_TEST_CHECK(athena_bake_write(
        &plan, inputs, first + 1u, sizeof(first) - 1u) ==
        ATHENA_STATUS_INVALID_ARGUMENT);
    second_plan = plan;
    second_plan.initialized = 0u;
    ATHENA_TEST_CHECK(athena_bake_write(
        &second_plan, inputs, first, sizeof(first)) ==
        ATHENA_STATUS_INVALID_ARGUMENT);
    ATHENA_TEST_CHECK(athena_bake_measure(&config, 0, 0u, &second_plan) ==
        ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(second_plan.output_size == ATHENA_BINARY_HEADER_SIZE);
    ATHENA_TEST_CHECK(second_plan.header.payload_size == 0u);
    ATHENA_TEST_CHECK(athena_bake_write(
        &second_plan, 0, first, sizeof(first)) == ATHENA_STATUS_SUCCESS);

    printf("athena deterministic bake smoke: success\n");
    return 0;
}
