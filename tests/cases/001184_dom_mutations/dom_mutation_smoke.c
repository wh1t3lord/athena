#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "../../support/render_test.h"

#define DOM_CHECK(expression) \
    if (!(expression)) { \
        printf("DOM mutation check failed at line %d\n", __LINE__); \
        return 1; \
    } else ((void)0)

typedef struct dom_test_growth_t
{
    ATHENA_ALIGNAS(64) uint8_t bytes[131072];
    uint16_t allocations;
    uint16_t releases;
    uint8_t used;
} dom_test_growth_t;

typedef struct dom_test_events_t
{
    uint16_t types[32];
    athena_dom_handle_t handles[32];
    uint16_t count;
    uint16_t busy;
    athena_dom_session_t* session;
    athena_dom_handle_t control;
    athena_dom_handle_t form;
} dom_test_events_t;

static void* dom_test_allocate(void* user, uint32_t bytes, uint16_t alignment)
{
    dom_test_growth_t* growth = (dom_test_growth_t*)user;
    if (growth->used != 0u || bytes > sizeof(growth->bytes) || alignment > 64u) return 0;
    growth->used = 1u;
    ++growth->allocations;
    return growth->bytes;
}

static void dom_test_deallocate(void* user, void* pointer, uint32_t bytes, uint16_t alignment)
{
    dom_test_growth_t* growth = (dom_test_growth_t*)user;
    (void)bytes;
    (void)alignment;
    if (pointer != growth->bytes) return;
    ++growth->releases;
}

static void dom_test_event(void* user, const athena_dom_event_t* event)
{
    dom_test_events_t* events = (dom_test_events_t*)user;
    if (events->count < 32u)
    {
        events->types[events->count] = event->type;
        events->handles[events->count] = event->handle;
        ++events->count;
    }
    if (event->type == ATHENA_DOM_EVENT_VALUE)
    {
        if (athena_dom_set_value(events->session, events->control,
            athena_text_view_from_z("reentrant"), 0u) == ATHENA_STATUS_BUSY)
            ++events->busy;
        if (athena_dom_session_reserve(events->session, 0u, 0u, 0u, 0u) ==
            ATHENA_STATUS_BUSY) ++events->busy;
    }
    if (event->type == ATHENA_DOM_EVENT_INVALID)
    {
        uint16_t count = 0u;
        uint8_t valid = 0u;
        if (athena_dom_form_validate(events->session, events->form, 0, 0u,
            &count, &valid) == ATHENA_STATUS_BUSY) ++events->busy;
    }
}

static int dom_test_equal(athena_text_view_t text, const char* expected)
{
    const size_t size = strlen(expected);
    return text.size == size && (size == 0u || memcmp(text.data, expected, size) == 0);
}

static athena_dom_handle_t dom_test_find(const athena_dom_session_t* session, const char* id)
{
    athena_dom_handle_t handle = {ATHENA_INVALID_ID16, 0u};
    if (athena_dom_session_find_id(session, athena_text_view_from_z(id), &handle) !=
        ATHENA_STATUS_SUCCESS)
    {
        printf("DOM id not found: %s\n", id);
    }
    return handle;
}

static uint16_t dom_test_index(const athena_dom_session_t* session,
    athena_dom_handle_t handle, uint8_t attached)
{
    uint16_t index = ATHENA_INVALID_ID16;
    uint8_t actual = 0u;
    if (athena_dom_session_index(session, handle, &index, &actual) != ATHENA_STATUS_SUCCESS ||
        actual != attached) return ATHENA_INVALID_ID16;
    return index;
}

static athena_html50_form_validity_t dom_test_state(athena_dom_session_t* session,
    athena_dom_handle_t handle)
{
    athena_html50_form_validity_t state;
    memset(&state, 0, sizeof(state));
    if (athena_dom_control_state(session, handle, &state) != ATHENA_STATUS_SUCCESS)
        state.validity = 0xFFFFu;
    return state;
}

