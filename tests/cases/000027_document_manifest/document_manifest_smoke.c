#include "athena.h"

#include <stdio.h>
#include <string.h>

#define ATHENA_TEST_CHECK(expression)                                  \
    if (!(expression))                                                 \
    {                                                                  \
        printf("document manifest check failed at line %d\n", __LINE__); \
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
    const uint32_t remaining = io->file_size - io->cursor;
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

static athena_bake_section_input_t input(uint16_t id, uint16_t stride,
    uint32_t size, uint16_t count, const void* data)
{
    athena_bake_section_input_t result;
    memset(&result, 0, sizeof(result));
    result.section.id = id;
    result.section.version = ATHENA_PACKAGE_SECTION_VERSION;
    result.section.stride = stride;
    result.section.size = size;
    result.section.count = count;
    result.section.chunk_count = count != 0u ? 1u : 0u;
    result.section.alignment = stride > 1u ? 4u : 1u;
    result.data = data;
    return result;
}

int main(void)
{
    static const char names[] = "home\0admin\0";
    athena_document_record_t documents[2];
    athena_document_source_t mappings[3];
    athena_document_reference_t reference;
    athena_bake_section_input_t inputs[4];
    athena_bake_config_t config = athena_bake_config_create();
    athena_bake_plan_t plan;
    ATHENA_ALIGNAS(64) uint8_t file[512];
    memset(documents, 0, sizeof(documents));
    memset(mappings, 0, sizeof(mappings));
    memset(&reference, 0, sizeof(reference));

    documents[0].name_offset = 0u;
    documents[0].name_size = 4u;
    documents[0].document_id = 0u;
    documents[0].html_source_index = 0u;
    documents[0].first_source_index = 0u;
    documents[0].source_count = 2u;
    documents[0].style_count = 1u;
    documents[0].flags = ATHENA_DOCUMENT_FLAG_DEFAULT;
    documents[1].name_offset = 5u;
    documents[1].name_size = 5u;
    documents[1].document_id = 1u;
    documents[1].html_source_index = 2u;
    documents[1].first_source_index = 2u;
    documents[1].source_count = 1u;
    documents[1].resource_count = 1u;

    mappings[0].document_id = 0u;
    mappings[0].slot = 0u;
    mappings[0].source_index = 0u;
    mappings[0].kind = ATHENA_SOURCE_KIND_HTML;
    mappings[1].document_id = 0u;
    mappings[1].slot = 1u;
    mappings[1].source_index = 1u;
    mappings[1].kind = ATHENA_SOURCE_KIND_CSS;
    mappings[2].document_id = 1u;
    mappings[2].slot = 0u;
    mappings[2].source_index = 2u;
    mappings[2].kind = ATHENA_SOURCE_KIND_RESOURCE;
    reference.source_document_id = 0u;
    reference.target_document_id = 1u;
    reference.relation = ATHENA_DOCUMENT_RELATION_NAVIGATION;
    reference.source_index = 0u;

    inputs[0] = input(ATHENA_PACKAGE_SECTION_SOURCE_STRINGS, 1u,
        (uint32_t)(sizeof(names) - 1u), (uint16_t)(sizeof(names) - 1u), names);
    inputs[1] = input(ATHENA_PACKAGE_SECTION_DOCUMENTS,
        (uint16_t)sizeof(athena_document_record_t),
        (uint32_t)sizeof(documents), 2u, documents);
    inputs[2] = input(ATHENA_PACKAGE_SECTION_DOCUMENT_REFERENCES,
        (uint16_t)sizeof(athena_document_reference_t),
        (uint32_t)sizeof(reference), 1u, &reference);
    inputs[3] = input(ATHENA_PACKAGE_SECTION_DOCUMENT_SOURCES,
        (uint16_t)sizeof(athena_document_source_t),
        (uint32_t)sizeof(mappings), 3u, mappings);
    config.document_count = 2u;
    config.default_document_id = 1u;
    config.runtime_flags = ATHENA_BAKE_RUNTIME_WRITE;
    ATHENA_TEST_CHECK(athena_bake_measure(&config, inputs, 4u, &plan) ==
        ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(athena_bake_write(&plan, inputs, file, sizeof(file)) ==
        ATHENA_STATUS_SUCCESS);

    {
        io_state_t io;
        athena_package_reader_t reader;
        athena_package_t package;
        athena_document_record_t document;
        athena_document_reference_t found_reference;
        athena_package_section_view_t sources;
        memset(&io, 0, sizeof(io));
        memset(&reader, 0, sizeof(reader));
        io.file = file;
        io.file_size = plan.output_size;
        reader.memory = file + ATHENA_BINARY_HEADER_SIZE;
        reader.memory_size = plan.header.payload_size;
        reader.read_callback = read_file;
        reader.user_data = &io;
        reader.runtime_flags = ATHENA_PACKAGE_RUNTIME_READ;
        ATHENA_TEST_CHECK(athena_package_load(&reader, &package) ==
            ATHENA_STATUS_SUCCESS);
        ATHENA_TEST_CHECK(package.read_calls == 2u && io.read_calls == 2u);
        ATHENA_TEST_CHECK(package.header.document_count == 2u);
        ATHENA_TEST_CHECK(package.header.default_document_id == 1u);
        ATHENA_TEST_CHECK(athena_package_document_find(&package, 1u, &document) != 0u);
        ATHENA_TEST_CHECK(document.name_offset == 5u && document.name_size == 5u);
        ATHENA_TEST_CHECK(document.first_source_index == 2u &&
            document.source_count == 1u);
        ATHENA_TEST_CHECK(athena_package_document_sources(&package, &document,
            &sources) == ATHENA_STATUS_SUCCESS);
        ATHENA_TEST_CHECK(sources.count == 1u && sources.size == 8u);
        {
            athena_package_section_t mapping_record;
            athena_package_section_view_t all_mappings;
            ATHENA_TEST_CHECK(athena_package_section_find(&package.header,
                package.payload, ATHENA_PACKAGE_SECTION_DOCUMENT_SOURCES,
                &mapping_record) != 0u);
            ATHENA_TEST_CHECK(athena_package_section_view(&package.header,
                package.payload, &mapping_record, &all_mappings) ==
                ATHENA_STATUS_SUCCESS);
            ATHENA_TEST_CHECK(sources.data == all_mappings.data + 16u);
        }
        ATHENA_TEST_CHECK(memcmp(sources.data, &mappings[2], sizeof(mappings[2])) == 0);
        ATHENA_TEST_CHECK(athena_package_document_find(&package, 0u, &document) != 0u);
        ATHENA_TEST_CHECK(athena_package_document_sources(&package, &document,
            &sources) == ATHENA_STATUS_SUCCESS);
        ATHENA_TEST_CHECK(sources.count == 2u && sources.size == 16u);
        ATHENA_TEST_CHECK(memcmp(sources.data, mappings, sizeof(mappings[0]) * 2u) == 0);
        document.first_source_index = 3u;
        ATHENA_TEST_CHECK(athena_package_document_sources(&package, &document,
            &sources) == ATHENA_STATUS_INVALID_ARGUMENT);
        ATHENA_TEST_CHECK(athena_package_document_find(&package, 7u, &document) == 0u);
        ATHENA_TEST_CHECK(athena_package_document_navigate(&package, 0u, 1u,
            &found_reference) != 0u);
        ATHENA_TEST_CHECK(found_reference.relation ==
            ATHENA_DOCUMENT_RELATION_NAVIGATION);
        ATHENA_TEST_CHECK(found_reference.source_index == 0u);
        ATHENA_TEST_CHECK(athena_package_document_navigate(&package, 1u, 0u,
            &found_reference) == 0u);
    }

    printf("athena document manifest smoke: success\n");
    return 0;
}
