#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "athena.h"

#include <cstdio>
#include <cstring>

#define ATHENA_TEST_CHECK(expression)                                \
    if (!(expression))                                               \
    {                                                                \
        std::printf("semantic check failed at line %d\n", __LINE__); \
        return 1;                                                    \
    }                                                                \
    else                                                             \
        ((void)0)

namespace
{
    struct io_state
    {
        const uint8_t* bytes;
        uint32_t size;
        uint32_t cursor;
        uint16_t read_calls;
    };

    size_t read_callback(void* user_data, void* destination, uint32_t bytes)
    {
        io_state& io = *static_cast<io_state*>(user_data);
        if (bytes > io.size - io.cursor)
        {
            bytes = io.size - io.cursor;
        }
        std::memcpy(destination, io.bytes + io.cursor, bytes);
        io.cursor += bytes;
        ++io.read_calls;
        return bytes;
    }

    athena_status_t load_package(const uint8_t* bytes, uint32_t size,
        athena_package_t& package, io_state& io)
    {
        athena_package_reader_t reader;
        std::memset(&reader, 0, sizeof(reader));
        std::memset(&io, 0, sizeof(io));
        io.bytes = bytes;
        io.size = size;
        reader.memory = const_cast<uint8_t*>(bytes) + ATHENA_BINARY_HEADER_SIZE;
        reader.memory_size = size - ATHENA_BINARY_HEADER_SIZE;
        reader.read_callback = read_callback;
        reader.user_data = &io;
        reader.runtime_flags = ATHENA_PACKAGE_RUNTIME_READ;
        return athena_package_load(&reader, &package);
    }

    bool text_is(athena_text_view_t actual, const char* expected)
    {
        return athena_text_view_equal(actual,
            athena_text_view_from_z(expected)) != 0u;
    }

    bool string_is(const athena_semantic_image_t& image, uint16_t id,
        const char* expected)
    {
        athena_text_view_t text;
        return athena_semantic_string(&image, id, &text) && text_is(text, expected);
    }
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[4096];
    if (argc != 2)
    {
        return 1;
    }
    FILE* file = std::fopen(argv[1], "rb");
    ATHENA_TEST_CHECK(file != 0);
    const size_t file_size = std::fread(bytes, 1u, sizeof(bytes), file);
    std::fclose(file);
    ATHENA_TEST_CHECK(file_size == 2624u);
    ATHENA_TEST_CHECK(athena_bake_content_id(bytes, (uint32_t)file_size) ==
        0x9AD323B7u);

