#include "../../support/render_test.h"

#define POSITION_CHECK(expression) \
    if (!(expression)) { printf("CSS2 position check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define POSITION_PACKAGE_CAPACITY 16384u
#define POSITION_PIXEL_BYTES (ATHENA_TEST_RENDER_STRIDE * 480u)
#define POSITION_TARGET_COUNT 20u
#define POSITION_STACK_COUNT 12u
#define POSITION_CLIP_COUNT 6u

ATHENA_STATIC_ASSERT(ATHENA_FEATURE_WORD_COUNT == 4u, "legacy feature ABI changed");
ATHENA_STATIC_ASSERT(ATHENA_FEATURE_EXTENSION_WORD_COUNT == 4u, "extended feature ABI changed");
ATHENA_STATIC_ASSERT(sizeof(athena_css2_position_t) == 28u, "CSS2 position stride changed");
ATHENA_STATIC_ASSERT(sizeof(athena_css2_stacking_t) == 8u, "CSS2 stacking stride changed");

static const char* const target_ids[POSITION_TARGET_COUNT] = {
    "cb", "abs-left", "abs-right", "flow-after", "relative", "fixed", "z-negative", "z-high",
    "z-auto", "z-low", "clip", "overflow-hidden", "overflow-scroll", "overflow-auto", "hidden",
    "visible", "hidden-default", "collapse", "inherit-parent", "inherit-child"
};
static const char* const stack_ids[POSITION_STACK_COUNT] = {
    "z-negative", "cb", "abs-left", "abs-right", "relative", "fixed", "z-auto", "clip",
    "z-low", "z-high", "inherit-parent", "inherit-child"
};
static const char* const clip_ids[POSITION_CLIP_COUNT] = {
    "clip", "overflow-hidden", "overflow-scroll", "overflow-auto", "inherit-parent", "inherit-child"
};
static const float expected_clips[POSITION_CLIP_COUNT][4] = {
    {30.0f, 205.0f, 70.0f, 20.0f}, {0.0f, 80.0f, 100.0f, 40.0f},
    {0.0f, 120.0f, 100.0f, 40.0f}, {0.0f, 160.0f, 100.0f, 40.0f},
    {7.0f, 284.0f, 100.0f, 20.0f}, {14.0f, 308.0f, 50.0f, 0.0f}
};

static uint16_t position_node(const athena_semantic_image_t* image, const char* id)
{
    const size_t size = strlen(id);
    uint16_t index;
    for (index = 0u; index < image->nodes.count; ++index)
    {
        athena_dom_attribute_t attribute;
        athena_text_view_t text;
        if (!athena_dom_attribute_find(image, index, athena_text_view_make("id", 2u), &attribute))
            continue;
        if (athena_semantic_string(image, attribute.value_id, &text) && text.size == size &&
            memcmp(text.data, id, size) == 0) return index;
    }
    return ATHENA_INVALID_ID16;
}

static uint16_t position_box(const athena_paint_frame_t* frame,
    const athena_semantic_image_t* image, uint16_t node)
{
    uint16_t index;
    for (index = 0u; index < frame->layout.boxes.count; ++index)
    {
        athena_layout_box_t box;
        if (athena_layout_box(&frame->layout, index, &box) && box.node_index == node) return index;
    }
    (void)image;
    return ATHENA_INVALID_ID16;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[POSITION_PACKAGE_CAPACITY];
    ATHENA_ALIGNAS(64) uint8_t storage[64];
    athena_package_t package;
    athena_semantic_image_t semantic = {0};
    athena_paint_frame_t frame;
    athena_test_render_io_t io;
    athena_render_config_t config;
    athena_render_context_t context;
    athena_render_target_t target;
    athena_render_stats_t stats;
    athena_test_render_buffer_t pixels = {0, 0};
    athena_config_t session;
    athena_feature_extension_t extension;
    const athena_feature_set_t extensions = athena_get_compiled_feature_extensions();
    uint16_t index;
    if (argc < 2 || argc > 3) return 1;
    POSITION_CHECK(athena_feature_set_contains_extension(&extensions, ATHENA_FEATURE_CSS_2_POSITION) != 0u);
    {
        const athena_status_t open_status = athena_test_render_open(argv[1], bytes,
            (uint32_t)sizeof(bytes), &package, &frame, &io);
        if (open_status != ATHENA_STATUS_SUCCESS) printf("CSS2 position open status: %d\n", (int)open_status);
        POSITION_CHECK(open_status == ATHENA_STATUS_SUCCESS);
    }
    POSITION_CHECK(package.read_calls == 2u);
    POSITION_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    POSITION_CHECK(semantic.nodes.count == 59u && semantic.rules.count == 22u &&
        frame.layout.boxes.count == 23u && frame.layout.texts.count == 19u &&
        frame.layout.glyphs.count == 19u && frame.commands.count == 28u &&
        frame.batches.count == 26u && frame.clips.count == POSITION_CLIP_COUNT);
    {
        athena_package_feature_extensions_t requirements;
        POSITION_CHECK(athena_package_feature_extensions(&package, &requirements) == ATHENA_STATUS_SUCCESS);
        for (index = 0u; index < ATHENA_FEATURE_EXTENSION_WORD_COUNT; ++index)
        {
            POSITION_CHECK(requirements.required_features[index] == 0u);
            POSITION_CHECK(requirements.optional_features[index] == (index == 0u ? 4096u : 0u));
        }
    }
    {
        athena_package_section_t position_section;
        athena_package_section_t stacking_section;
        POSITION_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_2_POSITION, &position_section) != 0u);
        POSITION_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_2_STACKING, &stacking_section) != 0u);
        POSITION_CHECK(position_section.count == 24u && position_section.stride == 28u &&
            position_section.version == 1u && stacking_section.count == POSITION_STACK_COUNT &&
            stacking_section.stride == 8u && stacking_section.version == 1u);
    }
    for (index = 0u; index < POSITION_TARGET_COUNT; ++index)
    {
        const uint16_t node = position_node(&semantic, target_ids[index]);
        athena_css2_position_t position;
        athena_layout_box_t box;
        POSITION_CHECK(node != ATHENA_INVALID_ID16);
        POSITION_CHECK(athena_css2_position(&semantic, node, &position) == ATHENA_STATUS_SUCCESS);
        POSITION_CHECK(position.node_index == node && position.reserved == 0u && position.reserved_tail == 0u);
        POSITION_CHECK(athena_layout_box(&frame.layout, position_box(&frame, &semantic, node), &box) != 0u);
        if (index == 0u)
        {
            POSITION_CHECK(position.modes == 1u && box.x == 0.0f && box.y == 0.0f &&
                box.width == 400.0f && box.height == 60.0f);
        }
        else if (index == 1u)
        {
            POSITION_CHECK(position.modes == 2u && position.containing_node == position_node(&semantic, "cb") &&
                position.offsets_q4[0] == 160 && position.offsets_q4[3] == 80 &&
                (position.flags & (ATHENA_CSS2_OFFSET_TOP | ATHENA_CSS2_OFFSET_LEFT |
                    ATHENA_CSS2_OFFSET_PERCENT_LEFT)) ==
                    (ATHENA_CSS2_OFFSET_TOP | ATHENA_CSS2_OFFSET_LEFT | ATHENA_CSS2_OFFSET_PERCENT_LEFT) &&
                box.x == 20.0f && box.y == 10.0f && box.width == 50.0f && box.height == 20.0f);
        }
        else if (index == 2u)
        {
            POSITION_CHECK(position.offsets_q4[1] == 160 && position.offsets_q4[2] == 80 &&
                box.x == 350.0f && box.y == 35.0f && box.width == 40.0f && box.height == 20.0f);
        }
        else if (index == 3u)
        {
            POSITION_CHECK(position.modes == 0u && box.x == 0.0f && box.y == 0.0f);
        }
        else if (index == 4u)
        {
            POSITION_CHECK(position.modes == 1u && position.offsets_q4[0] == 80 &&
                position.offsets_q4[3] == 240 && box.x == 15.0f && box.y == 65.0f);
        }
        else if (index == 5u)
        {
            POSITION_CHECK(position.modes == 3u && position.containing_node == ATHENA_INVALID_ID16 &&
                position.offsets_q4[0] == 4800 && position.offsets_q4[3] == 8000 &&
                box.x == 500.0f && box.y == 300.0f);
        }
        else if (index >= 6u && index <= 9u)
        {
            const int16_t expected_z[4] = {-1, 2, 0, 1};
            POSITION_CHECK(position.z_index == expected_z[index - 6u]);
            if (index == 8u) { POSITION_CHECK((position.flags & ATHENA_CSS2_Z_INDEX_AUTO) != 0u); }
            else POSITION_CHECK((position.flags & ATHENA_CSS2_Z_INDEX_AUTO) == 0u);
        }
        else if (index == 10u)
        {
            POSITION_CHECK(position.modes == 6u && position.clip_q4[0] == 80 &&
                position.clip_q4[1] == 320 && position.clip_q4[2] == 240 && position.clip_q4[3] == 160 &&
                (position.flags & ATHENA_CSS2_CLIP_ENABLED) != 0u);
        }
        else if (index >= 11u && index <= 13u)
        {
            const uint8_t expected_mode[3] = {4u, 8u, 12u};
            POSITION_CHECK(position.modes == expected_mode[index - 11u]);
        }
        else if (index == 14u)
        {
            POSITION_CHECK((position.modes & ATHENA_CSS2_VISIBILITY_MASK) ==
                (ATHENA_CSS2_VISIBILITY_HIDDEN << 4u));
        }
        else if (index == 15u || index == 16u)
        {
            POSITION_CHECK((position.modes & ATHENA_CSS2_VISIBILITY_MASK) == ATHENA_CSS2_VISIBILITY_VISIBLE);
            POSITION_CHECK(box.y == (index == 15u ? 216.0f : 236.0f));
        }
        else if (index == 17u)
        {
            POSITION_CHECK((position.modes & ATHENA_CSS2_VISIBILITY_MASK) ==
                (ATHENA_CSS2_VISIBILITY_COLLAPSE << 4u));
        }
        else
        {
            POSITION_CHECK(position.modes == 21u && position.z_index == 4 &&
                position.offsets_q4[0] == 128 && position.offsets_q4[3] == 112);
            if (index == 18u)
            {
                POSITION_CHECK(position.containing_node == position_node(&semantic, "root") &&
                    box.x == 7.0f && box.y == 284.0f);
            }
            else
            {
                POSITION_CHECK(position.containing_node == position_node(&semantic, "inherit-parent") &&
                    box.x == 14.0f && box.y == 308.0f);
            }
        }
    }
    for (index = 0u; index < POSITION_STACK_COUNT; ++index)
    {
        const uint16_t node = position_node(&semantic, stack_ids[index]);
        athena_css2_stacking_t stacking;
        POSITION_CHECK(athena_css2_stacking(&semantic, node, &stacking) == ATHENA_STATUS_SUCCESS);
        POSITION_CHECK(stacking.node_index == node);
        if (index == 0u) { POSITION_CHECK(stacking.z_index == -1); }
        if (index == 8u) { POSITION_CHECK(stacking.z_index == 1); }
        if (index == 9u) { POSITION_CHECK(stacking.z_index == 2); }
        if (index == 11u) { POSITION_CHECK(stacking.parent_index == position_node(&semantic, "inherit-parent")); }
    }
    for (index = 0u; index < POSITION_CLIP_COUNT; ++index)
    {
        const uint16_t node = position_node(&semantic, clip_ids[index]);
        const uint16_t box_index = position_box(&frame, &semantic, node);
        athena_paint_clip_t clip = {0};
        uint16_t clip_index;
        POSITION_CHECK(box_index != ATHENA_INVALID_ID16);
        for (clip_index = 0u; clip_index < frame.clips.count; ++clip_index)
        {
            POSITION_CHECK(athena_paint_clip(&frame, clip_index, &clip) != 0u);
            if (clip.box_index == box_index) break;
        }
        POSITION_CHECK(clip_index < frame.clips.count && clip.x == expected_clips[index][0] &&
            clip.y == expected_clips[index][1] && clip.width == expected_clips[index][2] &&
            clip.height == expected_clips[index][3]);
        if (index == 5u) { POSITION_CHECK(clip.parent == 4u && clip.depth == 1u); }
    }
    {
        athena_paint_command_t first;
        athena_paint_command_t low;
        athena_paint_command_t high;
        POSITION_CHECK(athena_paint_command(&frame, 0u, &first) != 0u && first.color == 0x101112FFu);
        POSITION_CHECK(athena_paint_command(&frame, 24u, &low) != 0u && low.color == 0x0D0E0FFFu);
        POSITION_CHECK(athena_paint_command(&frame, 26u, &high) != 0u && high.color == 0x0A0B0CFFu);
        for (index = 0u; index < frame.commands.count; ++index)
        {
            athena_paint_command_t command;
            POSITION_CHECK(athena_paint_command(&frame, index, &command) != 0u);
            POSITION_CHECK(command.color != 0x222324FFu && command.color != 0x28292AFFu &&
                command.color != 0x2B2C2DFFu && command.color != 0x2E2F30FFu);
        }
    }
    {
        athena_package_section_t section;
        athena_css2_position_t first;
        athena_css2_position_t original;
        athena_css2_position_t second;
        athena_css2_position_t query;
        uint8_t* records;
        POSITION_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_2_POSITION, &section) != 0u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&first, records, sizeof(first));
        memcpy(&original, &first, sizeof(original));
        memcpy(&second, records + sizeof(first), sizeof(second));
        first.reserved = 1u;
        memcpy(records, &first, sizeof(first));
        POSITION_CHECK(athena_css2_position(&semantic, original.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        first = original;
        first.node_index = second.node_index;
        memcpy(records, &first, sizeof(first));
        POSITION_CHECK(athena_css2_position(&semantic, second.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        POSITION_CHECK(athena_css2_position(&semantic, original.node_index, &query) == ATHENA_STATUS_SUCCESS);
    }
    {
        athena_package_section_t section;
        athena_css2_stacking_t first;
        athena_css2_stacking_t original;
        athena_css2_stacking_t query;
        uint8_t* records;
        POSITION_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_2_STACKING, &section) != 0u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&first, records, sizeof(first));
        memcpy(&original, &first, sizeof(original));
        first.z_index = 2;
        memcpy(records, &first, sizeof(first));
        POSITION_CHECK(athena_css2_stacking(&semantic, original.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        POSITION_CHECK(athena_css2_stacking(&semantic, original.node_index, &query) == ATHENA_STATUS_SUCCESS);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    POSITION_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    POSITION_CHECK(athena_test_render_allocate(&pixels, POSITION_PIXEL_BYTES, 64u));
    POSITION_CHECK(athena_render_target_init(&target, 640u, 480u, pixels.data,
        POSITION_PIXEL_BYTES, ATHENA_TEST_RENDER_STRIDE) == ATHENA_STATUS_SUCCESS);
    POSITION_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    POSITION_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    POSITION_CHECK(stats.command_count == 28u && stats.batch_count == 26u && stats.draw_call_count == 26u);
    POSITION_CHECK(athena_test_render_pixel(&target, 639u, 479u, 0xFFFFFFFFu));
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        POSITION_CHECK(output != 0);
        POSITION_CHECK(fwrite(pixels.data, 1u, POSITION_PIXEL_BYTES, output) == POSITION_PIXEL_BYTES);
        POSITION_CHECK(fclose(output) == 0);
    }
    session = athena_config_create();
    extension = athena_feature_extension_create();
    POSITION_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_2_POSITION, 0u) ==
        ATHENA_STATUS_SUCCESS);
    POSITION_CHECK(athena_semantic_open_config_ex(&package, &session, &extension, &semantic) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE && semantic.struct_size == 0u);
    POSITION_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_2_POSITION, 1u) ==
        ATHENA_STATUS_SUCCESS);
    POSITION_CHECK(athena_semantic_open_config_ex(&package, &session, &extension, &semantic) ==
        ATHENA_STATUS_SUCCESS);
    POSITION_CHECK(athena_semantic_open_config(&package, &session, &semantic) == ATHENA_STATUS_SUCCESS);
    POSITION_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    POSITION_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS2 positioning: containing blocks, offsets, stacking, clips, overflow and visibility: success\n");
    return 0;
}
