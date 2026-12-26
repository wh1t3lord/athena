#define ATHENA_FEATURES_DEFAULT 0
#include "athena.h"

#include <cstdio>

#define ATHENA_TEST_CHECK(expression)                                        \
    if (!(expression))                                                       \
    {                                                                        \
        std::printf("fixed memory check failed at line %d\n", __LINE__);   \
        return 1;                                                            \
    }                                                                        \
    else ((void)0)

namespace
{
    bool is_aligned(const void* pointer, uint16_t alignment)
    {
        return ((uintptr_t)pointer & (uintptr_t)(alignment - 1u)) == 0u;
    }

    struct callback_state
    {
        athena::memory_resource* resource;
        uint32_t allocations;
        uint32_t deallocations;
    };

    void* allocate_callback(void* user_data, uint32_t bytes, uint16_t alignment)
    {
        callback_state* state = (callback_state*)user_data;
        ++state->allocations;
        return state->resource->allocate(bytes, alignment);
    }

    void deallocate_callback(
        void* user_data, void* pointer, uint32_t bytes, uint16_t alignment)
    {
        callback_state* state = (callback_state*)user_data;
        ++state->deallocations;
        state->resource->deallocate(pointer, bytes, alignment);
    }
}

int main()
{
    ATHENA_STATIC_ASSERT(
        ATHENA_REALLOCATION_ENABLED == 0,
        "fixed memory test must use the non-reallocating implementation");

    ATHENA_ALIGNAS(64) uint8_t buffer[256];
    athena::fixed_buffer_resource fixed(buffer, sizeof(buffer));
    void* first = fixed.allocate(24u, 16u);
    ATHENA_TEST_CHECK(first != 0);
    ATHENA_TEST_CHECK(is_aligned(first, 16u));
    void* second = fixed.allocate(8u, 64u);
    ATHENA_TEST_CHECK(second != 0);
    ATHENA_TEST_CHECK(is_aligned(second, 64u));
    ATHENA_TEST_CHECK(fixed.stats().used_bytes >= 32u);
    ATHENA_TEST_CHECK(fixed.stats().peak_bytes == fixed.stats().used_bytes);
    ATHENA_TEST_CHECK(fixed.allocate(512u, 64u) == 0);
    const uint32_t peak = fixed.stats().peak_bytes;
    fixed.reset();
    ATHENA_TEST_CHECK(fixed.stats().used_bytes == 0u);
    ATHENA_TEST_CHECK(fixed.stats().peak_bytes == peak);

    athena::temporary_buffer_resource temporary(buffer, sizeof(buffer));
    ATHENA_TEST_CHECK(temporary.allocate(16u, 16u) != 0);

    athena::pool_resource pool(buffer, sizeof(buffer), 32u, 32u);
    void* blocks[8];
    ATHENA_TEST_CHECK(pool.block_count() == 8u);
    for (uint16_t index = 0u; index < 8u; ++index)
    {
        blocks[index] = pool.allocate(16u, 16u);
        ATHENA_TEST_CHECK(blocks[index] != 0);
        ATHENA_TEST_CHECK(is_aligned(blocks[index], 32u));
    }
    ATHENA_TEST_CHECK(pool.free_count() == 0u);
    ATHENA_TEST_CHECK(pool.allocate(16u, 16u) == 0);
    for (uint16_t index = 0u; index < 8u; ++index)
    {
        pool.deallocate(blocks[index], 16u, 16u);
    }
    ATHENA_TEST_CHECK(pool.free_count() == 8u);
    ATHENA_TEST_CHECK(pool.stats().used_bytes == 0u);
    ATHENA_TEST_CHECK(pool.allocate(16u, 16u) == blocks[7]);
    pool.reset();
    ATHENA_TEST_CHECK(pool.free_count() == 8u);
    ATHENA_TEST_CHECK(pool.stats().used_bytes == 0u);

    athena::fixed_buffer_resource upstream(buffer, sizeof(buffer));
    callback_state state = {&upstream, 0u, 0u};
    athena::callback_memory_resource callbacks(
        allocate_callback, deallocate_callback, &state);
    void* callback_pointer = callbacks.allocate(16u, 16u);
    ATHENA_TEST_CHECK(callback_pointer != 0);
    callbacks.deallocate(callback_pointer, 16u, 16u);
    ATHENA_TEST_CHECK(state.allocations == 1u);
    ATHENA_TEST_CHECK(state.deallocations == 1u);
    ATHENA_TEST_CHECK(callbacks.stats().used_bytes == 0u);

    athena::system_memory_resource system;
    void* system_pointer = system.allocate(32u, 32u);
    ATHENA_TEST_CHECK(system_pointer != 0);
    ATHENA_TEST_CHECK(is_aligned(system_pointer, 32u));
    system.deallocate(system_pointer, 32u, 32u);
    ATHENA_TEST_CHECK(system.stats().used_bytes == 0u);

    athena::monotonic_buffer_resource disabled(buffer, 64u, &upstream);
    ATHENA_TEST_CHECK(disabled.enable_growth(1u) ==
                      ATHENA_STATUS_NOT_COMPILED);
    ATHENA_TEST_CHECK(disabled.allocate(32u, 16u) != 0);
    ATHENA_TEST_CHECK(disabled.allocate(64u, 16u) == 0);
    ATHENA_TEST_CHECK(disabled.stats().failures != 0u);

    athena::offset_allocator disabled_offset;
    athena::offset_allocation offset_handle;
    ATHENA_TEST_CHECK(disabled_offset.init(64u, 2u) ==
                      ATHENA_STATUS_NOT_COMPILED);
    ATHENA_TEST_CHECK(disabled_offset.allocate(1u, offset_handle) ==
                      ATHENA_STATUS_NOT_COMPILED);
    ATHENA_TEST_CHECK(athena::offset_allocator::metadata_bytes(2u) == 0u);

    athena_config_t feature_config = athena_config_create();
    ATHENA_TEST_CHECK(athena_config_set_feature(
        &feature_config, ATHENA_FEATURE_CPU_STREAMING, 1u) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(athena_config_validate(&feature_config) ==
                      ATHENA_STATUS_NOT_COMPILED);
    athena_streaming_config_t streaming_config = athena_streaming_config_create();
    streaming_config.runtime_flags = ATHENA_STREAM_RUNTIME_CPU;
    athena_streaming_policy_t streaming_policy;
    ATHENA_TEST_CHECK(athena_streaming_policy_init(
        &streaming_policy, &streaming_config, ATHENA_STREAM_DOMAIN_CPU) ==
                      ATHENA_STATUS_NOT_COMPILED);

    athena_cpu_stream_config_t cpu_config;
    memset(&cpu_config, 0, sizeof(cpu_config));
    cpu_config.struct_size = (uint16_t)sizeof(cpu_config);
    cpu_config.struct_version = (uint16_t)ATHENA_CPU_STREAM_CONFIG_VERSION;
    cpu_config.slot_count = 1u;
    cpu_config.max_requests = 1u;
    cpu_config.slot_bytes = 16u;
    cpu_config.scratch_bytes = 16u;
    cpu_config.runtime_flags = ATHENA_STREAM_RUNTIME_CPU;
    uint32_t cpu_layout_bytes = 0u;
    uint16_t cpu_alignment = 0u;
    ATHENA_TEST_CHECK(athena_cpu_stream_layout(
        &cpu_config, &cpu_layout_bytes, &cpu_alignment) ==
                      ATHENA_STATUS_NOT_COMPILED);
    athena_cpu_stream_t cpu_stream;
    ATHENA_TEST_CHECK(athena_cpu_stream_init(
        &cpu_stream, buffer, sizeof(buffer), &cpu_config, 0, 0) ==
                      ATHENA_STATUS_NOT_COMPILED);
    athena_gpu_stream_config_t gpu_config;
    memset(&gpu_config, 0, sizeof(gpu_config));
    gpu_config.struct_size = (uint16_t)sizeof(gpu_config);
    gpu_config.struct_version = (uint16_t)ATHENA_GPU_STREAM_CONFIG_VERSION;
    gpu_config.resident_slots = 1u;
    gpu_config.max_requests = 1u;
    gpu_config.staging_slots = 1u;
    gpu_config.page_bytes = 16u;
    gpu_config.staging_bytes = 16u;
    gpu_config.runtime_flags = ATHENA_STREAM_RUNTIME_GPU;
    uint32_t gpu_layout_bytes = 0u;
    uint16_t gpu_alignment = 0u;
    ATHENA_TEST_CHECK(athena_gpu_stream_layout(
        &gpu_config, &gpu_layout_bytes, &gpu_alignment) ==
                      ATHENA_STATUS_NOT_COMPILED);
    athena_gpu_stream_t gpu_stream;
    ATHENA_TEST_CHECK(athena_gpu_stream_init(
        &gpu_stream, buffer, sizeof(buffer), &gpu_config) ==
                      ATHENA_STATUS_NOT_COMPILED);
    feature_config = athena_config_create();
    ATHENA_TEST_CHECK(athena_config_set_feature(
        &feature_config, ATHENA_FEATURE_PACKAGE_LOADER, 1u) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(athena_config_validate(&feature_config) ==
                      ATHENA_STATUS_NOT_COMPILED);
    athena_package_reader_t package_reader;
    memset(&package_reader, 0, sizeof(package_reader));
    package_reader.runtime_flags = ATHENA_PACKAGE_RUNTIME_READ;
    athena_package_t package;
    ATHENA_TEST_CHECK(athena_package_load(&package_reader, &package) ==
                      ATHENA_STATUS_NOT_COMPILED);
    feature_config = athena_config_create();
    ATHENA_TEST_CHECK(athena_config_set_feature(
        &feature_config, ATHENA_FEATURE_BAKER, 1u) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(athena_config_validate(&feature_config) ==
                      ATHENA_STATUS_NOT_COMPILED);
    athena_bake_config_t bake_config = athena_bake_config_create();
    bake_config.runtime_flags = ATHENA_BAKE_RUNTIME_WRITE;
    athena_bake_plan_t bake_plan;
    ATHENA_TEST_CHECK(athena_bake_measure(&bake_config, 0, 0u, &bake_plan) ==
                      ATHENA_STATUS_NOT_COMPILED);
    ATHENA_TEST_CHECK(athena_bake_write(&bake_plan, 0, buffer, sizeof(buffer)) ==
                      ATHENA_STATUS_NOT_COMPILED);
    ATHENA_TEST_CHECK(athena_bake_content_id("hello", 5u) == 0u);
    athena_document_record_t document;
    athena_document_reference_t reference;
    athena_package_section_view_t document_sources;
    ATHENA_TEST_CHECK(athena_package_document_find(&package, 0u, &document) == 0u);
    ATHENA_TEST_CHECK(athena_package_document_navigate(&package, 0u, 1u,
        &reference) == 0u);
    ATHENA_TEST_CHECK(athena_package_document_sources(&package, &document,
        &document_sources) == ATHENA_STATUS_NOT_COMPILED);
    athena_resource_record_t resource;
    athena_resource_data_view_t resource_data;
    athena_package_section_view_t resource_dependencies;
    ATHENA_TEST_CHECK(athena_resource_find(&package, 0u, &resource) == 0u);
    ATHENA_TEST_CHECK(athena_resource_find_content(&package, 1u, &resource) == 0u);
    ATHENA_TEST_CHECK(athena_resource_data(&package, &resource, &resource_data) ==
                      ATHENA_STATUS_NOT_COMPILED);
    ATHENA_TEST_CHECK(athena_resource_dependencies(&package, &resource,
        &resource_dependencies) == ATHENA_STATUS_NOT_COMPILED);
    ATHENA_TEST_CHECK(athena_resource_read(&package, &resource, 0u, 0, 0u, 0, 0) ==
                      ATHENA_STATUS_NOT_COMPILED);
    feature_config = athena_config_create();
    ATHENA_TEST_CHECK(athena_config_set_feature(
        &feature_config, ATHENA_FEATURE_SEMANTIC, 1u) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(athena_config_validate(&feature_config) ==
                      ATHENA_STATUS_NOT_COMPILED);
    athena_semantic_image_t semantic;
    ATHENA_TEST_CHECK(athena_semantic_open(0, &semantic) ==
                      ATHENA_STATUS_NOT_COMPILED);
    const athena_semantic_stream_config_t semantic_stream_config =
        athena_semantic_stream_config_create();
    uint32_t semantic_stream_bytes = 0u;
    uint16_t semantic_stream_alignment = 0u;
    ATHENA_TEST_CHECK(athena_semantic_stream_layout(&semantic_stream_config,
        &semantic_stream_bytes, &semantic_stream_alignment) ==
                      ATHENA_STATUS_NOT_COMPILED);
    ATHENA_TEST_CHECK(athena_semantic_stream_open(0, 0, 0u, buffer,
        sizeof(buffer), &semantic_stream_config, 0, 0, 0) ==
                      ATHENA_STATUS_NOT_COMPILED);
    athena_layout_image_t layout;
    athena_layout_box_t layout_box;
    athena_layout_text_t layout_text;
    ATHENA_TEST_CHECK(athena_layout_open(0, 0, &layout) ==
                      ATHENA_STATUS_NOT_COMPILED);
    ATHENA_TEST_CHECK(athena_layout_box(0, 0u, &layout_box) == 0u);
    ATHENA_TEST_CHECK(athena_layout_text(0, 0u, &layout_text) == 0u);
    ATHENA_TEST_CHECK(athena_layout_glyphs(0, 0u, 0) ==
                      ATHENA_STATUS_NOT_COMPILED);
    athena_paint_frame_t paint;
    athena_paint_command_t paint_command;
    athena_paint_batch_t paint_batch;
    athena_paint_clip_t paint_clip;
    ATHENA_TEST_CHECK(athena_paint_open(0, 0, &paint) ==
                      ATHENA_STATUS_NOT_COMPILED);
    ATHENA_TEST_CHECK(athena_paint_command(0, 0u, &paint_command) == 0u);
    ATHENA_TEST_CHECK(athena_paint_batch(0, 0u, &paint_batch) == 0u);
    ATHENA_TEST_CHECK(athena_paint_commands(0, 0u, 0) ==
                      ATHENA_STATUS_NOT_COMPILED);
    ATHENA_TEST_CHECK(athena_paint_glyphs(0, 0u, 0) ==
                      ATHENA_STATUS_NOT_COMPILED);
    ATHENA_TEST_CHECK(athena_paint_clip(0, 0u, &paint_clip) == 0u);
    athena_render_config_t render_config = athena_render_config_create();
    uint32_t render_context_bytes = 0u;
    uint16_t render_context_alignment = 0u;
    ATHENA_TEST_CHECK(athena_render_context_layout(&render_config,
        &render_context_bytes, &render_context_alignment) == ATHENA_STATUS_NOT_COMPILED);
    athena_render_context_t render_context;
    ATHENA_TEST_CHECK(athena_render_init(&render_context, buffer, sizeof(buffer),
        &render_config) == ATHENA_STATUS_NOT_COMPILED);
    athena_render_target_t render_target;
    ATHENA_TEST_CHECK(athena_render_target_init(&render_target, 4u, 4u, buffer,
        sizeof(buffer), 16u) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(athena_render_draw(&render_context, &paint, &render_target, 0) ==
        ATHENA_STATUS_NOT_COMPILED);
    ATHENA_TEST_CHECK(athena_render_readback(&render_context, &render_target) ==
        ATHENA_STATUS_NOT_COMPILED);
    ATHENA_TEST_CHECK(athena_render_target_release(&render_context, &render_target) ==
        ATHENA_STATUS_NOT_COMPILED);
    ATHENA_TEST_CHECK(athena_render_release(&render_context) == ATHENA_STATUS_NOT_COMPILED);

    std::printf("athena fixed memory smoke: success\n");
    return 0;
}