    athena_package_t package;
    io_state io;
    ATHENA_TEST_CHECK(load_package(bytes, (uint32_t)file_size, package, io) ==
        ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    athena_semantic_image_t image;
    ATHENA_TEST_CHECK(athena_semantic_open(&package, &image) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(image.nodes.count == 34u && image.attributes.count == 12u);
    ATHENA_TEST_CHECK(image.string_table.count == 45u && image.rules.count == 4u);
    ATHENA_TEST_CHECK(image.parts.count == 7u && image.declarations.count == 5u);
    ATHENA_TEST_CHECK(image.lookup.count == 7u && image.id_lookup.count == 3u);
    ATHENA_TEST_CHECK(image.classes.count == 3u);

    uint16_t first_root = ATHENA_INVALID_ID16;
    uint16_t second_root = ATHENA_INVALID_ID16;
    ATHENA_TEST_CHECK(athena_dom_document_root(&image, 0u, &first_root) &&
        first_root == 0u);
    ATHENA_TEST_CHECK(athena_dom_document_root(&image, 1u, &second_root) &&
        second_root == 24u);
    athena_package_section_view_t subtree;
    ATHENA_TEST_CHECK(athena_dom_subtree(&image, first_root, &subtree) ==
        ATHENA_STATUS_SUCCESS && subtree.count == 24u);
    ATHENA_TEST_CHECK(athena_dom_subtree(&image, second_root, &subtree) ==
        ATHENA_STATUS_SUCCESS && subtree.count == 10u);

    athena_dom_node_t card;
    ATHENA_TEST_CHECK(athena_dom_find_id(&image,
        athena_text_view_from_z("card"), &card));
    ATHENA_TEST_CHECK((card.flags & ATHENA_DOM_NODE_KIND_MASK) ==
        ATHENA_DOM_NODE_ELEMENT);
    ATHENA_TEST_CHECK(string_is(image, card.name_id, "div"));
    athena_dom_attribute_t attribute;
    ATHENA_TEST_CHECK(athena_dom_attribute_find(&image, 16u,
        athena_text_view_from_z("DATA-ROLE"), &attribute));
    ATHENA_TEST_CHECK(attribute.node_index == 16u);
    ATHENA_TEST_CHECK(string_is(image, attribute.value_id, "preview"));
    ATHENA_TEST_CHECK(athena_dom_attribute_find(&image, 16u,
        athena_text_view_from_z("class"), &attribute));
    ATHENA_TEST_CHECK(string_is(image, attribute.value_id, "card featured"));

    athena_dom_node_t body;
    ATHENA_TEST_CHECK(athena_dom_find_id(&image,
        athena_text_view_from_z("main"), &body));
    ATHENA_TEST_CHECK(body.document_id == 0u && string_is(image, body.name_id, "body"));
    ATHENA_TEST_CHECK(athena_dom_find_id(&image,
        athena_text_view_from_z("secondary"), &body));
    ATHENA_TEST_CHECK(body.document_id == 1u && string_is(image, body.name_id, "body"));

    bool found_alpha = false;
    bool found_title = false;
    ATHENA_TEST_CHECK(athena_dom_subtree(&image, first_root, &subtree) ==
        ATHENA_STATUS_SUCCESS);
    const char alpha[] = "Alpha & \xCE\xB2";
    for (uint16_t index = 0u; index < subtree.count; ++index)
    {
        athena_dom_node_t node;
        std::memcpy(&node, subtree.data + (size_t)index * sizeof(node), sizeof(node));
        if ((node.flags & ATHENA_DOM_NODE_KIND_MASK) != ATHENA_DOM_NODE_TEXT)
        {
            continue;
        }
        athena_text_view_t text;
        ATHENA_TEST_CHECK(athena_semantic_string(&image, node.text_id, &text));
        if (athena_text_view_equal(text, athena_text_view_make(alpha,
                (uint32_t)(sizeof(alpha) - 1u))))
        {
            found_alpha = true;
        }
        if (text_is(text, "Semantic & lookup"))
        {
            found_title = true;
        }
    }
    ATHENA_TEST_CHECK(found_alpha && found_title);

    athena_css_rule_t rule;
    ATHENA_TEST_CHECK(athena_css_rule(&image, 1u, &rule));
    ATHENA_TEST_CHECK(rule.part_count == 2u && rule.declaration_count == 2u);
    ATHENA_TEST_CHECK(string_is(image, rule.selector_text_id, ".layout .card"));
    athena_package_section_view_t parts;
    ATHENA_TEST_CHECK(athena_css_selector_parts(&image, 1u, &parts) ==
        ATHENA_STATUS_SUCCESS && parts.count == 2u);
    athena_css_selector_part_t part;
    std::memcpy(&part, parts.data, sizeof(part));
    ATHENA_TEST_CHECK(part.tag_name_id == ATHENA_INVALID_ID16 &&
        part.class_count == 1u && part.flags == 0u);
    uint16_t class_id = ATHENA_INVALID_ID16;
    std::memcpy(&class_id, image.classes.data + part.first_class * sizeof(class_id),
        sizeof(class_id));
    ATHENA_TEST_CHECK(string_is(image, class_id, "layout"));
    std::memcpy(&part, parts.data + sizeof(part), sizeof(part));
    ATHENA_TEST_CHECK(part.flags == (ATHENA_CSS_SELECTOR_PART_LAST |
        ATHENA_CSS_SELECTOR_DESCENDANT_BEFORE));
    std::memcpy(&class_id, image.classes.data + part.first_class * sizeof(class_id),
        sizeof(class_id));
    ATHENA_TEST_CHECK(string_is(image, class_id, "card"));

    athena_package_section_view_t declarations;
    ATHENA_TEST_CHECK(athena_css_declarations(&image, 1u, &declarations) ==
        ATHENA_STATUS_SUCCESS && declarations.count == 2u);
    athena_css_declaration_t declaration;
    std::memcpy(&declaration, declarations.data, sizeof(declaration));
    ATHENA_TEST_CHECK(declaration.flags == ATHENA_CSS_DECLARATION_IMPORTANT);
    ATHENA_TEST_CHECK(string_is(image, declaration.property_name_id, "color") &&
        string_is(image, declaration.value_id, "red"));
    std::memcpy(&declaration, declarations.data + sizeof(declaration),
        sizeof(declaration));
    ATHENA_TEST_CHECK(declaration.flags == 0u);
    ATHENA_TEST_CHECK(string_is(image, declaration.property_name_id, "padding") &&
        string_is(image, declaration.value_id, "calc(4px + 2px)"));
    ATHENA_TEST_CHECK(athena_css_declarations(&image, 3u, &declarations) ==
        ATHENA_STATUS_SUCCESS && declarations.count == 1u);
    std::memcpy(&declaration, declarations.data, sizeof(declaration));
    ATHENA_TEST_CHECK(declaration.flags == ATHENA_CSS_DECLARATION_CUSTOM_PROPERTY);
    ATHENA_TEST_CHECK(string_is(image, declaration.property_name_id, "--Accent") &&
        string_is(image, declaration.value_id, "#4060c0"));

    athena_package_section_view_t matches;
    ATHENA_TEST_CHECK(athena_css_lookup(&image, athena_text_view_from_z("BoDy"),
        ATHENA_CSS_LOOKUP_TAG, &matches) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(matches.count == 2u && matches.size == 16u);
    athena_css_lookup_t match;
    std::memcpy(&match, matches.data, sizeof(match));
    ATHENA_TEST_CHECK(match.rule_index == 0u && match.part_index == 0u);
    std::memcpy(&match, matches.data + sizeof(match), sizeof(match));
    ATHENA_TEST_CHECK(match.rule_index == 3u && match.part_index == 1u);
    ATHENA_TEST_CHECK(athena_css_lookup(&image, athena_text_view_from_z("card"),
        ATHENA_CSS_LOOKUP_CLASS, &matches) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(matches.count == 1u);
    std::memcpy(&match, matches.data, sizeof(match));
    ATHENA_TEST_CHECK(match.rule_index == 1u && match.part_index == 1u);
    uint16_t shared_class_id = ATHENA_INVALID_ID16;
    ATHENA_TEST_CHECK(athena_semantic_string_find(&image,
        athena_text_view_from_z("card"), &shared_class_id));
    ATHENA_TEST_CHECK(match.string_id == shared_class_id);
    athena_dom_node_t paragraph;
    ATHENA_TEST_CHECK(athena_dom_node(&image, 18u, &paragraph));
    ATHENA_TEST_CHECK(string_is(image, paragraph.name_id, "p"));
    ATHENA_TEST_CHECK(athena_dom_attribute_find(&image, 18u,
        athena_text_view_from_z("class"), &attribute));
    ATHENA_TEST_CHECK(attribute.value_id == shared_class_id);
    ATHENA_TEST_CHECK(athena_css_lookup(&image, athena_text_view_from_z("main"),
        ATHENA_CSS_LOOKUP_ID, &matches) == ATHENA_STATUS_SUCCESS &&
        matches.count == 1u);
    ATHENA_TEST_CHECK(athena_css_lookup(&image, athena_text_view_from_z("CARD"),
        ATHENA_CSS_LOOKUP_CLASS, &matches) == ATHENA_STATUS_SUCCESS &&
        matches.count == 0u && matches.data == 0);
    ATHENA_TEST_CHECK(athena_css_lookup(&image, athena_text_view_from_z("body"),
        0u, &matches) == ATHENA_STATUS_INVALID_ARGUMENT);
    ATHENA_TEST_CHECK(athena_css_declarations(&image, 99u, &declarations) ==
        ATHENA_STATUS_INVALID_ARGUMENT);
    ATHENA_TEST_CHECK(athena_dom_subtree(&image, 99u, &subtree) ==
        ATHENA_STATUS_INVALID_ARGUMENT);

#if __cplusplus >= 202002L
    std::printf("athena semantic smoke: success (C++20)\n");
#else
    std::printf("athena semantic smoke: success (C++11)\n");
#endif
    return 0;
}
