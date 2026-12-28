#include "../../support/render_test.h"

#define DOCTYPE_CHECK(expression) \
    if (!(expression)) { printf("doctype check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)

static athena_status_t doctype_load(const char* path, athena_package_t* package,
    athena_semantic_image_t* image, uint8_t* bytes)
{
    athena_test_render_io_t io;
    athena_package_reader_t reader;
    FILE* file = fopen(path, "rb");
    size_t file_size;
    if (file == 0) return ATHENA_STATUS_IO_ERROR;
    file_size = fread(bytes, 1u, ATHENA_TEST_RENDER_PACKAGE_CAPACITY, file);
    fclose(file);
    if (file_size == 0u || file_size > ATHENA_TEST_RENDER_PACKAGE_CAPACITY)
        return ATHENA_STATUS_IO_ERROR;
    memset(&io, 0, sizeof(io));
    io.bytes = bytes;
    io.size = (uint32_t)file_size;
    memset(&reader, 0, sizeof(reader));
    reader.memory = bytes + ATHENA_BINARY_HEADER_SIZE;
    reader.memory_size = (uint32_t)file_size - ATHENA_BINARY_HEADER_SIZE;
    reader.read_callback = athena_test_render_read;
    reader.user_data = &io;
    reader.runtime_flags = ATHENA_PACKAGE_RUNTIME_READ;
    {
        const athena_status_t status = athena_package_load(&reader, package);
        if (status != ATHENA_STATUS_SUCCESS) return status;
    }
    if (package->read_calls != 2u) return ATHENA_STATUS_IO_ERROR;
    return athena_semantic_open(package, image);
}

static int doctype_view(athena_text_view_t view, const char* expected)
{
    const size_t size = strlen(expected);
    return view.size == size && (size == 0u || memcmp(view.data, expected, size) == 0);
}

static int doctype_case(const char* path, const char* public_expected,
    const char* system_expected, int runtime_switches)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    athena_package_t package = {0};
    athena_semantic_image_t image = {0};
    athena_package_section_t section;
    athena_package_section_view_t view;
    athena_config_t config;
    athena_dom_node_t node;
    athena_text_view_t public_id, system_id;
    DOCTYPE_CHECK(doctype_load(path, &package, &image, bytes) == ATHENA_STATUS_SUCCESS);
    DOCTYPE_CHECK(athena_package_section_find(&package.header, package.payload,
        ATHENA_PACKAGE_SECTION_DOM_DOCTYPE, &section) != 0u);
    DOCTYPE_CHECK(athena_package_section_view(&package.header, package.payload,
        &section, &view) == ATHENA_STATUS_SUCCESS);
    DOCTYPE_CHECK(view.count == 1u && view.stride == sizeof(athena_dom_doctype_t) &&
        view.version == ATHENA_PACKAGE_SECTION_VERSION && view.flags == 0u);
    DOCTYPE_CHECK(athena_semantic_doctype(&image, 1u, &public_id, &system_id) ==
        ATHENA_STATUS_SUCCESS);
    DOCTYPE_CHECK(doctype_view(public_id, public_expected) &&
        doctype_view(system_id, system_expected));
    DOCTYPE_CHECK(athena_semantic_doctype(&image, 0u, 0, 0) == ATHENA_STATUS_INVALID_ARGUMENT);
    DOCTYPE_CHECK(athena_dom_node(&image, 1u, &node) != 0u &&
        (node.flags & ATHENA_DOM_NODE_DOCTYPE) != 0u && node.attribute_count == 0u);
    if (runtime_switches)
    {
        config = athena_config_create();
        DOCTYPE_CHECK(athena_config_set_feature(&config,
            ATHENA_FEATURE_HTML_5_0_DOCUMENT_NODES, 0u) == ATHENA_STATUS_SUCCESS);
        DOCTYPE_CHECK(athena_semantic_open_config(&package, &config, &image) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE && image.struct_size == 0u);
        DOCTYPE_CHECK(athena_config_set_feature(&config,
            ATHENA_FEATURE_HTML_5_0_DOCUMENT_NODES, 1u) == ATHENA_STATUS_SUCCESS);
        DOCTYPE_CHECK(athena_semantic_open_config(&package, &config, &image) ==
            ATHENA_STATUS_SUCCESS);
    }
    return 0;
}

static int doctype_simple(const char* path)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    athena_package_t package = {0};
    athena_semantic_image_t image = {0};
    athena_package_section_t section;
    athena_text_view_t public_id, system_id;
    DOCTYPE_CHECK(doctype_load(path, &package, &image, bytes) == ATHENA_STATUS_SUCCESS);
    DOCTYPE_CHECK(athena_package_section_find(&package.header, package.payload,
        ATHENA_PACKAGE_SECTION_DOM_DOCTYPE, &section) == 0u);
    public_id.data = system_id.data = "unchanged";
    public_id.size = system_id.size = 9u;
    DOCTYPE_CHECK(athena_semantic_doctype(&image, 1u, &public_id, &system_id) ==
        ATHENA_STATUS_SUCCESS);
    DOCTYPE_CHECK(public_id.size == 0u && system_id.size == 0u);
    return 0;
}

int main(int argc, char** argv)
{
    if (argc != 5) return 1;
    DOCTYPE_CHECK(doctype_case(argv[1], "-//W3C//DTD HTML 4.01//EN", "", 0) == 0);
    DOCTYPE_CHECK(doctype_case(argv[2], "", "about:legacy-compat", 0) == 0);
    DOCTYPE_CHECK(doctype_case(argv[3], "-//W3C//DTD HTML 4.01//EN",
        "http://www.w3.org/TR/html4/strict.dtd", 1) == 0);
    DOCTYPE_CHECK(doctype_simple(argv[4]) == 0);
    printf("HTML5 DOCTYPE: public/system IDs, optional section 38, two reads and C99 lookup: success\n");
    return 0;
}
