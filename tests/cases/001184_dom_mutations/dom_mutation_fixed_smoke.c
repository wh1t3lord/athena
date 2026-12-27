#include "../../support/render_test.h"

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    ATHENA_ALIGNAS(64) uint8_t memory[32768];
    athena_test_render_io_t io;
    athena_package_t package = {0};
    athena_paint_frame_t frame;
    athena_semantic_image_t semantic = {0};
    athena_config_t config = athena_config_create();
    athena_dom_session_config_t session_config = athena_dom_session_config_create();
    athena_dom_session_t session = {0};
    athena_dom_handle_t element = {0};
    uint32_t memory_bytes = 0u;
    uint16_t alignment = 0u;
    const athena_feature_set_t features = athena_get_compiled_features();
    if (argc != 2) return 1;
    if (athena_feature_set_contains(&features, ATHENA_FEATURE_DOM_MUTATIONS) == 0u ||
        athena_feature_set_contains(&features, ATHENA_FEATURE_REALLOCATION) != 0u) return 1;
    if (athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) != ATHENA_STATUS_SUCCESS) return 1;
    if (athena_semantic_open(&package, &semantic) != ATHENA_STATUS_SUCCESS) return 1;
    if (athena_dom_session_layout(&semantic, &session_config,
        &memory_bytes, &alignment) != ATHENA_STATUS_SUCCESS || memory_bytes > sizeof(memory)) return 1;
    if (athena_dom_session_open(&semantic, &config, &session_config,
        memory, (uint32_t)sizeof(memory), &session) != ATHENA_STATUS_SUCCESS) return 1;
    if (athena_dom_session_reserve(&session, semantic.nodes.count + 1u,
        semantic.attributes.count, semantic.string_table.count,
        semantic.strings.size) != ATHENA_STATUS_NOT_COMPILED) return 1;
    if (athena_dom_create_element(&session, athena_text_view_from_z("tr"), &element) !=
        ATHENA_STATUS_NOT_COMPILED) return 1;
    athena_dom_session_release(&session);
    return 0;
}
