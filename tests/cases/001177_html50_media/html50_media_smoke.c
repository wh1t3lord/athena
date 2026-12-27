#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "../../support/render_test.h"

#define HTML50_MEDIA_CHECK(expression) \
    if (!(expression)) { \
        printf("html5.0 media check failed at line %d\n", __LINE__); \
        return 1; \
    } \
    else ((void)0)

typedef struct html50_media_io_t
{
    char directory[1024];
    uint8_t baked[64];
    uint32_t baked_size;
    uint16_t calls;
} html50_media_io_t;

static int html50_media_equal(athena_text_view_t text, const char* expected)
{
    const size_t size = strlen(expected);
    return text.size == size && (size == 0u || memcmp(text.data, expected, size) == 0);
}

static uint16_t html50_media_find(const athena_semantic_image_t* image, const char* id)
{
    uint16_t index;
    for (index = 0u; index < image->nodes.count; ++index)
    {
        athena_dom_attribute_t attribute;
        athena_text_view_t value;
        if (athena_dom_attribute_find(image, index, athena_text_view_from_z("id"), &attribute) &&
            athena_semantic_string(image, attribute.value_id, &value) &&
            html50_media_equal(value, id)) return index;
    }
    return ATHENA_INVALID_ID16;
}

static size_t html50_media_read_file(void* user_data, const athena_resource_record_t* resource,
    athena_text_view_t path, uint32_t offset, void* destination, uint32_t bytes)
{
    html50_media_io_t* io = (html50_media_io_t*)user_data;
    char file_path[1200];
    FILE* file;
    size_t result;
    size_t directory_size;
    ++io->calls;
    if (resource->mode == ATHENA_RESOURCE_MODE_EXTERNAL_BAKED)
    {
        const athena_resource_file_header_t* header;
        if (io->baked_size < sizeof(*header) || offset < sizeof(*header)) return 0u;
        header = (const athena_resource_file_header_t*)io->baked;
        offset -= (uint32_t)sizeof(*header);
        if (offset > header->payload_size || bytes > header->payload_size - offset ||
            header->payload_size > io->baked_size - sizeof(*header)) return 0u;
        memcpy(destination, io->baked + sizeof(*header) + offset, bytes);
        return bytes;
    }
    if (resource->mode != ATHENA_RESOURCE_MODE_EXTERNAL_RUNTIME) return 0u;
    directory_size = strlen(io->directory);
    if (directory_size > sizeof(file_path) - 2u ||
        path.size > sizeof(file_path) - directory_size - 2u) return 0u;
    memcpy(file_path, io->directory, directory_size);
    file_path[directory_size] = '/';
    memcpy(file_path + directory_size + 1u, path.data, path.size);
    file_path[directory_size + 1u + path.size] = '\0';
    file = fopen(file_path, "rb");
    if (file == 0) return 0u;
    if (fseek(file, (long)offset, SEEK_SET) != 0)
    {
        fclose(file);
        return 0u;
    }
    result = fread(destination, 1u, bytes, file);
    if (fclose(file) != 0) result = 0u;
    return result;
}

static athena_status_t html50_media_open_package(const char* path, uint8_t* bytes,
    uint32_t capacity, athena_package_t* package, athena_semantic_image_t* semantic,
    athena_test_render_io_t* io)
{
    FILE* file = fopen(path, "rb");
    size_t size;
    athena_package_reader_t reader;
    athena_status_t status;
    if (file == 0) return ATHENA_STATUS_IO_ERROR;
    size = fread(bytes, 1u, capacity, file);
    fclose(file);
    if (size <= ATHENA_BINARY_HEADER_SIZE) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
    memset(io, 0, sizeof(*io));
    io->bytes = bytes;
    io->size = (uint32_t)size;
    memset(&reader, 0, sizeof(reader));
    reader.memory = bytes + ATHENA_BINARY_HEADER_SIZE;
    reader.memory_size = (uint32_t)size - ATHENA_BINARY_HEADER_SIZE;
    reader.read_callback = athena_test_render_read;
    reader.user_data = io;
    reader.runtime_flags = ATHENA_PACKAGE_RUNTIME_READ;
    status = athena_package_load(&reader, package);
    if (status != ATHENA_STATUS_SUCCESS)
    {
        printf("html5.0 media package_load: %s\n", athena_status_string(status));
        return status;
    }
    status = athena_semantic_open(package, semantic);
    if (status != ATHENA_STATUS_SUCCESS)
        printf("html5.0 media semantic_open: %s\n", athena_status_string(status));
    return status;
}

