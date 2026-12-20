#include "athena.h"

#include <stdio.h>
#include <string.h>

#define ATHENA_TEST_CHECK(expression)                                  \
    if (!(expression))                                                 \
    {                                                                  \
        printf("resource graph check failed at line %d\n", __LINE__);  \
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

typedef struct external_state_t
{
    uint8_t baked[3];
    uint8_t runtime[4];
    uint32_t last_offset;
    uint16_t calls;
    uint16_t max_read;
    char path[8];
} external_state_t;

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

static size_t read_external(void* user_data,
    const athena_resource_record_t* resource, athena_text_view_t path,
    uint32_t offset, void* destination, uint32_t bytes)
{
    external_state_t* state = (external_state_t*)user_data;
    const uint8_t* source = 0;
    ++state->calls;
    state->last_offset = offset;
    memcpy(state->path, path.data, path.size);
    state->path[path.size] = '\0';
    if (resource->mode == ATHENA_RESOURCE_MODE_EXTERNAL_BAKED)
    {
        if ((offset < 16u) || (offset - 16u > 3u) ||
            (bytes > 3u - (offset - 16u)))
        {
            return 0u;
        }
        source = state->baked + (offset - 16u);
    }
    else
    {
        if ((offset > 4u) || (bytes > 4u - offset))
        {
            return 0u;
        }
        source = state->runtime + offset;
    }
    if ((state->max_read != 0u) && (bytes > state->max_read))
    {
        bytes = state->max_read;
    }
    memcpy(destination, source, bytes);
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

static void set_resource(athena_resource_record_t* resource,
    uint16_t resource_index, uint16_t mode, uint32_t content_id,
    uint32_t data_offset, uint32_t data_size,
    uint16_t first_dependency, uint16_t dependency_count)
{
    memset(resource, 0, sizeof(*resource));
    resource->content_id = content_id;
    resource->data_offset = data_offset;
    resource->data_size = data_size;
    resource->path_size = 5u;
    resource->source_index = resource_index;
    resource->resource_index = resource_index;
    resource->mode = mode;
    resource->target_section_id = mode == ATHENA_RESOURCE_MODE_EMBEDDED ?
        ATHENA_PACKAGE_SECTION_SOURCES : 0u;
    resource->first_dependency_index = first_dependency;
    resource->dependency_count = dependency_count;
}

int main(void)
{
    const char strings[] = "a.css\0b.bin\0c.bin\0d.bin";
    const uint8_t embedded[] = {'a', 'b', 'c'};
    athena_resource_record_t resources[4];
    athena_source_record_t source_records[4];
    athena_resource_dependency_t dependencies[3];
    athena_resource_lookup_t lookup[4];
    athena_bake_section_input_t inputs[6];
    athena_bake_config_t config = athena_bake_config_create();
    athena_bake_plan_t plan;
    ATHENA_ALIGNAS(64) uint8_t file[1024];
    athena_resource_file_header_t sidecar;
    memset(&sidecar, 0, sizeof(sidecar));
    sidecar.magic[0] = (uint8_t)'A';
    sidecar.magic[1] = (uint8_t)'T';
    sidecar.magic[2] = (uint8_t)'H';
    sidecar.magic[3] = (uint8_t)'R';
    sidecar.format_version = 1u;
    sidecar.resource_count = 1u;
    sidecar.payload_size = 3u;
    size_t sidecar_size = sizeof(sidecar);
    ATHENA_TEST_CHECK(sidecar_size == 16u);

    set_resource(&resources[0], 0u, ATHENA_RESOURCE_MODE_METADATA,
        athena_bake_content_id("css!", 4u), 0u, 4u, 0u, 2u);
    resources[0].flags = ATHENA_RESOURCE_FLAG_PREFETCH;
    set_resource(&resources[1], 1u, ATHENA_RESOURCE_MODE_EMBEDDED,
        athena_bake_content_id(embedded, 3u), 0u, 3u, 2u, 1u);
    resources[1].flags = ATHENA_RESOURCE_FLAG_SHARED;
    set_resource(&resources[2], 2u, ATHENA_RESOURCE_MODE_EXTERNAL_BAKED,
        athena_bake_content_id("xyz", 3u), 16u, 3u, 3u, 0u);
    set_resource(&resources[3], 3u, ATHENA_RESOURCE_MODE_EXTERNAL_RUNTIME,
        0u, 0u, 4u, 3u, 0u);
    memset(source_records, 0, sizeof(source_records));
    for (uint16_t index = 0u; index < 4u; ++index)
    {
        source_records[index].content_id = resources[index].content_id;
        source_records[index].path_offset = (uint32_t)index * 6u;
        source_records[index].source_size = resources[index].data_size;
        source_records[index].path_size = 5u;
        source_records[index].kind = index == 0u ?
            ATHENA_SOURCE_KIND_CSS : ATHENA_SOURCE_KIND_RESOURCE;
    }
    memset(dependencies, 0, sizeof(dependencies));
    dependencies[0].source_resource_index = 0u;
    dependencies[0].target_resource_index = 1u;
    dependencies[0].relation = ATHENA_RESOURCE_DEPENDENCY_USES |
        ATHENA_RESOURCE_DEPENDENCY_PREFETCH;
    dependencies[1].source_resource_index = 0u;
    dependencies[1].target_resource_index = 2u;
    dependencies[1].relation = ATHENA_RESOURCE_DEPENDENCY_USES;
    dependencies[2].source_resource_index = 1u;
    dependencies[2].target_resource_index = 2u;
    dependencies[2].relation = ATHENA_RESOURCE_DEPENDENCY_USES;
    for (uint16_t index = 0u; index < 4u; ++index)
    {
        lookup[index].resource_index = resources[index].resource_index;
        lookup[index].record_index = index;
    }
    for (uint16_t index = 1u; index < 4u; ++index)
    {
        const athena_resource_lookup_t value = lookup[index];
        uint16_t position = index;
        while (position != 0u)
        {
            const athena_resource_record_t* previous =
                &resources[lookup[position - 1u].record_index];
            const athena_resource_record_t* current = &resources[value.record_index];
            if ((previous->content_id < current->content_id) ||
                ((previous->content_id == current->content_id) &&
                 (previous->resource_index <= current->resource_index)))
            {
                break;
            }
            lookup[position] = lookup[position - 1u];
            --position;
        }
        lookup[position] = value;
    }

    inputs[0] = input(ATHENA_PACKAGE_SECTION_RESOURCES,
        (uint16_t)sizeof(athena_resource_record_t),
        (uint32_t)sizeof(resources), 4u, resources);
    inputs[1] = input(ATHENA_PACKAGE_SECTION_SOURCE_MANIFEST,
        (uint16_t)sizeof(athena_source_record_t),
        (uint32_t)sizeof(source_records), 4u, source_records);
    inputs[2] = input(ATHENA_PACKAGE_SECTION_SOURCE_STRINGS, 1u,
        (uint32_t)sizeof(strings), (uint16_t)sizeof(strings), strings);
    inputs[3] = input(ATHENA_PACKAGE_SECTION_SOURCES, 1u,
        (uint32_t)sizeof(embedded), 3u, embedded);
    inputs[4] = input(ATHENA_PACKAGE_SECTION_RESOURCE_DEPENDENCIES,
        (uint16_t)sizeof(athena_resource_dependency_t),
        (uint32_t)sizeof(dependencies), 3u, dependencies);
    inputs[5] = input(ATHENA_PACKAGE_SECTION_RESOURCE_LOOKUP,
        (uint16_t)sizeof(athena_resource_lookup_t),
        (uint32_t)sizeof(lookup), 4u, lookup);
    config.document_count = 0u;
    config.default_document_id = ATHENA_INVALID_ID16;
    config.runtime_flags = ATHENA_BAKE_RUNTIME_WRITE;
    ATHENA_TEST_CHECK(athena_bake_measure(&config, inputs, 6u, &plan) ==
        ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(athena_bake_write(&plan, inputs, file, sizeof(file)) ==
        ATHENA_STATUS_SUCCESS);

    {
        io_state_t io;
        athena_package_reader_t reader;
        athena_package_t package;
        athena_resource_record_t resource;
        athena_resource_data_view_t data;
        athena_package_section_view_t dependencies_view;
        external_state_t external;
        memset(&io, 0, sizeof(io));
        memset(&reader, 0, sizeof(reader));
        memset(&external, 0, sizeof(external));
        memcpy(external.baked, "xyz", 3u);
        memcpy(external.runtime, "run!", 4u);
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
        ATHENA_TEST_CHECK(athena_resource_find(&package, 1u, &resource) != 0u);
        ATHENA_TEST_CHECK(athena_resource_data(&package, &resource, &data) ==
            ATHENA_STATUS_SUCCESS);
        ATHENA_TEST_CHECK(data.size == 3u && memcmp(data.data, "abc", 3u) == 0);
        ATHENA_TEST_CHECK(athena_resource_find_content(&package,
            athena_bake_content_id(embedded, 3u), &resource) != 0u);
        ATHENA_TEST_CHECK(resource.resource_index == 1u);
        ATHENA_TEST_CHECK(athena_resource_find(&package, 0u, &resource) != 0u);
        ATHENA_TEST_CHECK(athena_resource_dependencies(&package, &resource,
            &dependencies_view) == ATHENA_STATUS_SUCCESS);
        ATHENA_TEST_CHECK(dependencies_view.count == 2u);
        ATHENA_TEST_CHECK(memcmp(dependencies_view.data, dependencies,
            sizeof(athena_resource_dependency_t) * 2u) == 0);
        ATHENA_TEST_CHECK(athena_resource_data(&package, &resource, &data) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        resource.first_dependency_index = 4u;
        ATHENA_TEST_CHECK(athena_resource_dependencies(&package, &resource,
            &dependencies_view) == ATHENA_STATUS_INVALID_ARGUMENT);
        ATHENA_TEST_CHECK(athena_resource_find(&package, 9u, &resource) == 0u);

        ATHENA_TEST_CHECK(athena_resource_find(&package, 2u, &resource) != 0u);
        {
            uint8_t output[4] = {0u, 0u, 0u, 0u};
            ATHENA_TEST_CHECK(athena_resource_read(&package, &resource, 1u,
                output, 2u, read_external, &external) == ATHENA_STATUS_SUCCESS);
            ATHENA_TEST_CHECK(external.calls == 1u && external.last_offset == 17u);
            ATHENA_TEST_CHECK(memcmp(output, "yz", 2u) == 0);
            ATHENA_TEST_CHECK(strcmp(external.path, "c.bin") == 0);
            ATHENA_TEST_CHECK(athena_resource_read(&package, &resource, 0u,
                0, 0u, 0, 0) == ATHENA_STATUS_SUCCESS);
            ATHENA_TEST_CHECK(external.calls == 1u);
            external.max_read = 1u;
            ATHENA_TEST_CHECK(athena_resource_read(&package, &resource, 0u,
                output, 2u, read_external, &external) == ATHENA_STATUS_IO_ERROR);
            ATHENA_TEST_CHECK(external.calls == 2u);
            external.max_read = 0u;
            ATHENA_TEST_CHECK(athena_resource_read(&package, &resource, 3u,
                output, 1u, read_external, &external) ==
                ATHENA_STATUS_INVALID_ARGUMENT);
            ATHENA_TEST_CHECK(external.calls == 2u);
        }
        ATHENA_TEST_CHECK(athena_resource_find(&package, 3u, &resource) != 0u);
        {
            uint8_t output[4];
            ATHENA_TEST_CHECK(athena_resource_read(&package, &resource, 0u,
                output, 4u, read_external, &external) == ATHENA_STATUS_SUCCESS);
            ATHENA_TEST_CHECK(memcmp(output, "run!", 4u) == 0);
            ATHENA_TEST_CHECK(external.calls == 3u && external.last_offset == 0u);
            ATHENA_TEST_CHECK(strcmp(external.path, "d.bin") == 0);
        }
    }

    printf("athena resource graph smoke: success\n");
    return 0;
}
