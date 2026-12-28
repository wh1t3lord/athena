#include "../../support/render_test.h"

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    athena_test_render_io_t io;
    athena_package_t package = {0};
    athena_package_reader_t reader;
    athena_semantic_image_t semantic = {0};
    athena_config_t config = athena_config_create();
    FILE* file;
    size_t file_size;
    athena_status_t status;
    const athena_feature_set_t features = athena_get_compiled_features();
    if (argc != 2) return 1;
    if (athena_feature_set_contains(&features, ATHENA_FEATURE_HTML_5_0) == 0u ||
        athena_feature_set_contains(&features, ATHENA_FEATURE_HTML_5_0_DOCUMENT_NODES) != 0u) return 1;
    file = fopen(argv[1], "rb");
    if (file == 0) return 1;
    file_size = fread(bytes, 1u, sizeof(bytes), file);
    fclose(file);
    memset(&io, 0, sizeof(io));
    io.bytes = bytes;
    io.size = (uint32_t)file_size;
    memset(&reader, 0, sizeof(reader));
    reader.memory = bytes + ATHENA_BINARY_HEADER_SIZE;
    reader.memory_size = (uint32_t)file_size - ATHENA_BINARY_HEADER_SIZE;
    reader.read_callback = athena_test_render_read;
    reader.user_data = &io;
    reader.runtime_flags = ATHENA_PACKAGE_RUNTIME_READ;
    status = athena_package_load(&reader, &package);
    if (status != ATHENA_STATUS_SUCCESS || package.read_calls != 2u) return 1;
    if (athena_semantic_open(&package, &semantic) != ATHENA_STATUS_NOT_COMPILED) return 1;
    if (athena_semantic_open_config(&package, &config, &semantic) != ATHENA_STATUS_NOT_COMPILED) return 1;
    return 0;
}
