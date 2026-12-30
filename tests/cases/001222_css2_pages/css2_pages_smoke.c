#include "../../support/render_test.h"

#define PAGE_CHECK(expression) \
    if (!(expression)) { printf("CSS2 page check failed at line %d\n", __LINE__); return 1; } \
    else ((void)0)
#define PAGE_TARGET_COUNT 14u
#define PAGE_RECORD_COUNT 11u
#define PAGE_PIXEL_BYTES (200u * 100u * 4u)

ATHENA_STATIC_ASSERT(ATHENA_FEATURE_WORD_COUNT == 4u, "legacy feature ABI changed");
ATHENA_STATIC_ASSERT(ATHENA_FEATURE_EXTENSION_WORD_COUNT == 4u, "extended feature ABI changed");
ATHENA_STATIC_ASSERT(sizeof(athena_css2_page_style_t) == 12u, "CSS2 page style stride changed");
ATHENA_STATIC_ASSERT(sizeof(athena_css2_page_t) == 28u, "CSS2 page stride changed");

static const char* const target_ids[PAGE_TARGET_COUNT] = {
    "alpha", "beta", "gamma", "forced", "after", "left", "right", "right-again",
    "chapter", "chapter-next", "avoid", "inherit-parent", "inherit-child", "tail"
};
static const uint16_t expected_style_page[PAGE_TARGET_COUNT] = {
    0u, 0u, 1u, 2u, 2u, 3u, 4u, 6u, 7u, 7u, 8u, 9u, 9u, 10u
};
static const uint16_t expected_breaks[PAGE_TARGET_COUNT] = {
    0u, 0u, 0u, 1u, 64u, 9u, 17u, 17u, 0u, 0u, 4096u, 64u, 64u, 0u
};
static const uint8_t expected_orphans[PAGE_TARGET_COUNT] = {
    2u, 2u, 2u, 2u, 2u, 2u, 2u, 2u, 2u, 2u, 1u, 3u, 3u, 2u
};
static const uint8_t expected_widows[PAGE_TARGET_COUNT] = {
    2u, 2u, 2u, 2u, 2u, 2u, 2u, 2u, 2u, 2u, 1u, 4u, 4u, 2u
};
static const uint16_t expected_first_box[PAGE_RECORD_COUNT] = {
    0u, 4u, 5u, 7u, 8u, 65535u, 9u, 10u, 12u, 13u, 15u
};
static const uint16_t expected_box_count[PAGE_RECORD_COUNT] = {
    4u, 1u, 2u, 1u, 1u, 0u, 1u, 2u, 1u, 2u, 1u
};
static const uint16_t expected_first_text[PAGE_RECORD_COUNT] = {
    0u, 2u, 3u, 5u, 6u, 65535u, 7u, 8u, 10u, 11u, 12u
};
static const uint16_t expected_text_count[PAGE_RECORD_COUNT] = {
    2u, 1u, 2u, 1u, 1u, 0u, 1u, 2u, 1u, 1u, 1u
};
static const uint16_t expected_first_command[PAGE_RECORD_COUNT] = {
    0u, 4u, 6u, 10u, 12u, 65535u, 14u, 16u, 20u, 22u, 24u
};
static const uint16_t expected_command_count[PAGE_RECORD_COUNT] = {
    4u, 2u, 4u, 2u, 2u, 0u, 2u, 4u, 2u, 2u, 2u
};
static const uint8_t expected_marks[PAGE_RECORD_COUNT] = {
    3u, 1u, 0u, 1u, 0u, 1u, 0u, 2u, 0u, 1u, 0u
};
static const char* const expected_page_names[PAGE_RECORD_COUNT] = {
    ":first", ":left", ":right", ":left", ":right", ":left", ":right", "chapter",
    ":right", ":left", ":right"
};

static uint16_t page_node(const athena_semantic_image_t* image, const char* id)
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

