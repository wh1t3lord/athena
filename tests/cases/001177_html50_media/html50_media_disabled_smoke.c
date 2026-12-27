#include "../../support/render_test.h"

static athena_status_t html50_media_disabled_open(const char* path, uint8_t* bytes,
    uint32_t capacity, athena_package_t* package, athena_test_render_io_t* io)
{
    FILE* file = fopen(path, "rb");
    size_t size;
    athena_package_reader_t reader;
    if (file == 0) return ATHENA_STATUS_IO_ERROR;
    size = fread(bytes, 1u, capacity, file);
    if (fclose(file) != 0 || size <= ATHENA_BINARY_HEADER_SIZE)
        return ATHENA_STATUS_UNSUPPORTED_FORMAT;
    memset(io, 0, sizeof(*io));
    io->bytes = bytes;
    io->size = (uint32_t)size;
    memset(&reader, 0, sizeof(reader));
    reader.memory = bytes + ATHENA_BINARY_HEADER_SIZE;
    reader.memory_size = (uint32_t)size - ATHENA_BINARY_HEADER_SIZE;
    reader.read_callback = athena_test_render_read;
    reader.user_data = io;
    reader.runtime_flags = ATHENA_PACKAGE_RUNTIME_READ;
    return athena_package_load(&reader, package);
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    athena_package_t package = {0};
    athena_test_render_io_t io;
    athena_semantic_image_t semantic = {0};
    athena_config_t config = athena_config_create();
    athena_media_session_t session;
    uint32_t done = 0u;
    const athena_feature_set_t features = athena_get_compiled_features();
    if (argc != 2) return 1;
    if (athena_feature_set_contains(&features, ATHENA_FEATURE_HTML_5_0_MEDIA) != 0u) return 1;
    if (athena_media_open(&semantic, &config, 0u, &session) != ATHENA_STATUS_NOT_COMPILED)
        return 1;
    if (athena_media_read(&package, &session, 0, 0u, 0, 0, &done) != ATHENA_STATUS_NOT_COMPILED)
        return 1;
    if (athena_media_play(&package, &session) != ATHENA_STATUS_NOT_COMPILED) return 1;
    if (html50_media_disabled_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &io) != ATHENA_STATUS_SUCCESS || package.read_calls != 2u) return 1;
    if (athena_semantic_open(&package, &semantic) != ATHENA_STATUS_SUCCESS) return 1;
    if (athena_config_set_feature(&config, ATHENA_FEATURE_HTML_5_0_MEDIA, 1u) !=
        ATHENA_STATUS_SUCCESS || athena_config_validate(&config) != ATHENA_STATUS_NOT_COMPILED)
        return 1;
    return 0;
}
