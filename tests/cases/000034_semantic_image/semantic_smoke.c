#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "athena.h"

#include <stdio.h>
#include <string.h>

#define ATHENA_TEST_CHECK(expression)                                \
    if (!(expression))                                               \
    {                                                                \
        printf("semantic C99 check failed at line %d\n", __LINE__); \
        return 1;                                                    \
    }                                                                \
    else                                                             \
        ((void)0)

typedef struct io_state_t
{
    const uint8_t* bytes;
    uint32_t size;
    uint32_t cursor;
    uint16_t read_calls;
} io_state_t;

static size_t read_callback(void* user_data, void* destination, uint32_t bytes)
{
    io_state_t* io = (io_state_t*)user_data;
    if (bytes > io->size - io->cursor)
    {
        bytes = io->size - io->cursor;
    }
    memcpy(destination, io->bytes + io->cursor, bytes);
    io->cursor += bytes;
    ++io->read_calls;
    return bytes;
}

static athena_status_t load_package(const uint8_t* bytes, uint32_t size,
    athena_package_t* package, io_state_t* io)
{
    athena_package_reader_t reader;
    memset(&reader, 0, sizeof(reader));
    memset(io, 0, sizeof(*io));
    io->bytes = bytes;
    io->size = size;
    reader.memory = (void*)(bytes + ATHENA_BINARY_HEADER_SIZE);
    reader.memory_size = size - ATHENA_BINARY_HEADER_SIZE;
    reader.read_callback = read_callback;
    reader.user_data = io;
    reader.runtime_flags = ATHENA_PACKAGE_RUNTIME_READ;
    return athena_package_load(&reader, package);
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[4096];
    size_t file_size;
    athena_package_t package;
    io_state_t io;
    athena_semantic_image_t image;
    if (argc != 2)
    {
        return 1;
    }
    {
        FILE* file = fopen(argv[1], "rb");
        ATHENA_TEST_CHECK(file != 0);
        file_size = fread(bytes, 1u, sizeof(bytes), file);
        fclose(file);
    }
    ATHENA_TEST_CHECK(file_size == 2624u);
    ATHENA_TEST_CHECK(load_package(bytes, (uint32_t)file_size, &package, &io) ==
        ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    ATHENA_TEST_CHECK(athena_semantic_open(&package, &image) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(image.struct_size == sizeof(athena_semantic_image_t));
    ATHENA_TEST_CHECK(image.struct_version == ATHENA_SEMANTIC_IMAGE_VERSION);

    {
        athena_package_section_t section;
        athena_dom_node_t node;
        ATHENA_TEST_CHECK(athena_package_section_find(&package.header,
            package.payload, ATHENA_PACKAGE_SECTION_DOM, &section));
        memcpy(&node, package.payload + section.offset + sizeof(node), sizeof(node));
        const uint16_t subtree_end = node.subtree_end;
        node.subtree_end = 0u;
        memcpy((void*)(package.payload + section.offset + sizeof(node)), &node,
            sizeof(node));
        ATHENA_TEST_CHECK(athena_semantic_open(&package, &image) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        ATHENA_TEST_CHECK(image.struct_size == 0u && image.package == 0);
        node.subtree_end = subtree_end;
        memcpy((void*)(package.payload + section.offset + sizeof(node)), &node,
            sizeof(node));
        ATHENA_TEST_CHECK(athena_semantic_open(&package, &image) ==
            ATHENA_STATUS_SUCCESS);

        ATHENA_TEST_CHECK(athena_package_section_find(&package.header,
            package.payload, ATHENA_PACKAGE_SECTION_STRING_TABLE, &section));
        {
            athena_interned_string_t string;
            memcpy(&string, package.payload + section.offset, sizeof(string));
            const uint32_t offset = string.offset;
            string.offset = 0xFFFFFFF0u;
            memcpy((void*)(package.payload + section.offset), &string, sizeof(string));
            ATHENA_TEST_CHECK(athena_semantic_open(&package, &image) ==
                ATHENA_STATUS_UNSUPPORTED_FORMAT);
            string.offset = offset;
            memcpy((void*)(package.payload + section.offset), &string, sizeof(string));
            ATHENA_TEST_CHECK(athena_semantic_open(&package, &image) ==
                ATHENA_STATUS_SUCCESS);
        }
    }

    package.header.required_features[
        ATHENA_FEATURE_SEMANTIC / ATHENA_FEATURE_BITS_PER_WORD] = 0u;
    ATHENA_TEST_CHECK(athena_semantic_open(&package, &image) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE);
    package.header.required_features[
        ATHENA_FEATURE_SEMANTIC / ATHENA_FEATURE_BITS_PER_WORD] =
        (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_SEMANTIC %
            ATHENA_FEATURE_BITS_PER_WORD));
    ATHENA_TEST_CHECK(athena_semantic_open(&package, &image) == ATHENA_STATUS_SUCCESS);

    printf("athena semantic C99 smoke: success\n");
    return 0;
}
