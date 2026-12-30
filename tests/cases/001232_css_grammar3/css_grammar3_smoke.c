#include "../../support/render_test.h"

#define GRAMMAR_CHECK(expression) \
    if (!(expression)) { printf("CSS Grammar check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define GRAMMAR_HELPER_CHECK(expression) \
    if (!(expression)) { printf("CSS Grammar helper check failed at line %d\n", __LINE__); return 0; } \
    else ((void)0)

static int grammar_tree_valid(const athena_css_parse_node_t* nodes, uint16_t count)
{
    for (uint16_t index = 0u; index < count; ++index)
    {
        const athena_css_parse_node_t* node = nodes + index;
        GRAMMAR_HELPER_CHECK(node->subtree_end > index && node->subtree_end <= count);
        GRAMMAR_HELPER_CHECK(node->parent == ATHENA_INVALID_ID16 || node->parent < index);
        GRAMMAR_HELPER_CHECK(node->first_child == ATHENA_INVALID_ID16 ||
            (node->first_child > index && node->first_child < node->subtree_end));
        GRAMMAR_HELPER_CHECK(node->next_sibling == ATHENA_INVALID_ID16 || node->next_sibling > index);
        if (node->parent != ATHENA_INVALID_ID16)
        {
            const athena_css_parse_node_t* parent = nodes + node->parent;
            GRAMMAR_HELPER_CHECK(index < parent->subtree_end && node->subtree_end <= parent->subtree_end);
            if (parent->first_child != index)
            {
                uint16_t sibling = parent->first_child;
                while (sibling != ATHENA_INVALID_ID16 && sibling != index && sibling < count)
                    sibling = nodes[sibling].next_sibling;
                GRAMMAR_HELPER_CHECK(sibling == index);
            }
        }
    }
    return 1;
}

static int grammar_expect(athena_text_view_t input, uint8_t mode, uint16_t kind, uint16_t flags)
{
    athena_css_parse_node_t nodes[128];
    uint16_t count = 0u;
    const athena_status_t parse_status = athena_css_parse(input, mode, 0, nodes, 128u, &count);
    GRAMMAR_HELPER_CHECK(parse_status == ATHENA_STATUS_SUCCESS);
    GRAMMAR_HELPER_CHECK(count != 0u && grammar_tree_valid(nodes, count));
    for (uint16_t index = 0u; index < count; ++index)
        if (nodes[index].kind == kind && (nodes[index].flags & flags) == flags) return 1;
    return 0;
}

static int grammar_standalone(void)
{
    GRAMMAR_HELPER_CHECK(grammar_expect(athena_text_view_from_z("p { color:green; color }"),
        ATHENA_CSS_PARSE_MODE_STYLESHEET, ATHENA_CSS_PARSE_ERROR, ATHENA_CSS_PARSE_SUPPRESSED));
    GRAMMAR_HELPER_CHECK(grammar_expect(athena_text_view_from_z("div {}\ndiv { color: green; }"),
        ATHENA_CSS_PARSE_MODE_STYLESHEET, ATHENA_CSS_PARSE_RULE, ATHENA_CSS_PARSE_EMPTY));
    GRAMMAR_HELPER_CHECK(grammar_expect(athena_text_view_from_z("div { color: green"),
        ATHENA_CSS_PARSE_MODE_STYLESHEET, ATHENA_CSS_PARSE_RULE, ATHENA_CSS_PARSE_RECOVERY));
    GRAMMAR_HELPER_CHECK(grammar_expect(athena_text_view_from_z("@ import \"x\"; div { color:red; }"),
        ATHENA_CSS_PARSE_MODE_STYLESHEET, ATHENA_CSS_PARSE_ERROR, ATHENA_CSS_PARSE_SUPPRESSED));
    GRAMMAR_HELPER_CHECK(grammar_expect(athena_text_view_from_z("main { display:block; }"),
        ATHENA_CSS_PARSE_MODE_RULE, ATHENA_CSS_PARSE_DECLARATION, 0u));
    GRAMMAR_HELPER_CHECK(grammar_expect(athena_text_view_from_z("color"),
        ATHENA_CSS_PARSE_MODE_DECLARATION, ATHENA_CSS_PARSE_ERROR, ATHENA_CSS_PARSE_SUPPRESSED));
    GRAMMAR_HELPER_CHECK(grammar_expect(athena_text_view_from_z("calc((100px + 2em) * 2)"),
        ATHENA_CSS_PARSE_MODE_COMPONENT_VALUES, ATHENA_CSS_PARSE_FUNCTION, 0u));
    GRAMMAR_HELPER_CHECK(grammar_expect(athena_text_view_from_z("calc((100px + 2em) * 2)"),
        ATHENA_CSS_PARSE_MODE_COMPONENT_VALUES, ATHENA_CSS_PARSE_BLOCK, 0u));
    GRAMMAR_HELPER_CHECK(grammar_expect(athena_text_view_from_z("color:red !important;"),
        ATHENA_CSS_PARSE_MODE_DECLARATION, ATHENA_CSS_PARSE_DECLARATION, ATHENA_CSS_PARSE_IMPORTANT));
    GRAMMAR_HELPER_CHECK(grammar_expect(athena_text_view_from_z("/* empty */ \n"),
        ATHENA_CSS_PARSE_MODE_STYLESHEET, ATHENA_CSS_PARSE_STYLESHEET, ATHENA_CSS_PARSE_EMPTY));
    GRAMMAR_HELPER_CHECK(grammar_expect(athena_text_view_from_z("p{a:b}c{d:e}"),
        ATHENA_CSS_PARSE_MODE_STYLESHEET, ATHENA_CSS_PARSE_RULE, ATHENA_CSS_PARSE_QUALIFIED));
    {
        athena_css_parse_node_t nodes[8];
        uint16_t count = 0u;
        athena_feature_extension_t extension = athena_feature_extension_create();
        const athena_feature_set_t features = athena_get_compiled_feature_extensions();
        GRAMMAR_HELPER_CHECK(athena_feature_set_contains_extension(&features, ATHENA_FEATURE_CSS_GRAMMAR_3));
        GRAMMAR_HELPER_CHECK(athena_css_parse(athena_text_view_make(0, 0u),
            ATHENA_CSS_PARSE_MODE_STYLESHEET, 0, nodes, 8u, &count) == ATHENA_STATUS_SUCCESS);
        GRAMMAR_HELPER_CHECK(count == 1u && (nodes[0].flags & ATHENA_CSS_PARSE_EMPTY) != 0u);
        GRAMMAR_HELPER_CHECK(athena_css_parse(athena_text_view_make(0, 0u),
            ATHENA_CSS_PARSE_MODE_DECLARATION, 0, nodes, 8u, &count) == ATHENA_STATUS_INVALID_ARGUMENT);
        GRAMMAR_HELPER_CHECK(athena_css_parse(athena_text_view_from_z("main {}"),
            ATHENA_CSS_PARSE_MODE_STYLESHEET, 0, nodes, 1u, &count) == ATHENA_STATUS_OUT_OF_MEMORY);
        GRAMMAR_HELPER_CHECK(athena_css_parse(athena_text_view_from_z("main {}"), 0u, 0, nodes, 8u, &count) ==
            ATHENA_STATUS_INVALID_ARGUMENT);
        GRAMMAR_HELPER_CHECK(athena_css_parse(athena_text_view_from_z("main {}"),
            ATHENA_CSS_PARSE_MODE_STYLESHEET, 0, nodes, 8u, 0) == ATHENA_STATUS_INVALID_ARGUMENT);
        GRAMMAR_HELPER_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_GRAMMAR_3, 0u) ==
            ATHENA_STATUS_SUCCESS);
        GRAMMAR_HELPER_CHECK(athena_css_parse(athena_text_view_from_z("main {}"),
            ATHENA_CSS_PARSE_MODE_STYLESHEET, &extension, nodes, 8u, &count) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    return 1;
}

static int grammar_package(const char* path)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[65536];
    athena_package_t package;
    athena_semantic_image_t semantic = {0};
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    uint32_t sources = 0u;
    uint32_t nodes_total = 0u;
    GRAMMAR_HELPER_CHECK(athena_test_render_open(path, bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    GRAMMAR_HELPER_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    GRAMMAR_HELPER_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    for (uint16_t source = 0u; source < 16u; ++source)
    {
        athena_package_section_view_t nodes;
        GRAMMAR_HELPER_CHECK(athena_css_parse_nodes(&semantic, source, 0, &nodes) == ATHENA_STATUS_SUCCESS);
        if (nodes.count == 0u) continue;
        {
            const uint16_t first_index = (uint16_t)nodes_total;
            athena_css_parse_node_t root;
            ++sources;
            nodes_total += nodes.count;
            memcpy(&root, nodes.data, sizeof(root));
            GRAMMAR_HELPER_CHECK(root.kind == ATHENA_CSS_PARSE_STYLESHEET && root.parent == ATHENA_INVALID_ID16 &&
                root.first_child != ATHENA_INVALID_ID16 && root.subtree_end == first_index + nodes.count);
            for (uint16_t index = 0u; index < nodes.count; ++index)
            {
                athena_css_parse_node_t node;
                memcpy(&node, nodes.data + (size_t)index * sizeof(node), sizeof(node));
                GRAMMAR_HELPER_CHECK(node.subtree_end > first_index + index &&
                    node.subtree_end <= first_index + nodes.count);
                GRAMMAR_HELPER_CHECK(node.parent == ATHENA_INVALID_ID16 ||
                    (node.parent >= first_index && node.parent < first_index + index));
                GRAMMAR_HELPER_CHECK(node.first_child == ATHENA_INVALID_ID16 ||
                    (node.first_child > first_index + index && node.first_child < node.subtree_end));
                GRAMMAR_HELPER_CHECK(node.next_sibling == ATHENA_INVALID_ID16 ||
                    (node.next_sibling > first_index + index && node.next_sibling < first_index + nodes.count));
            }
        }
    }
    GRAMMAR_HELPER_CHECK(sources == 4u && nodes_total >= 20u);
    {
        athena_feature_extension_t extension = athena_feature_extension_create();
        athena_package_section_view_t nodes;
        athena_css_parse_node_t node;
        GRAMMAR_HELPER_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_GRAMMAR_3, 0u) ==
            ATHENA_STATUS_SUCCESS);
        GRAMMAR_HELPER_CHECK(athena_css_parse_nodes(&semantic, 0u, &extension, &nodes) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        GRAMMAR_HELPER_CHECK(athena_css_parse_node_at(&semantic, 0u, &extension, &node) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
    }
    return 1;
}

int main(int argc, char** argv)
{
    if (argc != 2) return 1;
    GRAMMAR_CHECK(grammar_standalone());
    GRAMMAR_CHECK(grammar_package(argv[1]));
    printf("CSS Grammar 3: four parse modes, recovery and section 83: success\n");
    return 0;
}
