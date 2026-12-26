#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "../../support/render_test.h"

#define FROM_MEMORY_CHECK(expression) \
    if (!(expression)) { \
        printf("from-memory check failed at line %d\n", __LINE__); \
        return 1; \
    } \
    else ((void)0)

static uint32_t from_memory_read(const char* path, char* output, uint32_t capacity)
{
    FILE* file = fopen(path, "rb");
    size_t size;
    if (file == 0) return 0u;
    size = fread(output, 1u, capacity, file);
    fclose(file);
    return (uint32_t)size;
}

static athena_status_t from_memory_compile(athena_source_session_t* session,
    athena_source_compile_config_t* config, const char* html, uint32_t html_size,
    const char* css, uint32_t css_size, athena_source_output_t* output)
{
    athena_status_t status;
    athena_source_input_t input;
    uint16_t source_index = ATHENA_INVALID_ID16;
    status = athena_source_compile_init(session, config);
    if (status != ATHENA_STATUS_SUCCESS) return status;
    memset(&input, 0, sizeof(input));
    input.logical_path = athena_text_view_from_z("index.html");
    input.bytes = athena_text_view_make(html, html_size);
    input.kind = ATHENA_SOURCE_KIND_HTML;
    input.resource_mode = ATHENA_RESOURCE_MODE_METADATA;
    status = athena_source_compile_add_source(session, &input, &source_index);
    if (status != ATHENA_STATUS_SUCCESS) return status;
    input.logical_path = athena_text_view_from_z("site.css");
    input.bytes = athena_text_view_make(css, css_size);
    input.kind = ATHENA_SOURCE_KIND_CSS;
    status = athena_source_compile_add_source(session, &input, &source_index);
    if (status != ATHENA_STATUS_SUCCESS) return status;
    return athena_source_compile_finish(session, output);
}

