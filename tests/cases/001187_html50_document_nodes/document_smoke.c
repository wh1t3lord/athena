#include "../../support/render_test.h"

#define DOCUMENT_CHECK(expression) \
    if (!(expression)) { printf("document check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

static int document_name(const athena_semantic_image_t* image, uint16_t node, const char* expected)
{
    athena_dom_node_t item;
    athena_text_view_t name;
    const size_t size = strlen(expected);
    return athena_dom_node(image, node, &item) &&
        athena_semantic_string(image, item.name_id, &name) && name.size == size &&
        memcmp(name.data, expected, size) == 0;
}

static int document_text(const athena_semantic_image_t* image, uint16_t node,
    const char* expected, uint16_t flag)
{
    athena_dom_node_t item;
    athena_text_view_t text;
    const size_t size = strlen(expected);
    return athena_dom_node(image, node, &item) &&
        (item.flags & ATHENA_DOM_NODE_KIND_MASK) == ATHENA_DOM_NODE_TEXT &&
        (item.flags & flag) != 0u && athena_semantic_string(image, item.text_id, &text) &&
        text.size == size && memcmp(text.data, expected, size) == 0;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    athena_test_render_io_t io;
    athena_package_t package = {0};
    athena_semantic_image_t semantic = {0};
    athena_config_t config = athena_config_create();
    athena_dom_node_t node;
    athena_package_reader_t reader;
    FILE* file;
    size_t file_size;
    athena_status_t status;
    const athena_feature_set_t features = athena_get_compiled_features();
    if (argc != 2) return 1;
    DOCUMENT_CHECK(athena_feature_set_contains(&features, ATHENA_FEATURE_HTML_5_0_DOCUMENT_NODES) != 0u);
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
    DOCUMENT_CHECK(status == ATHENA_STATUS_SUCCESS && package.read_calls == 2u);
    DOCUMENT_CHECK((package.header.optional_features[3] & 6u) == 6u);
    DOCUMENT_CHECK((package.header.package_flags & 0x0030u) == 0x0030u);
    DOCUMENT_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    DOCUMENT_CHECK(semantic.nodes.version == ATHENA_PACKAGE_SECTION_DOM_VERSION_3);
    DOCUMENT_CHECK(semantic.nodes.count == 17u);
    DOCUMENT_CHECK(document_name(&semantic, 1u, "html"));
    DOCUMENT_CHECK(athena_dom_node(&semantic, 1u, &node) != 0u &&
        (node.flags & ATHENA_DOM_NODE_DOCTYPE) != 0u && node.text_id == ATHENA_INVALID_ID16 &&
        node.attribute_count == 0u && node.parent == 0u);
    DOCUMENT_CHECK(document_text(&semantic, 2u, "", ATHENA_DOM_NODE_PI));
    DOCUMENT_CHECK(document_name(&semantic, 2u, "COMMENT"));
    DOCUMENT_CHECK(document_text(&semantic, 3u, "-", ATHENA_DOM_NODE_COMMENT));
    DOCUMENT_CHECK(document_name(&semantic, 4u, "html") && document_name(&semantic, 5u, "head") &&
        document_name(&semantic, 6u, "body"));
    DOCUMENT_CHECK(document_text(&semantic, 16u, "do", ATHENA_DOM_NODE_COMMENT));
    DOCUMENT_CHECK(athena_dom_node(&semantic, 16u, &node) != 0u && node.parent == 4u);
    DOCUMENT_CHECK(athena_config_set_feature(&config, ATHENA_FEATURE_HTML_5_0_DOCUMENT_NODES, 0u) ==
        ATHENA_STATUS_SUCCESS);
    DOCUMENT_CHECK(athena_semantic_open_config(&package, &config, &semantic) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE && semantic.struct_size == 0u);
    DOCUMENT_CHECK(athena_config_set_feature(&config, ATHENA_FEATURE_HTML_5_0_DOCUMENT_NODES, 1u) ==
        ATHENA_STATUS_SUCCESS);
    DOCUMENT_CHECK(athena_semantic_open_config(&package, &config, &semantic) == ATHENA_STATUS_SUCCESS);
    DOCUMENT_CHECK(athena_config_set_feature(&config, ATHENA_FEATURE_HTML_5_0_COMMENTS, 0u) ==
        ATHENA_STATUS_SUCCESS);
    DOCUMENT_CHECK(athena_semantic_open_config(&package, &config, &semantic) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE && semantic.struct_size == 0u);
    DOCUMENT_CHECK(athena_config_set_feature(&config, ATHENA_FEATURE_HTML_5_0_COMMENTS, 1u) ==
        ATHENA_STATUS_SUCCESS);
    DOCUMENT_CHECK(athena_semantic_open_config(&package, &config, &semantic) == ATHENA_STATUS_SUCCESS &&
        semantic.nodes.count == 17u);
    printf("HTML5 document nodes: feature 50, DOM v3, DOCTYPE/PI/comments and runtime switches: success\n");
    return 0;
}
