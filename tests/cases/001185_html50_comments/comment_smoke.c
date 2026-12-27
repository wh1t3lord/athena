#include "../../support/render_test.h"

#define COMMENT_CHECK(expression) \
    if (!(expression)) { printf("comment check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

static int comment_name(const athena_semantic_image_t* image, uint16_t node, const char* expected)
{
    athena_dom_node_t item;
    athena_text_view_t name;
    const size_t size = strlen(expected);
    return athena_dom_node(image, node, &item) &&
        athena_semantic_string(image, item.name_id, &name) && name.size == size &&
        memcmp(name.data, expected, size) == 0;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    athena_test_render_io_t io;
    athena_package_t package = {0};
    athena_semantic_image_t semantic = {0};
    athena_config_t config = athena_config_create();
    athena_dom_node_t comment;
    athena_text_view_t text;
    athena_status_t status;
    athena_package_reader_t reader;
    FILE* file;
    size_t file_size;
    const athena_feature_set_t features = athena_get_compiled_features();
    if (argc != 2) return 1;
    COMMENT_CHECK(athena_feature_set_contains(&features, ATHENA_FEATURE_HTML_5_0_COMMENTS) != 0u);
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
    COMMENT_CHECK(status == ATHENA_STATUS_SUCCESS && package.read_calls == 2u);
    COMMENT_CHECK((package.header.optional_features[3] & 2u) != 0u);
    COMMENT_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    COMMENT_CHECK(semantic.nodes.version == ATHENA_PACKAGE_SECTION_DOM_VERSION_2);
    COMMENT_CHECK(semantic.nodes.count == 4u && comment_name(&semantic, 1u, "head") &&
        comment_name(&semantic, 2u, "body"));
    COMMENT_CHECK(athena_dom_node(&semantic, 3u, &comment) != 0u &&
        (comment.flags & ATHENA_DOM_NODE_KIND_MASK) == ATHENA_DOM_NODE_TEXT &&
        (comment.flags & ATHENA_DOM_NODE_COMMENT) != 0u && comment.parent == 0u);
    COMMENT_CHECK(athena_semantic_string(&semantic, comment.text_id, &text) != 0u &&
        text.size == 3u && memcmp(text.data, "abc", 3u) == 0);
    COMMENT_CHECK(athena_config_set_feature(&config, ATHENA_FEATURE_HTML_5_0_COMMENTS, 0u) ==
        ATHENA_STATUS_SUCCESS);
    COMMENT_CHECK(athena_semantic_open_config(&package, &config, &semantic) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE && semantic.struct_size == 0u);
    COMMENT_CHECK(athena_config_set_feature(&config, ATHENA_FEATURE_HTML_5_0_COMMENTS, 1u) ==
        ATHENA_STATUS_SUCCESS);
    COMMENT_CHECK(athena_semantic_open_config(&package, &config, &semantic) == ATHENA_STATUS_SUCCESS &&
        semantic.nodes.count == 4u);
    printf("HTML5 comments: feature 49, DOM v2, after-body comment, runtime switches: success\n");
    return 0;
}