static int page_name(const athena_semantic_image_t* image, uint16_t id, const char* expected)
{
    athena_text_view_t text;
    const size_t size = strlen(expected);
    return athena_semantic_string(image, id, &text) && text.size == size &&
        memcmp(text.data, expected, size) == 0;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[16384];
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
    PAGE_CHECK(athena_feature_set_contains_extension(&extensions, ATHENA_FEATURE_CSS_2_PAGE) != 0u);
    PAGE_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS);
    PAGE_CHECK(package.read_calls == 2u && io.read_calls == 2u);
    PAGE_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    PAGE_CHECK(semantic.nodes.count == 41u && semantic.rules.count == 15u &&
        frame.layout.boxes.count == 16u && frame.layout.texts.count == 13u &&
        frame.layout.glyphs.count == 13u && frame.commands.count == 26u &&
        frame.batches.count == 26u && frame.clips.count == 0u);
    {
        athena_package_feature_extensions_t requirements;
        PAGE_CHECK(athena_package_feature_extensions(&package, &requirements) == ATHENA_STATUS_SUCCESS);
        for (index = 0u; index < ATHENA_FEATURE_EXTENSION_WORD_COUNT; ++index)
        {
            PAGE_CHECK(requirements.required_features[index] == 0u);
            PAGE_CHECK(requirements.optional_features[index] == (index == 1u ? 4u : 0u));
        }
    }
    {
        athena_package_section_t styles;
        athena_package_section_t pages;
        PAGE_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_2_PAGE_STYLE, &styles) != 0u);
        PAGE_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_2_PAGES, &pages) != 0u);
        PAGE_CHECK(styles.count == 17u && styles.stride == 12u && styles.version == 1u &&
            pages.count == PAGE_RECORD_COUNT && pages.stride == 28u && pages.version == 1u);
    }
    {
        uint16_t count = 0u;
        PAGE_CHECK(athena_css2_page_count(&semantic, &count) == ATHENA_STATUS_SUCCESS &&
            count == PAGE_RECORD_COUNT);
    }
    for (index = 0u; index < PAGE_TARGET_COUNT; ++index)
    {
        const uint16_t node = page_node(&semantic, target_ids[index]);
        athena_css2_page_style_t style;
        PAGE_CHECK(node != ATHENA_INVALID_ID16);
        {
            const athena_status_t style_status = athena_css2_page_style(&semantic, node, &style);
            if (style_status != ATHENA_STATUS_SUCCESS)
                printf("style lookup %s node=%u status=%d\n", target_ids[index], (unsigned)node, (int)style_status);
            PAGE_CHECK(style_status == ATHENA_STATUS_SUCCESS);
        }
        PAGE_CHECK(style.node_index == node && style.page_index == expected_style_page[index] &&
            style.break_flags == expected_breaks[index] && style.orphans == expected_orphans[index] &&
            style.widows == expected_widows[index] && style.reserved[0] == 0u && style.reserved[1] == 0u);
        if (index == 8u || index == 9u)
        {
            PAGE_CHECK(page_name(&semantic, style.name_id, "chapter"));
        }
        else
        {
            PAGE_CHECK(style.name_id == ATHENA_INVALID_ID16);
        }
    }
    for (index = 0u; index < PAGE_RECORD_COUNT; ++index)
    {
        athena_css2_page_t page;
        PAGE_CHECK(athena_css2_page(&semantic, index, &page) == ATHENA_STATUS_SUCCESS);
        PAGE_CHECK(page.page_index == index && page.first_box == expected_first_box[index] &&
            page.box_count == expected_box_count[index] && page.first_text == expected_first_text[index] &&
            page.text_count == expected_text_count[index] && page.first_glyph == expected_first_text[index] &&
            page.glyph_count == expected_text_count[index] && page.first_command == expected_first_command[index] &&
            page.command_count == expected_command_count[index] && page.viewport_width == 200u &&
            page.viewport_height == 100u && page.marks == expected_marks[index] &&
            page.reserved == 0u && page.reserved2 == 0u);
        PAGE_CHECK(page_name(&semantic, page.name_id, expected_page_names[index]));
    }
    {
        athena_css2_page_t query;
        PAGE_CHECK(athena_css2_page(&semantic, PAGE_RECORD_COUNT, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
    }
    {
        athena_package_section_t section;
        athena_css2_page_style_t original;
        athena_css2_page_style_t changed;
        athena_css2_page_style_t query;
        uint8_t* records;
        PAGE_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_2_PAGE_STYLE, &section) != 0u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&original, records, sizeof(original));
        changed = original;
        changed.reserved[0] = 1u;
        memcpy(records, &changed, sizeof(changed));
        PAGE_CHECK(athena_css2_page_style(&semantic, original.node_index, &query) ==
            ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        PAGE_CHECK(athena_css2_page_style(&semantic, original.node_index, &query) == ATHENA_STATUS_SUCCESS);
    }
    {
        athena_package_section_t section;
        athena_css2_page_t original;
        athena_css2_page_t changed;
        athena_css2_page_t query;
        uint8_t* records;
        PAGE_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_CSS_2_PAGES, &section) != 0u);
        records = bytes + ATHENA_BINARY_HEADER_SIZE + section.offset;
        memcpy(&original, records, sizeof(original));
        changed = original;
        changed.reserved2 = 1u;
        memcpy(records, &changed, sizeof(changed));
        PAGE_CHECK(athena_css2_page(&semantic, 0u, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records, &original, sizeof(original));
        memcpy(&original, records + 5u * sizeof(original), sizeof(original));
        changed = original;
        changed.first_box = 0u;
        memcpy(records + 5u * sizeof(changed), &changed, sizeof(changed));
        PAGE_CHECK(athena_css2_page(&semantic, 5u, &query) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
        memcpy(records + 5u * sizeof(original), &original, sizeof(original));
        PAGE_CHECK(athena_css2_page(&semantic, 5u, &query) == ATHENA_STATUS_SUCCESS);
    }
    {
        athena_css2_page_t first;
        PAGE_CHECK(athena_css2_page(&semantic, 0u, &first) == ATHENA_STATUS_SUCCESS);
        frame.commands.count = first.command_count;
        frame.commands.size = (uint32_t)first.command_count * sizeof(athena_paint_command_t);
        frame.batches.count = 4u;
        frame.batches.size = 4u * sizeof(athena_paint_batch_t);
    }
    config = athena_render_config_create();
    config.clear_color = 0xFFFFFFFFu;
    PAGE_CHECK(athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) ==
        ATHENA_STATUS_SUCCESS);
    PAGE_CHECK(athena_test_render_allocate(&pixels, PAGE_PIXEL_BYTES, 64u));
    PAGE_CHECK(athena_render_target_init(&target, 200u, 100u, pixels.data,
        PAGE_PIXEL_BYTES, 800u) == ATHENA_STATUS_SUCCESS);
    PAGE_CHECK(athena_render_draw(&context, &frame, &target, &stats) == ATHENA_STATUS_SUCCESS);
    PAGE_CHECK(athena_render_readback(&context, &target) == ATHENA_STATUS_SUCCESS);
    PAGE_CHECK(stats.command_count == 4u && stats.batch_count == 4u && stats.draw_call_count == 4u);
    PAGE_CHECK(athena_test_render_pixel(&target, 100u, 20u, 0xFF0000FFu));
    PAGE_CHECK(athena_test_render_pixel(&target, 100u, 60u, 0x00FF00FFu));
    PAGE_CHECK(athena_test_render_pixel(&target, 100u, 90u, 0xFFFFFFFFu));
    if (argc == 3)
    {
        FILE* output = fopen(argv[2], "wb");
        PAGE_CHECK(output != 0);
        PAGE_CHECK(fwrite(pixels.data, 1u, PAGE_PIXEL_BYTES, output) == PAGE_PIXEL_BYTES);
        PAGE_CHECK(fclose(output) == 0);
    }
    session = athena_config_create();
    extension = athena_feature_extension_create();
    PAGE_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_2_PAGE, 0u) ==
        ATHENA_STATUS_SUCCESS);
    PAGE_CHECK(athena_semantic_open_config_ex(&package, &session, &extension, &semantic) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE && semantic.struct_size == 0u);
    PAGE_CHECK(athena_feature_extension_set_feature(&extension, ATHENA_FEATURE_CSS_2_PAGE, 1u) ==
        ATHENA_STATUS_SUCCESS);
    PAGE_CHECK(athena_semantic_open_config_ex(&package, &session, &extension, &semantic) ==
        ATHENA_STATUS_SUCCESS);
    PAGE_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    PAGE_CHECK(athena_render_target_release(&context, &target) == ATHENA_STATUS_SUCCESS);
    PAGE_CHECK(athena_render_release(&context) == ATHENA_STATUS_SUCCESS);
    athena_test_render_free(&pixels);
    printf("CSS2 pages: forced/automatic breaks, named/parity pages, computed records and switches: success\n");
    return 0;
}