int main(int argc, char** argv)
{
    char html[2048];
    char css[2048];
    char golden[4096];
    ATHENA_ALIGNAS(64) uint8_t package[16384];
    ATHENA_ALIGNAS(64) uint8_t render_storage[64];
    athena_test_render_buffer_t memory = {0, 0};
    athena_test_render_buffer_t pixels = {0, 0};
    athena_source_session_t session;
    athena_source_compile_config_t config;
    athena_source_output_t output;
    athena_package_t package_handle;
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_render_context_t context;
    athena_render_target_t target;
    athena_render_stats_t stats;
    uint32_t html_size;
    uint32_t css_size;
    uint32_t golden_size;
    if (argc != 4) return 1;
    html_size = from_memory_read(argv[1], html, sizeof(html));
    css_size = from_memory_read(argv[2], css, sizeof(css));
    golden_size = from_memory_read(argv[3], golden, sizeof(golden));
    FROM_MEMORY_CHECK(html_size == 273u && css_size == 388u && golden_size == 3008u);
    FROM_MEMORY_CHECK(athena_test_render_allocate(&memory, 8u * 1024u * 1024u, 64u));
    {
        const athena_feature_set_t features = athena_get_compiled_features();
        FROM_MEMORY_CHECK(athena_feature_set_contains(&features,
            ATHENA_FEATURE_SOURCE_COMPILER) != 0u);
    }
    config = athena_source_compile_config_create();
    config.memory = memory.data;
    config.memory_size = 8u * 1024u * 1024u;
    memset(&output, 0, sizeof(output));
    output.package = package;
    output.package_capacity = sizeof(package);
    FROM_MEMORY_CHECK(from_memory_compile(&session, &config, html, html_size,
        css, css_size, &output) == ATHENA_STATUS_SUCCESS);
    if (output.package_size != golden_size)
        printf("package size mismatch: %u != %u\n", (unsigned int)output.package_size,
            (unsigned int)golden_size);
    if (output.package_size != golden_size || memcmp(output.package, golden, golden_size) != 0)
    {
        uint32_t offset;
        for (offset = 0u; offset < golden_size && offset < output.package_size; ++offset)
            if (package[offset] != (uint8_t)golden[offset])
            {
                printf("package mismatch at %u: %u != %u\n", (unsigned int)offset,
                    (unsigned int)package[offset], (unsigned int)(uint8_t)golden[offset]);
                break;
            }
    }
    FROM_MEMORY_CHECK(output.package_size == golden_size &&
        memcmp(output.package, golden, golden_size) == 0);
    FROM_MEMORY_CHECK(session.stats.source_count == 2u && session.stats.document_count == 1u &&
        session.stats.section_count == 23u && session.stats.memory_high_water != 0u);
    athena_source_compile_release(&session);
    memset(html, 0xCD, html_size);
    memset(css, 0xCD, css_size);
    FROM_MEMORY_CHECK(athena_source_compile_init(&session, &config) == ATHENA_STATUS_SUCCESS);
    FROM_MEMORY_CHECK(athena_source_compile_cancel(&session) == ATHENA_STATUS_SUCCESS);
    FROM_MEMORY_CHECK(athena_source_compile_finish(&session, &output) == ATHENA_STATUS_CANCELLED);
    athena_source_compile_release(&session);
    config.memory_size = 1024u;
    FROM_MEMORY_CHECK(athena_source_compile_init(&session, &config) != ATHENA_STATUS_SUCCESS);
    athena_source_compile_release(&session);
    {
        const unsigned char invalid[] = {0xC0u, 0xAFu};
        athena_source_input_t input;
        uint16_t index = 0u;
        config = athena_source_compile_config_create();
        config.memory = memory.data;
        config.memory_size = 8u * 1024u * 1024u;
        memset(&input, 0, sizeof(input));
        input.logical_path = athena_text_view_from_z("index.html");
        input.bytes = athena_text_view_make((const char*)invalid, (uint32_t)sizeof(invalid));
        input.kind = ATHENA_SOURCE_KIND_HTML;
        input.resource_mode = ATHENA_RESOURCE_MODE_METADATA;
        FROM_MEMORY_CHECK(athena_source_compile_init(&session, &config) == ATHENA_STATUS_SUCCESS);
        FROM_MEMORY_CHECK(athena_source_compile_add_source(&session, &input, &index) ==
            ATHENA_STATUS_UNSUPPORTED_FEATURE);
        athena_source_compile_release(&session);
    }
    memcpy(golden, package, golden_size);
    FROM_MEMORY_CHECK(athena_test_render_open(argv[3], package,
        (uint32_t)sizeof(package), &package_handle, &frame, &io) == ATHENA_STATUS_SUCCESS);
    FROM_MEMORY_CHECK(package_handle.read_calls == 2u && io.read_calls == 2u);
    {
        athena_render_config_t render_config = athena_render_config_create();
        render_config.clear_color = 0xFFFFFFFFu;
        FROM_MEMORY_CHECK(athena_render_init(&context, render_storage,
            (uint32_t)sizeof(render_storage), &render_config) == ATHENA_STATUS_SUCCESS);
    }
    FROM_MEMORY_CHECK(athena_test_render_allocate(&pixels,
        ATHENA_TEST_RENDER_PIXEL_BYTES, 64u));
    FROM_MEMORY_CHECK(athena_render_target_init(&target, 640u, 480u,
        pixels.data, ATHENA_TEST_RENDER_PIXEL_BYTES, 0u) == ATHENA_STATUS_SUCCESS);
    FROM_MEMORY_CHECK(athena_render_draw(&context, &frame, &target, &stats) ==
        ATHENA_STATUS_SUCCESS);
    FROM_MEMORY_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    FROM_MEMORY_CHECK(stats.draw_call_count == 1u &&
        athena_test_render_hash(&target) == 0x1840DDC5u);
    FROM_MEMORY_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    FROM_MEMORY_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    athena_test_render_free(&memory);
    printf("from-memory: identical binary, independent/cancel/OOM paths, two reads, RGBA parity: success\n");
    return 0;
}