static int dom_test_request(athena_dom_session_t* session, athena_dom_handle_t form,
    const char* expected, uint16_t fields)
{
    char output[2048];
    athena_html50_form_request_t request;
    if (athena_dom_form_encode(session, form, 0, ATHENA_HTML20_FORM_METHOD_POST,
        output, (uint32_t)sizeof(output), &request) != ATHENA_STATUS_SUCCESS)
    {
        printf("DOM form encoding failed\n");
        return 0;
    }
    if (!dom_test_equal(request.target, "mutations") ||
        !dom_test_equal(request.body, expected) || request.field_count != fields)
    {
        printf("DOM request mismatch: %.*s, fields=%u\n", (int)request.body.size,
            request.body.data, (unsigned int)request.field_count);
        return 0;
    }
    printf("form|%.*s|%u\n", (int)request.body.size, request.body.data,
        (unsigned int)request.field_count);
    return 1;
}

static int dom_test_links(const athena_dom_session_t* session)
{
    const athena_semantic_image_t* image = athena_dom_session_image(session);
    uint16_t index;
    for (index = 0u; index < image->nodes.count; ++index)
    {
        athena_dom_node_t node;
        if (!athena_dom_node(image, index, &node)) return 0;
        if ((node.parent != ATHENA_INVALID_ID16 &&
            (node.parent >= index || node.subtree_end > image->nodes.count)) ||
            (node.first_child != ATHENA_INVALID_ID16 && node.first_child != index + 1u) ||
            (node.next_sibling != ATHENA_INVALID_ID16 && node.next_sibling != node.subtree_end))
        {
            printf("bad preorder at %u: parent=%u child=%u next=%u end=%u count=%u\n",
                (unsigned int)index, (unsigned int)node.parent, (unsigned int)node.first_child,
                (unsigned int)node.next_sibling, (unsigned int)node.subtree_end,
                (unsigned int)image->nodes.count);
            return 0;
        }
    }
    return 1;
}

static int dom_test_text_order(const athena_dom_session_t* session,
    const char* first, const char* second, const char* third)
{
    const athena_semantic_image_t* image = athena_dom_session_image(session);
    const char* expected[3];
    uint16_t found = 0u;
    uint16_t index;
    expected[0] = first;
    expected[1] = second;
    expected[2] = third;
    for (index = 0u; index < image->nodes.count; ++index)
    {
        athena_dom_node_t node;
        athena_text_view_t text;
        if (!athena_dom_node(image, index, &node) ||
            (node.flags & ATHENA_DOM_NODE_KIND_MASK) != ATHENA_DOM_NODE_TEXT ||
            !athena_semantic_string(image, node.text_id, &text) || text.size < 2u ||
            text.data[0] != 'R') continue;
        if (found >= 3u || !dom_test_equal(text, expected[found])) return 0;
        ++found;
    }
    return found == 3u;
}

