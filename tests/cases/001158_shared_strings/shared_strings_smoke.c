#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "../../support/render_test.h"

#define SHARED_CHECK(expression) \
    if (!(expression)) { \
        printf("shared strings check failed at line %d\n", __LINE__); \
        return 1; \
    } \
    else ((void)0)

static athena_status_t shared_open(const char* path, uint8_t* bytes, uint32_t capacity,
    athena_package_t* package, athena_semantic_image_t* image, athena_test_render_io_t* io)
{
    size_t size;
    int valid;
    athena_package_reader_t reader;
    athena_status_t status;
    FILE* file = fopen(path, "rb");
    if (file == 0) return ATHENA_STATUS_IO_ERROR;
    size = fread(bytes, 1u, capacity, file);
    valid = size > ATHENA_BINARY_HEADER_SIZE && feof(file) && !ferror(file);
    if (fclose(file) != 0 || !valid) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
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
    return status == ATHENA_STATUS_SUCCESS ? athena_semantic_open(package, image) : status;
}

static uint16_t shared_stack_find(const athena_semantic_image_t* image,
    athena_text_view_t text)
{
    uint16_t index;
    for (index = 0u; index < image->string_table.count; ++index)
    {
        athena_text_view_t candidate;
        if (athena_semantic_string(image, index, &candidate) &&
            athena_text_view_equal(candidate, text)) return index;
    }
    return ATHENA_INVALID_ID16;
}

static uint16_t shared_node_index(const athena_semantic_image_t* image,
    athena_text_view_t id)
{
    uint16_t index;
    for (index = 0u; index < image->nodes.count; ++index)
    {
        athena_dom_node_t node;
        athena_dom_attribute_t attribute;
        athena_text_view_t text;
        if (!athena_dom_node(image, index, &node) ||
            (node.flags & ATHENA_DOM_NODE_KIND_MASK) != ATHENA_DOM_NODE_ELEMENT ||
            !athena_dom_attribute_find(image, index, athena_text_view_from_z("id"),
                &attribute) || !athena_semantic_string(image, attribute.value_id, &text))
            continue;
        if (athena_text_view_equal(text, id)) return index;
    }
    return ATHENA_INVALID_ID16;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    athena_package_t package;
    athena_semantic_image_t image;
    athena_test_render_io_t io;
    athena_dom_node_t first;
    athena_dom_node_t second;
    uint16_t first_index;
    uint16_t second_index;
    SHARED_CHECK(argc == 2);
    SHARED_CHECK(shared_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &image, &io) == ATHENA_STATUS_SUCCESS);
    SHARED_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    SHARED_CHECK(athena_dom_find_id(&image, athena_text_view_from_z("LGKDIUXG"), &first));
    SHARED_CHECK(athena_dom_find_id(&image, athena_text_view_from_z("GMIIZGAK"), &second));
    first_index = shared_node_index(&image, athena_text_view_from_z("LGKDIUXG"));
    second_index = shared_node_index(&image, athena_text_view_from_z("GMIIZGAK"));
    SHARED_CHECK(first.document_id == 0u && second.document_id == 0u &&
        first_index != second_index);
    {
        const char left[] = "LGKDIUXG";
        const char right[] = "GMIIZGAK";
        const athena_text_view_t left_view = athena_text_view_make(left, sizeof(left) - 1u);
        const athena_text_view_t right_view = athena_text_view_make(right, sizeof(right) - 1u);
        uint16_t left_id = ATHENA_INVALID_ID16;
        uint16_t right_id = ATHENA_INVALID_ID16;
        SHARED_CHECK(athena_bake_content_id(left_view.data, left_view.size) == 0x1B75C11Cu);
        SHARED_CHECK(athena_bake_content_id(right_view.data, right_view.size) == 0x1B75C11Cu);
        SHARED_CHECK(!athena_text_view_equal(left_view, right_view));
        SHARED_CHECK(athena_semantic_string_find(&image, left_view, &left_id));
        SHARED_CHECK(athena_semantic_string_find(&image, right_view, &right_id));
        SHARED_CHECK(left_id != right_id);
        SHARED_CHECK(shared_stack_find(&image, left_view) == left_id);
        SHARED_CHECK(shared_stack_find(&image, right_view) == right_id);
        SHARED_CHECK(!athena_semantic_string_find(&image,
            athena_text_view_from_z("lgkdiuxg"), &left_id) && left_id == ATHENA_INVALID_ID16);
    }
    {
        uint16_t shared_id = ATHENA_INVALID_ID16;
        uint16_t shared_nodes = 0u;
        uint16_t index;
        for (index = 0u; index < image.nodes.count; ++index)
        {
            athena_dom_node_t node;
            athena_text_view_t text;
            SHARED_CHECK(athena_dom_node(&image, index, &node));
            if ((node.flags & ATHENA_DOM_NODE_KIND_MASK) != ATHENA_DOM_NODE_TEXT) continue;
            SHARED_CHECK(athena_semantic_string(&image, node.text_id, &text));
            if (!athena_text_view_equal(text, athena_text_view_from_z("shared"))) continue;
            if (shared_nodes == 0u) shared_id = node.text_id;
            else SHARED_CHECK(shared_id == node.text_id);
            ++shared_nodes;
        }
        SHARED_CHECK(shared_nodes == 2u);
        SHARED_CHECK(shared_stack_find(&image, athena_text_view_from_z("shared")) == shared_id);
    }
    {
        athena_dom_attribute_t attribute;
        SHARED_CHECK(athena_dom_attribute_find(&image, first_index,
            athena_text_view_from_z("id"), &attribute));
        SHARED_CHECK(attribute.value_id == shared_stack_find(&image,
            athena_text_view_from_z("LGKDIUXG")));
        SHARED_CHECK(athena_dom_attribute_find(&image, second_index,
            athena_text_view_from_z("id"), &attribute));
        SHARED_CHECK(attribute.value_id == shared_stack_find(&image,
            athena_text_view_from_z("GMIIZGAK")));
    }
#if defined(__cpp_char8_t) && (__cpp_char8_t >= 201811L)
    SHARED_CHECK(athena_text_view_from_z(ATHENA_TEXT("shared")).size == 6u);
#endif
    printf("shared strings: two colliding IDs, stable shared text ID, two reads: success\n");
    return 0;
}