static int html50_media_check_open(const athena_semantic_image_t* image,
    const athena_config_t* config, const char* id, uint8_t kind, uint8_t state,
    const char* content, athena_media_session_t* session)
{
    athena_resource_record_t resource;
    const athena_status_t status = athena_media_open(image, config,
        html50_media_find(image, id), session);
    if (status != ATHENA_STATUS_SUCCESS)
    {
        printf("html5.0 media open status: %s = %d\n", id, (int)status);
        return 0;
    }
    if (session->kind != kind || session->state != state ||
        session->flags != ATHENA_MEDIA_METADATA_ONLY || session->position != 0u)
    {
        printf("html5.0 media state mismatch: %s, node=%u kind=%u state=%u flags=%u position=%u resource=%u size=%u version=%u\n",
            id, (unsigned int)html50_media_find(image, id),
            (unsigned int)session->kind, (unsigned int)session->state,
            (unsigned int)session->flags, (unsigned int)session->position,
            (unsigned int)session->resource_index, (unsigned int)session->struct_size,
            (unsigned int)session->struct_version);
        return 0;
    }
    if (!athena_resource_find(image->package, session->resource_index, &resource)) return 0;
    if (resource.mode == ATHENA_RESOURCE_MODE_EXTERNAL_RUNTIME && resource.content_id == 0u)
        return 1;
    if (resource.content_id != athena_bake_content_id(content, (uint32_t)strlen(content)))
    {
        printf("html5.0 media resource mismatch: %s, resource=%u content=%08X expected=%08X\n",
            id, resource.resource_index, resource.content_id,
            athena_bake_content_id(content, (uint32_t)strlen(content)));
        return 0;
    }
    return 1;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    ATHENA_ALIGNAS(64) uint8_t ordinary_bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    athena_package_t package;
    athena_package_t ordinary;
    athena_paint_frame_t ordinary_frame;
    athena_test_render_io_t io;
    athena_test_render_io_t ordinary_io;
    athena_semantic_image_t semantic;
    athena_semantic_image_t ordinary_semantic;
    athena_config_t config = athena_config_create();
    athena_media_session_t session;
    athena_media_session_t external;
    athena_media_session_t audio;
    html50_media_io_t external_io;
    uint8_t data[16];
    uint32_t done = 0u;
    if (argc != 4) return 1;
    if (strlen(argv[3]) >= sizeof(external_io.directory)) return 1;
    strcpy(external_io.directory, argv[3]);
    external_io.calls = 0u;
    {
        char path[1200];
        athena_resource_file_header_t header;
        const size_t path_size = strlen(argv[1]);
        FILE* file;
        HTML50_MEDIA_CHECK(path_size <= sizeof(path) - 11u);
        memcpy(path, argv[1], path_size);
        memcpy(path + path_size, ".resources", 11u);
        file = fopen(path, "rb");
        HTML50_MEDIA_CHECK(file != 0);
        external_io.baked_size = (uint32_t)fread(external_io.baked, 1u,
            (uint32_t)sizeof(external_io.baked), file);
        HTML50_MEDIA_CHECK(fclose(file) == 0 &&
            external_io.baked_size == sizeof(header) + 11u);
        memcpy(&header, external_io.baked, sizeof(header));
        HTML50_MEDIA_CHECK(memcmp(header.magic, "ATHR", 4u) == 0 &&
            header.format_version == 1u && header.resource_count == 1u &&
            header.payload_size == 11u);
    }
    {
        const athena_status_t open_status = html50_media_open_package(argv[1], bytes,
            (uint32_t)sizeof(bytes), &package, &semantic, &io);
        if (open_status != ATHENA_STATUS_SUCCESS)
            printf("html5.0 media package open: %s\n", athena_status_string(open_status));
        HTML50_MEDIA_CHECK(open_status == ATHENA_STATUS_SUCCESS);
    }
    HTML50_MEDIA_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    HTML50_MEDIA_CHECK(athena_test_render_open(argv[2], ordinary_bytes,
        (uint32_t)sizeof(ordinary_bytes), &ordinary, &ordinary_frame, &ordinary_io) ==
        ATHENA_STATUS_SUCCESS);
    HTML50_MEDIA_CHECK(athena_semantic_open(&ordinary, &ordinary_semantic) == ATHENA_STATUS_SUCCESS);
    HTML50_MEDIA_CHECK(athena_media_open(&ordinary_semantic, &config, 0u, &session) ==
        ATHENA_STATUS_PROFILE_MISMATCH);
    HTML50_MEDIA_CHECK(html50_media_check_open(&semantic, &config, "video", ATHENA_MEDIA_VIDEO,
        ATHENA_MEDIA_READY, "AV1MOVIE", &session));
    HTML50_MEDIA_CHECK(html50_media_check_open(&semantic, &config, "video_fallback",
        ATHENA_MEDIA_VIDEO, ATHENA_MEDIA_EXTERNAL, "AV1FALLBACK", &external));
    HTML50_MEDIA_CHECK(html50_media_check_open(&semantic, &config, "audio", ATHENA_MEDIA_AUDIO,
        ATHENA_MEDIA_EXTERNAL, "AV1AUDIO", &audio));
    HTML50_MEDIA_CHECK(html50_media_check_open(&semantic, &config, "video_src", ATHENA_MEDIA_VIDEO,
        ATHENA_MEDIA_READY, "AV1MOVIE", &session));
    HTML50_MEDIA_CHECK(athena_media_open(&semantic, &config,
        html50_media_find(&semantic, "empty"), &session) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    HTML50_MEDIA_CHECK(athena_media_open(&semantic, &config,
        html50_media_find(&semantic, "controls"), &session) == ATHENA_STATUS_INVALID_ARGUMENT);
    HTML50_MEDIA_CHECK(athena_media_open(&semantic, &config,
        ATHENA_INVALID_ID16, &session) == ATHENA_STATUS_INVALID_ARGUMENT);
    HTML50_MEDIA_CHECK(athena_media_open(&semantic, &config,
        html50_media_find(&semantic, "video"), 0) == ATHENA_STATUS_INVALID_ARGUMENT);
    HTML50_MEDIA_CHECK(athena_media_open(0, &config, 0u, &session) ==
        ATHENA_STATUS_INVALID_ARGUMENT);
    HTML50_MEDIA_CHECK(html50_media_check_open(&semantic, &config, "video", ATHENA_MEDIA_VIDEO,
        ATHENA_MEDIA_READY, "AV1MOVIE", &session));
    HTML50_MEDIA_CHECK(athena_media_read(&package, &session, data, 4u,
        html50_media_read_file, &external_io, &done) == ATHENA_STATUS_SUCCESS && done == 4u &&
        memcmp(data, "AV1M", 4u) == 0 && external_io.calls == 0u);
    HTML50_MEDIA_CHECK(athena_media_read(&package, &session, data + 4u, 8u,
        html50_media_read_file, &external_io, &done) == ATHENA_STATUS_SUCCESS && done == 4u &&
        memcmp(data, "AV1MOVIE", 8u) == 0 && session.state == ATHENA_MEDIA_ENDED &&
        external_io.calls == 0u);
    HTML50_MEDIA_CHECK(athena_media_read(&package, &external, data, 5u,
        html50_media_read_file, &external_io, &done) == ATHENA_STATUS_SUCCESS && done == 5u &&
        memcmp(data, "AV1FA", 5u) == 0 && external_io.calls == 1u);
    HTML50_MEDIA_CHECK(athena_media_read(&package, &external, data + 5u, 16u,
        html50_media_read_file, &external_io, &done) == ATHENA_STATUS_SUCCESS && done == 6u &&
        memcmp(data, "AV1FALLBACK", 11u) == 0 && external_io.calls == 2u &&
        external.state == ATHENA_MEDIA_ENDED);
    {
        athena_resource_record_t record;
        athena_status_t status;
        HTML50_MEDIA_CHECK(athena_resource_find(&package, audio.resource_index, &record));
        status = athena_media_read(&package, &audio, data, 16u,
            html50_media_read_file, &external_io, &done);
        if (status != ATHENA_STATUS_SUCCESS || done != 8u ||
            memcmp(data, "AV1AUDIO", 8u) != 0 || external_io.calls != 3u ||
            audio.state != ATHENA_MEDIA_ENDED)
        {
            printf("html5.0 media audio read: status=%d done=%u calls=%u state=%u mode=%u offset=%u size=%u source=%u data=%.*s\n",
                (int)status, (unsigned int)done, (unsigned int)external_io.calls,
                (unsigned int)audio.state, (unsigned int)record.mode,
                (unsigned int)record.data_offset, (unsigned int)record.data_size,
                (unsigned int)record.source_index, 8, data);
            return 1;
        }
    }
    HTML50_MEDIA_CHECK(athena_media_read(&package, &audio, data, 1u,
        html50_media_read_file, &external_io, &done) == ATHENA_STATUS_SUCCESS && done == 0u &&
        external_io.calls == 3u);
    HTML50_MEDIA_CHECK(html50_media_check_open(&semantic, &config, "video_fallback",
        ATHENA_MEDIA_VIDEO, ATHENA_MEDIA_EXTERNAL, "AV1FALLBACK", &external));
    external_io.baked_size = 0u;
    HTML50_MEDIA_CHECK(athena_media_read(&package, &external, data, 1u,
        html50_media_read_file, &external_io, &done) == ATHENA_STATUS_IO_ERROR &&
        done == 0u && external.position == 0u && external.state == ATHENA_MEDIA_EXTERNAL &&
        external_io.calls == 4u);
    external_io.baked_size = sizeof(athena_resource_file_header_t) + 11u;
    {
        athena_resource_record_t resource;
        athena_package_section_view_t dependencies;
        HTML50_MEDIA_CHECK(athena_resource_find(&package, 4u, &resource) &&
            resource.source_index == 4u);
        HTML50_MEDIA_CHECK(athena_resource_dependencies(&package, &resource, &dependencies) ==
            ATHENA_STATUS_SUCCESS);
        HTML50_MEDIA_CHECK(dependencies.count == 1u && dependencies.data != 0);
        {
            const athena_resource_dependency_t* dependency =
                (const athena_resource_dependency_t*)dependencies.data;
            HTML50_MEDIA_CHECK(dependency[0].relation ==
                (ATHENA_RESOURCE_DEPENDENCY_USES | ATHENA_RESOURCE_DEPENDENCY_PREFETCH));
        }
    }
    HTML50_MEDIA_CHECK(athena_media_play(&package, &session) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    HTML50_MEDIA_CHECK(athena_media_cancel(&session) == ATHENA_STATUS_SUCCESS &&
        session.state == ATHENA_MEDIA_CANCELLED && session.position == 0u);
    HTML50_MEDIA_CHECK(athena_media_read(&package, &session, data, 1u,
        html50_media_read_file, &external_io, &done) == ATHENA_STATUS_INVALID_ARGUMENT);
    HTML50_MEDIA_CHECK(athena_media_cancel(0) == ATHENA_STATUS_INVALID_ARGUMENT);
    HTML50_MEDIA_CHECK(athena_config_set_feature(&config, ATHENA_FEATURE_HTML_5_0_MEDIA, 0u) ==
        ATHENA_STATUS_SUCCESS);
    HTML50_MEDIA_CHECK(athena_media_open(&semantic, &config,
        html50_media_find(&semantic, "video"), &session) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    HTML50_MEDIA_CHECK(athena_config_set_feature(&config, ATHENA_FEATURE_HTML_5_0_MEDIA, 1u) ==
        ATHENA_STATUS_SUCCESS);
    HTML50_MEDIA_CHECK(html50_media_check_open(&semantic, &config, "video", ATHENA_MEDIA_VIDEO,
        ATHENA_MEDIA_READY, "AV1MOVIE", &session));
    printf("html5.0 media: AV1 fallback, embedded/external reads, dependency graph and statuses: success\n");
    return 0;
}