int main(int argc, char** argv)
{
    ATHENA_ALIGNAS(64) uint8_t bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
    ATHENA_ALIGNAS(64) uint8_t memory[65536];
    ATHENA_ALIGNAS(64) uint8_t small_memory[32768];
    athena_test_render_io_t io;
    athena_package_t package = {0};
    athena_package_t legacy_package;
    athena_paint_frame_t frame;
    athena_semantic_image_t semantic = {0};
    athena_semantic_image_t legacy_image;
    athena_config_t config = athena_config_create();
    athena_dom_session_config_t session_config = athena_dom_session_config_create();
    athena_dom_session_t session = {0};
    athena_dom_session_t small = {0};
    athena_dom_handle_t form, text, area, check, radio_a, radio_b, option_a, option_b;
    athena_dom_handle_t grid, row0, row1, cell0, cell1, cell2, text_node;
    athena_dom_handle_t invalid[4];
    athena_dom_dirty_range_t dirty[16];
    athena_dom_node_t row_node;
    athena_html50_form_validity_t validity;
    athena_dom_session_stats_t stats;
    dom_test_growth_t growth;
    dom_test_events_t events;
    uint32_t memory_bytes = 0u;
    uint16_t alignment = 0u;
    uint16_t count = 0u;
    uint8_t valid = 0u;
    athena_status_t validate_status;
    const athena_feature_set_t features = athena_get_compiled_features();
    static const char initial[] = "text=initial&check=yes&choice=a&single=a&area=initial";
    static const char changed[] = "text=changed&choice=b&single=b&area=line1%0D%0Aline2";
    static const char reserved[] = "text=reserve&check=yes&choice=b&single=b&area=initial";
    memset(&growth, 0, sizeof(growth));
    memset(&events, 0, sizeof(events));
    if (argc != 2) return 1;
    DOM_CHECK(athena_feature_set_contains(&features, ATHENA_FEATURE_DOM_MUTATIONS) != 0u);
    DOM_CHECK(athena_test_render_open(argv[1], bytes, (uint32_t)sizeof(bytes),
        &package, &frame, &io) == ATHENA_STATUS_SUCCESS && package.read_calls == 2u);
    DOM_CHECK(athena_semantic_open(&package, &semantic) == ATHENA_STATUS_SUCCESS);
    legacy_package = package;
    legacy_package.header.html_profile = ATHENA_HTML_PROFILE_HTML_2_0;
    legacy_image = semantic;
    legacy_image.package = &legacy_package;
    DOM_CHECK(athena_dom_session_layout(&legacy_image, &session_config,
        &memory_bytes, &alignment) == ATHENA_STATUS_PROFILE_MISMATCH);
    DOM_CHECK(athena_config_set_feature(&config, ATHENA_FEATURE_DOM_MUTATIONS, 0u) ==
        ATHENA_STATUS_SUCCESS);
    DOM_CHECK(athena_dom_session_open(&semantic, &config, &session_config,
        memory, (uint32_t)sizeof(memory), &session) == ATHENA_STATUS_UNSUPPORTED_FEATURE);
    DOM_CHECK(athena_config_set_feature(&config, ATHENA_FEATURE_DOM_MUTATIONS, 1u) ==
        ATHENA_STATUS_SUCCESS);
    session_config.node_capacity = (uint16_t)(semantic.nodes.count + 16u);
    session_config.attribute_capacity = (uint16_t)(semantic.attributes.count + 32u);
    session_config.string_capacity = (uint16_t)(semantic.string_table.count + 64u);
    session_config.string_bytes = semantic.strings.size + 2048u;
    session_config.max_memory_bytes = (uint32_t)sizeof(growth.bytes);
    session_config.allocate = dom_test_allocate;
    session_config.deallocate = dom_test_deallocate;
    session_config.user_data = &growth;
    session_config.event_callback = dom_test_event;
    session_config.event_user_data = &events;
    DOM_CHECK(athena_dom_session_layout(&semantic, &session_config,
        &memory_bytes, &alignment) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK(memory_bytes <= sizeof(memory) && alignment <= 64u);
    DOM_CHECK(athena_dom_session_open(&semantic, &config, &session_config,
        memory, (uint32_t)sizeof(memory), &session) == ATHENA_STATUS_SUCCESS);
    events.session = &session;
    DOM_CHECK(athena_dom_session_image(&session)->id_lookup.count == 0u);
    form = dom_test_find(&session, "form");
    events.form = form;
    text = dom_test_find(&session, "text");
    events.control = text;
    area = dom_test_find(&session, "area");
    check = dom_test_find(&session, "check");
    radio_a = dom_test_find(&session, "radio_a");
    radio_b = dom_test_find(&session, "radio_b");
    option_a = dom_test_find(&session, "option_a");
    option_b = dom_test_find(&session, "option_b");
    DOM_CHECK(dom_test_index(&session, option_a, 1u) != ATHENA_INVALID_ID16);
    grid = dom_test_find(&session, "grid");
    DOM_CHECK(dom_test_request(&session, form, initial, 5u));
    DOM_CHECK(athena_dom_session_set_enabled(&session, 0u) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK(athena_dom_set_value(&session, text, athena_text_view_from_z("disabled"), 0u) ==
        ATHENA_STATUS_UNSUPPORTED_FEATURE);
    DOM_CHECK(athena_dom_session_set_enabled(&session, 1u) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK(athena_dom_set_value(&session, text, athena_text_view_from_z("ab"),
        ATHENA_DOM_MUTATION_USER_EDIT) == ATHENA_STATUS_SUCCESS);
    validity = dom_test_state(&session, text);
    DOM_CHECK((validity.validity & ATHENA_HTML50_FORM_VALIDITY_TOO_SHORT) != 0u &&
        (validity.validity & ATHENA_HTML50_FORM_VALIDITY_TOO_LONG) == 0u);
    DOM_CHECK(athena_dom_set_value(&session, text, athena_text_view_from_z("abcdefghijk"),
        ATHENA_DOM_MUTATION_USER_EDIT) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK((dom_test_state(&session, text).validity & ATHENA_HTML50_FORM_VALIDITY_TOO_LONG) != 0u);
    DOM_CHECK(athena_dom_set_value(&session, text, athena_text_view_from_z("a"), 0u) ==
        ATHENA_STATUS_SUCCESS);
    validity = dom_test_state(&session, text);
    DOM_CHECK((validity.validity & (ATHENA_HTML50_FORM_VALIDITY_TOO_SHORT |
        ATHENA_HTML50_FORM_VALIDITY_TOO_LONG)) == 0u);
    DOM_CHECK(athena_dom_set_custom_validity(&session, text,
        athena_text_view_from_z("bad")) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK((dom_test_state(&session, text).validity &
        ATHENA_HTML50_FORM_VALIDITY_CUSTOM_ERROR) != 0u);
    DOM_CHECK(athena_dom_set_custom_validity(&session, text,
        athena_text_view_make(0, 0u)) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK(athena_dom_set_value(&session, text, athena_text_view_from_z("changed"), 0u) ==
        ATHENA_STATUS_SUCCESS && dom_test_state(&session, text).validity == 0u);
    DOM_CHECK(athena_dom_set_checked(&session, check, 0u) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK((dom_test_state(&session, check).validity &
        ATHENA_HTML50_FORM_VALIDITY_VALUE_MISSING) != 0u);
    DOM_CHECK(athena_dom_set_checked(&session, radio_b, 1u) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK((dom_test_state(&session, radio_a).flags & ATHENA_HTML50_FORM_CONTROL_CHECKED) == 0u &&
        (dom_test_state(&session, radio_b).flags & ATHENA_HTML50_FORM_CONTROL_CHECKED) != 0u);
    DOM_CHECK(athena_dom_set_selected(&session, option_b, 1u) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK(athena_dom_set_value(&session, area, athena_text_view_from_z("line1\nline2"), 0u) ==
        ATHENA_STATUS_SUCCESS);
    DOM_CHECK(dom_test_request(&session, form, changed, 4u));
    validate_status = athena_dom_form_validate(&session, form, 0, 0u, &count, &valid);
    DOM_CHECK(validate_status == ATHENA_STATUS_SUCCESS && count == 1u && valid == 0u);
    DOM_CHECK(athena_dom_form_validate(&session, form, invalid, 0u, &count, &valid) ==
        ATHENA_STATUS_OUT_OF_MEMORY && count == 1u && valid == 0u);
    DOM_CHECK(athena_dom_form_validate(&session, form, invalid, 4u, &count, &valid) ==
        ATHENA_STATUS_SUCCESS && count == 1u && valid == 0u &&
        invalid[0].index == check.index && invalid[0].generation == check.generation);
    DOM_CHECK(events.busy >= 2u && events.count != 0u);
    DOM_CHECK(events.busy >= 3u);
    DOM_CHECK(athena_dom_set_custom_validity(&session, text,
        athena_text_view_from_z("custom")) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK(athena_dom_reset_form(&session, form) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK(dom_test_request(&session, form, initial, 5u));
    DOM_CHECK((dom_test_state(&session, text).validity &
        ATHENA_HTML50_FORM_VALIDITY_CUSTOM_ERROR) != 0u);
    DOM_CHECK(athena_dom_set_custom_validity(&session, text,
        athena_text_view_make(0, 0u)) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK(athena_dom_set_attribute(&session, text, athena_text_view_from_z("value"),
        athena_text_view_from_z("default")) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK(athena_dom_set_attribute(&session, text, athena_text_view_from_z("maxlength"),
        athena_text_view_from_z("3")) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK(athena_dom_set_attribute(&session, text, athena_text_view_from_z("minlength"),
        athena_text_view_from_z("1")) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK(athena_dom_set_attribute(&session, text, athena_text_view_from_z("maxlength"),
        athena_text_view_from_z("3")) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK(athena_dom_set_value(&session, text, athena_text_view_from_z("four"),
        ATHENA_DOM_MUTATION_USER_EDIT) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK((dom_test_state(&session, text).validity & ATHENA_HTML50_FORM_VALIDITY_TOO_LONG) != 0u);
    DOM_CHECK(athena_dom_reset_form(&session, form) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK(dom_test_request(&session, form,
        "text=default&check=yes&choice=a&single=a&area=initial", 5u));
    DOM_CHECK(athena_dom_table_insert_row(&session, grid, 0, &row1) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK(dom_test_links(&session));
    DOM_CHECK(athena_dom_row_insert_cell(&session, row1, 0, &cell1) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK(dom_test_links(&session));
    DOM_CHECK(athena_dom_create_text(&session, athena_text_view_from_z("R1C1"), &text_node) ==
        ATHENA_STATUS_SUCCESS);
    DOM_CHECK(athena_dom_insert(&session, cell1, text_node, 0) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK(dom_test_links(&session));
    DOM_CHECK(athena_dom_set_attribute(&session, row1, athena_text_view_from_z("id"),
        athena_text_view_from_z("row1")) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK(athena_dom_set_attribute(&session, cell1, athena_text_view_from_z("id"),
        athena_text_view_from_z("cell11")) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK(athena_dom_find_id(athena_dom_session_image(&session),
        athena_text_view_from_z("row1"), &row_node) != 0u);
    DOM_CHECK(athena_dom_find_id(athena_dom_session_image(&session),
        athena_text_view_from_z("cell11"), &row_node) != 0u);
    DOM_CHECK(athena_dom_row_insert_cell(&session, row1, 0, &cell2) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK(athena_dom_create_text(&session, athena_text_view_from_z("R1C2"), &text_node) ==
        ATHENA_STATUS_SUCCESS);
    DOM_CHECK(athena_dom_insert(&session, cell2, text_node, 0) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK(dom_test_links(&session));
    DOM_CHECK(athena_dom_set_attribute(&session, cell2, athena_text_view_from_z("id"),
        athena_text_view_from_z("cell12")) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK(athena_dom_table_insert_row(&session, grid, &row1, &row0) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK(dom_test_links(&session));
    DOM_CHECK(athena_dom_row_insert_cell(&session, row0, 0, &cell0) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK(dom_test_links(&session));
    DOM_CHECK(athena_dom_create_text(&session, athena_text_view_from_z("R0C1"), &text_node) ==
        ATHENA_STATUS_SUCCESS);
    DOM_CHECK(athena_dom_insert(&session, cell0, text_node, 0) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK(dom_test_links(&session));
    DOM_CHECK(dom_test_text_order(&session, "R0C1", "R1C1", "R1C2"));
    DOM_CHECK(athena_dom_detach(&session, row1) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK(dom_test_index(&session, row1, 0u) != ATHENA_INVALID_ID16);
    DOM_CHECK(athena_dom_session_find_id(&session, athena_text_view_from_z("row1"), &text_node) ==
        ATHENA_STATUS_INVALID_ARGUMENT);
    DOM_CHECK(dom_test_text_order(&session, "R0C1", "R0C1", "R0C1") == 0);
    DOM_CHECK(athena_dom_insert(&session, grid, row1, &row0) == ATHENA_STATUS_INVALID_ARGUMENT);
    DOM_CHECK(athena_dom_session_node(&session, row0, &row_node) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK(athena_dom_session_handle(&session, row_node.parent, &text_node) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK(athena_dom_insert(&session, text_node, row1, &row0) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK(dom_test_text_order(&session, "R1C1", "R1C2", "R0C1"));
    DOM_CHECK(athena_dom_destroy(&session, cell2) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK(athena_dom_session_index(&session, cell2, &count, &valid) == ATHENA_STATUS_INVALID_STATE);
    DOM_CHECK(athena_dom_create_element(&session, athena_text_view_from_z("td"), &cell0) ==
        ATHENA_STATUS_SUCCESS);
    DOM_CHECK(cell0.index != cell2.index || cell0.generation != cell2.generation);
    DOM_CHECK(athena_dom_create_element(&session, athena_text_view_from_z("input"), &cell1) ==
        ATHENA_STATUS_SUCCESS);
    DOM_CHECK(athena_dom_set_attribute(&session, cell1, athena_text_view_from_z("type"),
        athena_text_view_from_z("text")) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK(athena_dom_set_attribute(&session, cell1, athena_text_view_from_z("name"),
        athena_text_view_from_z("external")) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK(athena_dom_set_attribute(&session, cell1, athena_text_view_from_z("form"),
        athena_text_view_from_z("form")) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK(athena_dom_set_attribute(&session, cell1, athena_text_view_from_z("value"),
        athena_text_view_from_z("outside")) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK(athena_dom_session_node(&session, grid, &row_node) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK(athena_dom_session_handle(&session, row_node.parent, &row0) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK(athena_dom_insert(&session, row0, cell1, &grid) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK(dom_test_request(&session, form,
        "text=default&check=yes&choice=a&single=a&area=initial&external=outside", 6u));
    DOM_CHECK(athena_dom_destroy(&session, cell1) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK(athena_dom_consume_dirty(&session, 0, 0u, &count) == ATHENA_STATUS_OUT_OF_MEMORY &&
        count != 0u);
    DOM_CHECK(athena_dom_consume_dirty(&session, dirty, 16u, &count) == ATHENA_STATUS_SUCCESS &&
        count <= 16u);
    DOM_CHECK(athena_dom_consume_dirty(&session, 0, 0u, &count) == ATHENA_STATUS_SUCCESS && count == 0u);
    DOM_CHECK(athena_dom_set_value(&session, text, athena_text_view_from_z("reserve"), 0u) ==
        ATHENA_STATUS_SUCCESS);
    DOM_CHECK(athena_dom_set_checked(&session, check, 1u) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK(athena_dom_set_checked(&session, radio_b, 1u) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK(athena_dom_set_selected(&session, option_b, 1u) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK(athena_dom_session_reserve(&session,
        (uint16_t)(session_config.node_capacity + 16u),
        (uint16_t)(session_config.attribute_capacity + 32u),
        (uint16_t)(session_config.string_capacity + 64u),
        session_config.string_bytes + 2048u) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK(growth.allocations == 1u);
    DOM_CHECK(dom_test_index(&session, row1, 1u) != ATHENA_INVALID_ID16);
    DOM_CHECK(dom_test_request(&session, form, reserved, 5u));
    DOM_CHECK(athena_dom_session_stats(&session, &stats) == ATHENA_STATUS_SUCCESS &&
        stats.memory_bytes > memory_bytes && stats.attached_count < stats.node_count);
    DOM_CHECK(athena_dom_session_reserve(&session,
        (uint16_t)(session_config.node_capacity + 32u),
        (uint16_t)(session_config.attribute_capacity + 64u),
        (uint16_t)(session_config.string_capacity + 128u),
        session_config.string_bytes + 4096u) == ATHENA_STATUS_OUT_OF_MEMORY);
    DOM_CHECK(dom_test_request(&session, form, reserved, 5u));
    athena_dom_session_release(&session);
    DOM_CHECK(growth.releases == 1u);

    session_config = athena_dom_session_config_create();
    DOM_CHECK(athena_dom_session_layout(&semantic, &session_config,
        &memory_bytes, &alignment) == ATHENA_STATUS_SUCCESS && memory_bytes <= sizeof(small_memory));
    DOM_CHECK(athena_dom_session_open(&semantic, &config, &session_config,
        small_memory, (uint32_t)sizeof(small_memory), &small) == ATHENA_STATUS_SUCCESS);
    DOM_CHECK(athena_dom_create_element(&small, athena_text_view_from_z("tr"), &row0) ==
        ATHENA_STATUS_OUT_OF_MEMORY);
    athena_dom_session_release(&small);
    printf("DOM mutations: bounded forms, custom/length validity, tables, handles, events and reserve: success\n");
    return 0;
}
