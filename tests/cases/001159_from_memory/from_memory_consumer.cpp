#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "../../support/render_test.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <type_traits>
#include <vector>

#define FROM_MEMORY_CPP_CHECK(expression) do { \
    if (!(expression)) { \
        std::fprintf(stderr, "from-memory C++ check failed at line %d\n", __LINE__); \
        return 1; \
    } \
} while (false)

namespace
{
    struct output_storage
    {
        athena_test_render_buffer_t package = {0, 0};
        athena_test_render_buffer_t resources = {0, 0};
        athena_test_render_buffer_t chunks = {0, 0};
        athena_source_output_t value = {};

        ~output_storage()
        {
            athena_test_render_free(&package);
            athena_test_render_free(&resources);
            athena_test_render_free(&chunks);
        }

        bool initialize()
        {
            if (!athena_test_render_allocate(&package, 131072u, 64u) ||
                !athena_test_render_allocate(&resources, 4096u, 64u) ||
                !athena_test_render_allocate(&chunks, 262144u, 64u)) return false;
            std::memset(&value, 0, sizeof(value));
            value.package = package.data;
            value.package_capacity = 131072u;
            value.resources = resources.data;
            value.resource_capacity = 4096u;
            value.chunks = chunks.data;
            value.chunk_capacity = 262144u;
            return true;
        }
    };

    athena_status_t add_input(athena_source_session_t& session, const char* path,
        const void* bytes, uint32_t size, uint16_t kind, uint16_t mode, uint32_t external_size = 0u)
    {
        athena_source_input_t input = {};
        uint16_t index = ATHENA_INVALID_ID16;
        input.logical_path = athena_text_view_from_z(path);
        input.bytes = athena_text_view_make(static_cast<const char*>(bytes), size);
        input.kind = kind;
        input.resource_mode = mode;
        input.external_size = external_size;
        return athena_source_compile_add_source(&session, &input, &index);
    }

    athena_status_t add_document(athena_source_session_t& session, const char* name)
    {
        athena_source_document_t document = {};
        uint16_t id = ATHENA_INVALID_ID16;
        document.name = athena_text_view_from_z(name);
        return athena_source_compile_add_document(&session, &document, &id);
    }

    athena_status_t add_reference(athena_source_session_t& session, const char* target)
    {
        athena_source_reference_t reference = {};
        reference.target = athena_text_view_from_z(target);
        return athena_source_compile_add_reference(&session, &reference);
    }

    athena_status_t add_dependency(athena_source_session_t& session, const char* source,
        const char* target, uint16_t relation)
    {
        athena_source_dependency_t dependency = {};
        dependency.source = athena_text_view_from_z(source);
        dependency.target = athena_text_view_from_z(target);
        dependency.relation = relation;
        return athena_source_compile_add_dependency(&session, &dependency);
    }

    athena_status_t populate_document(athena_source_session_t& session, bool first,
        bool reverse, char* html, char* css, unsigned char* pixel, unsigned char* logo)
    {
        const char* name = first ? "a-first.html" : "z-last.html";
        athena_status_t status = add_document(session, name);
        if (status != ATHENA_STATUS_SUCCESS) return status;
        status = add_reference(session, first ? "z-last.html" : "a-first.html");
        if (status != ATHENA_STATUS_SUCCESS) return status;
        if (reverse)
        {
            status = add_input(session, "logo.bin", logo, 4u, ATHENA_SOURCE_KIND_RESOURCE,
                ATHENA_RESOURCE_MODE_EMBEDDED);
            if (status == ATHENA_STATUS_SUCCESS)
                status = add_input(session, "shared.css", css, static_cast<uint32_t>(std::strlen(css)),
                    ATHENA_SOURCE_KIND_CSS, ATHENA_RESOURCE_MODE_METADATA);
            if (status == ATHENA_STATUS_SUCCESS)
                status = add_input(session, name, html, static_cast<uint32_t>(std::strlen(html)),
                    ATHENA_SOURCE_KIND_HTML, ATHENA_RESOURCE_MODE_METADATA);
        }
        else
        {
            status = add_input(session, name, html, static_cast<uint32_t>(std::strlen(html)),
                ATHENA_SOURCE_KIND_HTML, ATHENA_RESOURCE_MODE_METADATA);
            if (status == ATHENA_STATUS_SUCCESS)
                status = add_input(session, "shared.css", css, static_cast<uint32_t>(std::strlen(css)),
                    ATHENA_SOURCE_KIND_CSS, ATHENA_RESOURCE_MODE_METADATA);
            if (status == ATHENA_STATUS_SUCCESS)
                status = add_input(session, "logo.bin", logo, 4u, ATHENA_SOURCE_KIND_RESOURCE,
                    ATHENA_RESOURCE_MODE_EMBEDDED);
        }
        if (status != ATHENA_STATUS_SUCCESS) return status;
        if (first)
        {
            status = add_input(session, "pixel.rgba", pixel, 4u, ATHENA_SOURCE_KIND_RESOURCE,
                ATHENA_RESOURCE_MODE_EXTERNAL_BAKED);
            if (status == ATHENA_STATUS_SUCCESS)
                status = add_input(session, "external.bin", 0, 0u, ATHENA_SOURCE_KIND_RESOURCE,
                    ATHENA_RESOURCE_MODE_EXTERNAL_RUNTIME, 16u);
            if (status == ATHENA_STATUS_SUCCESS)
                status = add_dependency(session, "a-first.html", "pixel.rgba",
                    ATHENA_RESOURCE_DEPENDENCY_USES | ATHENA_RESOURCE_DEPENDENCY_PREFETCH);
        }
        if (status == ATHENA_STATUS_SUCCESS)
            status = add_dependency(session, name, "shared.css", ATHENA_RESOURCE_DEPENDENCY_USES);
        return status;
    }

    athena_status_t compile_multi(athena_source_session_t& session,
        const athena_source_compile_config_t& config, output_storage& output, bool reverse)
    {
        athena_status_t status = athena_source_compile_init(&session, &config);
        if (status != ATHENA_STATUS_SUCCESS) return status;
        char first_html[] = "<html><head><title>A &amp; B</title></head><body>"
            "<a href=\"z-last.html\">Go</a><div id=\"shared\"></div>"
            "<img src=\"pixel.rgba\"></body></html>";
        char second_html[] = "<html><head><title>Second</title></head><body>"
            "<a href=\"a-first.html\">Back</a><div id=\"shared\"></div></body></html>";
        char css[] = "#shared { display: block; width: 1px; height: 1px; background: #010203; }";
        unsigned char pixel[] = {1u, 2u, 3u, 4u};
        unsigned char logo[] = {1u, 2u, 3u, 4u};
        status = populate_document(session, !reverse, reverse, reverse ? second_html : first_html,
            css, pixel, logo);
        if (status == ATHENA_STATUS_SUCCESS)
            status = populate_document(session, reverse, reverse, reverse ? first_html : second_html,
                css, pixel, logo);
        if (status == ATHENA_STATUS_SUCCESS)
            status = athena_source_compile_set_default(&session,
                athena_text_view_from_z("a-first.html"));
        if (status != ATHENA_STATUS_SUCCESS) return status;
        std::memset(first_html, 0xCD, sizeof(first_html));
        std::memset(second_html, 0xCD, sizeof(second_html));
        std::memset(css, 0xCD, sizeof(css));
        std::memset(pixel, 0xCD, sizeof(pixel));
        std::memset(logo, 0xCD, sizeof(logo));
        return athena_source_compile_finish(&session, &output.value);
    }

    athena_status_t open_package(const output_storage& output, athena_package_t& package)
    {
        std::memset(&package, 0, sizeof(package));
        std::memcpy(&package.header, output.package.data, sizeof(package.header));
        package.payload = output.package.data + ATHENA_BINARY_HEADER_SIZE;
        package.payload_size = package.header.payload_size;
        return athena_package_directory_validate(&package.header, package.payload,
            package.payload_size);
    }

    bool find_resource(const athena_package_t& package, const char* path,
        athena_resource_record_t& resource)
    {
        athena_package_section_t strings_section;
        athena_package_section_t manifest_section;
        athena_package_section_t resources_section;
        athena_package_section_view_t strings;
        athena_package_section_view_t manifest;
        athena_package_section_view_t resources;
        if (!athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_SOURCE_STRINGS, &strings_section) ||
            !athena_package_section_find(&package.header, package.payload,
                ATHENA_PACKAGE_SECTION_SOURCE_MANIFEST, &manifest_section) ||
            !athena_package_section_find(&package.header, package.payload,
                ATHENA_PACKAGE_SECTION_RESOURCES, &resources_section) ||
            athena_package_section_view(&package.header, package.payload, &strings_section,
                &strings) != ATHENA_STATUS_SUCCESS ||
            athena_package_section_view(&package.header, package.payload, &manifest_section,
                &manifest) != ATHENA_STATUS_SUCCESS ||
            athena_package_section_view(&package.header, package.payload, &resources_section,
                &resources) != ATHENA_STATUS_SUCCESS) return false;
        const uint32_t path_size = static_cast<uint32_t>(std::strlen(path));
        for (uint16_t index = 0u; index < resources.count; ++index)
        {
            athena_resource_record_t candidate;
            athena_source_record_t source;
            if (!athena_resource_find(&package, index, &candidate) ||
                candidate.source_index >= manifest.count) return false;
            std::memcpy(&source, manifest.data + candidate.source_index * sizeof(source),
                sizeof(source));
            if (source.path_size == path_size && source.path_offset <= strings.size &&
                path_size <= strings.size - source.path_offset &&
                std::memcmp(strings.data + source.path_offset, path, path_size) == 0)
            {
                resource = candidate;
                return true;
            }
        }
        return false;
    }

    bool source_record(const athena_package_t& package, uint16_t index,
        athena_source_record_t& record)
    {
        athena_package_section_t section;
        athena_package_section_view_t view;
        if (!athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_SOURCE_MANIFEST, &section) || index >= section.count ||
            athena_package_section_view(&package.header, package.payload, &section, &view) !=
                ATHENA_STATUS_SUCCESS) return false;
        std::memcpy(&record, view.data + index * sizeof(record), sizeof(record));
        return true;
    }

    size_t read_external(void* user, const athena_resource_record_t*, athena_text_view_t,
        uint32_t offset, void* destination, uint32_t bytes)
    {
        uint16_t& calls = *static_cast<uint16_t*>(user);
        if (offset > 16u || bytes > 16u - offset) return 0u;
        ++calls;
        for (uint32_t index = 0u; index < bytes; ++index)
            static_cast<uint8_t*>(destination)[index] = static_cast<uint8_t>(0xA0u + offset + index);
        return bytes;
    }

    int verify_multi(const output_storage& output)
    {
        athena_package_t package;
        FROM_MEMORY_CPP_CHECK(open_package(output, package) == ATHENA_STATUS_SUCCESS);
        FROM_MEMORY_CPP_CHECK(package.header.document_count == 2u &&
            package.header.default_document_id == 0u &&
            (package.header.package_flags & ATHENA_PACKAGE_HAS_RUNTIME_SOURCES) != 0u);
        athena_document_record_t first;
        athena_document_record_t second;
        FROM_MEMORY_CPP_CHECK(athena_package_document_find(&package, 0u, &first) &&
            athena_package_document_find(&package, 1u, &second));
        FROM_MEMORY_CPP_CHECK(first.source_count == 5u && first.style_count == 1u &&
            first.resource_count == 3u && second.source_count == 3u &&
            second.style_count == 1u && second.resource_count == 1u);
        FROM_MEMORY_CPP_CHECK((first.flags & ATHENA_DOCUMENT_FLAG_DEFAULT) != 0u &&
            (second.flags & ATHENA_DOCUMENT_FLAG_DEFAULT) == 0u &&
            (first.flags & (ATHENA_DOCUMENT_FLAG_SHARED_STYLES |
                ATHENA_DOCUMENT_FLAG_SHARED_RESOURCES)) ==
                (ATHENA_DOCUMENT_FLAG_SHARED_STYLES | ATHENA_DOCUMENT_FLAG_SHARED_RESOURCES) &&
            (second.flags & (ATHENA_DOCUMENT_FLAG_SHARED_STYLES |
                ATHENA_DOCUMENT_FLAG_SHARED_RESOURCES)) ==
                (ATHENA_DOCUMENT_FLAG_SHARED_STYLES | ATHENA_DOCUMENT_FLAG_SHARED_RESOURCES));
        athena_document_reference_t reference;
        FROM_MEMORY_CPP_CHECK(athena_package_document_navigate(&package, 0u, 1u, &reference) &&
            athena_package_document_navigate(&package, 1u, 0u, &reference));
        athena_semantic_image_t semantic;
        const athena_status_t semantic_status = athena_semantic_open(&package, &semantic);
        FROM_MEMORY_CPP_CHECK(semantic_status == ATHENA_STATUS_SUCCESS);
        uint16_t first_root = ATHENA_INVALID_ID16;
        uint16_t second_root = ATHENA_INVALID_ID16;
        FROM_MEMORY_CPP_CHECK(athena_dom_document_root(&semantic, 0u, &first_root) &&
            athena_dom_document_root(&semantic, 1u, &second_root) && first_root != second_root);

        athena_resource_record_t resource;
        FROM_MEMORY_CPP_CHECK(find_resource(package, "a-first.html", resource));
        athena_source_record_t source;
        FROM_MEMORY_CPP_CHECK(source_record(package, resource.source_index, source) &&
            source.path_offset == first.name_offset && resource.dependency_count == 2u &&
            (resource.flags & ATHENA_RESOURCE_FLAG_PREFETCH) != 0u);
        athena_package_section_view_t dependencies;
        FROM_MEMORY_CPP_CHECK(athena_resource_dependencies(&package, &resource, &dependencies) ==
            ATHENA_STATUS_SUCCESS && dependencies.count == 2u);
        FROM_MEMORY_CPP_CHECK(find_resource(package, "shared.css", resource) &&
            source_record(package, resource.source_index, source) &&
            (source.flags & ATHENA_SOURCE_FLAG_SHARED) != 0u);
        FROM_MEMORY_CPP_CHECK(find_resource(package, "pixel.rgba", resource) &&
            resource.mode == ATHENA_RESOURCE_MODE_EXTERNAL_BAKED && resource.data_offset == 16u &&
            resource.data_size == 4u && resource.dependency_count == 0u);
        const athena_resource_file_header_t* resources =
            reinterpret_cast<const athena_resource_file_header_t*>(output.resources.data);
        FROM_MEMORY_CPP_CHECK(output.value.resource_size == 20u &&
            resources->magic[0] == static_cast<uint8_t>('A') &&
            resources->magic[1] == static_cast<uint8_t>('T') &&
            resources->magic[2] == static_cast<uint8_t>('H') &&
            resources->magic[3] == static_cast<uint8_t>('R') &&
            resources->resource_count == 1u && resources->payload_size == 4u &&
            output.resources.data[16] == 1u && output.resources.data[19] == 4u);
        FROM_MEMORY_CPP_CHECK(find_resource(package, "logo.bin", resource));
        athena_resource_data_view_t data;
        FROM_MEMORY_CPP_CHECK(athena_resource_data(&package, &resource, &data) ==
            ATHENA_STATUS_SUCCESS && data.size == 4u && data.data[0] == 1u && data.data[3] == 4u);
        FROM_MEMORY_CPP_CHECK(find_resource(package, "external.bin", resource) &&
            resource.mode == ATHENA_RESOURCE_MODE_EXTERNAL_RUNTIME && resource.data_size == 16u);
        uint8_t external[4] = {};
        uint16_t read_calls = 0u;
        FROM_MEMORY_CPP_CHECK(athena_resource_read(&package, &resource, 4u, external, 4u,
            read_external, &read_calls) == ATHENA_STATUS_SUCCESS && read_calls == 1u &&
            external[0] == 0xA4u && external[3] == 0xA7u);
        return 0;
    }

    struct sidecar_io
    {
        const uint8_t* bytes;
        uint32_t size;
        uint16_t reads;
    };

    athena_status_t read_sidecar(void* user, uint16_t, uint32_t offset,
        void* destination, uint32_t bytes)
    {
        sidecar_io& io = *static_cast<sidecar_io*>(user);
        if (offset > io.size || bytes > io.size - offset) return ATHENA_STATUS_IO_ERROR;
        ++io.reads;
        std::memcpy(destination, io.bytes + offset, bytes);
        return ATHENA_STATUS_SUCCESS;
    }

    athena_status_t acquire(athena_semantic_stream_t& stream, uint16_t section,
        uint16_t record, athena_semantic_stream_view_t& view)
    {
        for (uint16_t attempt = 0u; attempt < 32u; ++attempt)
        {
            const athena_status_t status = athena_semantic_stream_acquire(&stream,
                section, record, 1u, &view);
            if (status != ATHENA_STATUS_PENDING) return status;
            uint16_t completed = 0u;
            const athena_status_t pump = athena_semantic_stream_pump_io(&stream, 8u, &completed);
            if (pump != ATHENA_STATUS_SUCCESS) return pump;
        }
        return ATHENA_STATUS_BUSY;
    }

    bool pump(athena_semantic_stream_t& stream)
    {
        uint16_t completed = 0u;
        return athena_semantic_stream_pump_io(&stream, 8u, &completed) == ATHENA_STATUS_SUCCESS;
    }

    int verify_huge_stream(athena_test_render_buffer_t& memory, output_storage& output)
    {
        constexpr uint32_t text_size = 65400u;
        const char prefix[] = "<html><body><div>";
        const char suffix[] = "</div></body></html>";
        constexpr uint32_t html_size = text_size + (sizeof(prefix) - 1u) + (sizeof(suffix) - 1u);
        char css[] = "body { background-image: url(\"0123456789abcdef0123456789abcdef"
            "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"
            "0123456789abcdef0123456789abcdef\"); }";
        std::vector<char> html(html_size, 'x');
        std::memcpy(html.data(), prefix, sizeof(prefix) - 1u);
        std::memcpy(html.data() + html_size - (sizeof(suffix) - 1u), suffix, sizeof(suffix) - 1u);
        athena_source_session_t session = {};
        athena_source_compile_config_t config = athena_source_compile_config_create();
        config.memory = memory.data;
        config.memory_size = 4u * 1024u * 1024u;
        config.flags = ATHENA_SOURCE_COMPILE_SEMANTIC | ATHENA_SOURCE_COMPILE_STREAM;
        FROM_MEMORY_CPP_CHECK(athena_source_compile_init(&session, &config) == ATHENA_STATUS_SUCCESS);
        FROM_MEMORY_CPP_CHECK(add_input(session, "huge.html", html.data(), html_size,
            ATHENA_SOURCE_KIND_HTML, ATHENA_RESOURCE_MODE_METADATA) == ATHENA_STATUS_SUCCESS);
        FROM_MEMORY_CPP_CHECK(add_input(session, "site.css", css,
            static_cast<uint32_t>(std::strlen(css)), ATHENA_SOURCE_KIND_CSS,
            ATHENA_RESOURCE_MODE_METADATA) == ATHENA_STATUS_SUCCESS);
        std::memset(html.data(), 0xCD, html.size());
        std::memset(css, 0xCD, sizeof(css));
        const athena_status_t status = athena_source_compile_finish(&session, &output.value);
        if (status != ATHENA_STATUS_SUCCESS)
            std::fprintf(stderr, "huge compile: %s, package=%u chunks=%u sections=%u\n",
                athena_status_string(status), static_cast<unsigned int>(output.value.package_size),
                static_cast<unsigned int>(output.value.chunk_size),
                static_cast<unsigned int>(session.stats.section_count));
        FROM_MEMORY_CPP_CHECK(status == ATHENA_STATUS_SUCCESS);
        FROM_MEMORY_CPP_CHECK(output.value.package_size < 16384u &&
            output.value.chunk_size > html_size);
        athena_source_compile_release(&session);

        athena_test_render_io_t package_io = {};
        package_io.bytes = output.package.data;
        package_io.size = output.value.package_size;
        athena_package_reader_t reader = {};
        reader.memory = output.package.data + ATHENA_BINARY_HEADER_SIZE;
        reader.memory_size = output.value.package_size - ATHENA_BINARY_HEADER_SIZE;
        reader.read_callback = athena_test_render_read;
        reader.user_data = &package_io;
        reader.runtime_flags = ATHENA_PACKAGE_RUNTIME_READ;
        athena_package_t package;
        FROM_MEMORY_CPP_CHECK(athena_package_load(&reader, &package) == ATHENA_STATUS_SUCCESS &&
            package.read_calls == 2u && package_io.read_calls == 2u);
        athena_semantic_stream_config_t stream_config = athena_semantic_stream_config_create();
        uint32_t layout_bytes = 0u;
        uint16_t alignment = 0u;
        FROM_MEMORY_CPP_CHECK(athena_semantic_stream_layout(&stream_config, &layout_bytes,
            &alignment) == ATHENA_STATUS_SUCCESS && layout_bytes <= 65536u);
        ATHENA_ALIGNAS(16) uint8_t stream_memory[65536];
        sidecar_io io = {output.chunks.data, output.value.chunk_size, 0u};
        athena_semantic_stream_t stream;
        const athena_status_t open_status = athena_semantic_stream_open(&package,
            reinterpret_cast<const athena_chunk_file_header_t*>(output.chunks.data),
            output.value.chunk_size, stream_memory, layout_bytes, &stream_config,
            read_sidecar, &io, &stream);
        if (open_status != ATHENA_STATUS_SUCCESS)
            std::fprintf(stderr, "huge stream open: %s\n", athena_status_string(open_status));
        FROM_MEMORY_CPP_CHECK(open_status == ATHENA_STATUS_SUCCESS);
        athena_package_section_t table;
        FROM_MEMORY_CPP_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_STRING_TABLE, &table));
        athena_interned_string_t huge = {};
        bool found = false;
        for (uint16_t index = 0u; index < table.count; ++index)
        {
            athena_semantic_stream_view_t view;
            FROM_MEMORY_CPP_CHECK(acquire(stream, ATHENA_PACKAGE_SECTION_STRING_TABLE,
                index, view) == ATHENA_STATUS_SUCCESS);
            athena_interned_string_t record;
            FROM_MEMORY_CPP_CHECK(view.first_record <= index &&
                index < view.first_record + view.record_count);
            std::memcpy(&record, view.data + (index - view.first_record) * sizeof(record),
                sizeof(record));
            if (record.size > 1024u)
            {
                huge = record;
                found = true;
            }
            FROM_MEMORY_CPP_CHECK(athena_semantic_stream_release_view(&stream, &view) ==
                ATHENA_STATUS_SUCCESS);
        }
        athena_package_section_t strings;
        FROM_MEMORY_CPP_CHECK(athena_package_section_find(&package.header, package.payload,
            ATHENA_PACKAGE_SECTION_STRINGS, &strings));
        FROM_MEMORY_CPP_CHECK(found && huge.size == text_size && strings.size > 65535u);
        athena_semantic_stream_stats_t stats = {};
        for (uint16_t pass = 0u; pass < 8u; ++pass)
        {
            athena_semantic_stream_range_t range;
            FROM_MEMORY_CPP_CHECK(athena_semantic_stream_range_start(&stream,
                ATHENA_PACKAGE_SECTION_STRINGS, huge.offset, huge.size, 1u, 0u, &range) ==
                ATHENA_STATUS_SUCCESS);
            uint32_t received = 0u;
            athena_status_t range_status = ATHENA_STATUS_SUCCESS;
            while (range_status == ATHENA_STATUS_SUCCESS || range_status == ATHENA_STATUS_PENDING)
            {
                athena_semantic_stream_view_t view;
                range_status = athena_semantic_stream_range_next(&stream, &range, &view);
                if (range_status == ATHENA_STATUS_PENDING)
                {
                    FROM_MEMORY_CPP_CHECK(pump(stream));
                    continue;
                }
                if (range_status != ATHENA_STATUS_SUCCESS) break;
                FROM_MEMORY_CPP_CHECK(view.bytes != 0u && view.bytes <= huge.size - received);
                for (uint16_t index = 0u; index < view.bytes; ++index)
                    FROM_MEMORY_CPP_CHECK(view.data[index] == static_cast<uint8_t>('x'));
                received += view.bytes;
                FROM_MEMORY_CPP_CHECK(athena_semantic_stream_release_view(&stream, &view) ==
                    ATHENA_STATUS_SUCCESS);
            }
            FROM_MEMORY_CPP_CHECK(range_status == ATHENA_STATUS_END_OF_STREAM &&
                received == huge.size);
            FROM_MEMORY_CPP_CHECK(athena_semantic_stream_get_stats(&stream, &stats) ==
                ATHENA_STATUS_SUCCESS && stats.resident_chunks <= stream_config.slot_count &&
                stats.leased_chunks == 0u);
        }
        FROM_MEMORY_CPP_CHECK(stats.evictions != 0u && stats.hits != 0u && stats.misses != 0u);
        athena_semantic_stream_release(&stream);
        std::printf("from-memory stream: text=%u bytes, pool=%u bytes, evictions=%u, memory=%u\n",
            static_cast<unsigned int>(huge.size),
            static_cast<unsigned int>(huge.offset + huge.size),
            static_cast<unsigned int>(stats.evictions), static_cast<unsigned int>(layout_bytes));
        return 0;
    }

    struct growth_state
    {
        uint32_t allocations;
        uint32_t deallocations;
    };

    void* grow_allocate(void* user, uint32_t bytes, uint16_t alignment)
    {
        growth_state& state = *static_cast<growth_state*>(user);
        const size_t total = static_cast<size_t>(bytes) + alignment + sizeof(void*);
        void* allocation = std::malloc(total);
        if (allocation == 0) return 0;
        uintptr_t address = reinterpret_cast<uintptr_t>(allocation) + sizeof(void*);
        address = (address + alignment - 1u) & ~static_cast<uintptr_t>(alignment - 1u);
        reinterpret_cast<void**>(address)[-1] = allocation;
        ++state.allocations;
        return reinterpret_cast<void*>(address);
    }

    void grow_deallocate(void* user, void* pointer, uint32_t, uint16_t)
    {
        growth_state& state = *static_cast<growth_state*>(user);
        if (pointer != 0)
        {
            ++state.deallocations;
            std::free(reinterpret_cast<void**>(pointer)[-1]);
        }
    }
}

int main()
{
#if defined(__cpp_char8_t) && (__cpp_char8_t >= 201811L)
    static_assert(ATHENA_HAS_CHAR8_T == 1, "C++20 char8_t adapter must be enabled");
    static_assert(std::is_same<decltype(u8"Athena"), const char8_t(&)[7]>::value,
        "C++20 UTF-8 literal type changed");
    FROM_MEMORY_CPP_CHECK(athena::make_literal(u8"Athena").size == 6u);
#endif
    output_storage first_output;
    output_storage second_output;
    FROM_MEMORY_CPP_CHECK(first_output.initialize() && second_output.initialize());
    athena_test_render_buffer_t first_memory = {0, 0};
    athena_test_render_buffer_t second_memory = {0, 0};
    FROM_MEMORY_CPP_CHECK(athena_test_render_allocate(&first_memory, 4u * 1024u * 1024u, 64u) &&
        athena_test_render_allocate(&second_memory, 4u * 1024u * 1024u, 64u));
    athena_source_compile_config_t first_config = athena_source_compile_config_create();
    athena_source_compile_config_t second_config = first_config;
    first_config.document_count = 2u;
    second_config.document_count = 2u;
    first_config.memory = first_memory.data;
    first_config.memory_size = 4u * 1024u * 1024u;
    second_config.memory = second_memory.data;
    second_config.memory_size = 4u * 1024u * 1024u;
    first_config.flags = static_cast<uint16_t>(first_config.flags |
        ATHENA_SOURCE_COMPILE_DEBUG_SOURCES | ATHENA_SOURCE_COMPILE_RUNTIME_SOURCES);
    second_config.flags = first_config.flags;
    athena_source_session_t first_session = {};
    athena_source_session_t second_session = {};
    FROM_MEMORY_CPP_CHECK(compile_multi(first_session, first_config, first_output, false) ==
        ATHENA_STATUS_SUCCESS);
    FROM_MEMORY_CPP_CHECK(compile_multi(second_session, second_config, second_output, true) ==
        ATHENA_STATUS_SUCCESS);
    if (first_output.value.package_size != second_output.value.package_size ||
        std::memcmp(first_output.package.data, second_output.package.data,
            first_output.value.package_size) != 0)
    {
        std::fprintf(stderr, "package outputs: %u/%u\n",
            static_cast<unsigned int>(first_output.value.package_size),
            static_cast<unsigned int>(second_output.value.package_size));
        const uint32_t count = first_output.value.package_size < second_output.value.package_size ?
            first_output.value.package_size : second_output.value.package_size;
        for (uint32_t index = 0u; index < count; ++index)
            if (first_output.package.data[index] != second_output.package.data[index])
            {
                std::fprintf(stderr, "package mismatch at %u: %u/%u\n", index,
                    first_output.package.data[index], second_output.package.data[index]);
                break;
            }
    }
    if (first_output.value.resource_size != second_output.value.resource_size ||
        std::memcmp(first_output.resources.data, second_output.resources.data,
            first_output.value.resource_size) != 0)
        std::fprintf(stderr, "resource outputs: %u/%u, first=%u,%u,%u,%u second=%u,%u,%u,%u\n",
            static_cast<unsigned int>(first_output.value.resource_size),
            static_cast<unsigned int>(second_output.value.resource_size),
            first_output.resources.data[16], first_output.resources.data[17],
            first_output.resources.data[18], first_output.resources.data[19],
            second_output.resources.data[16], second_output.resources.data[17],
            second_output.resources.data[18], second_output.resources.data[19]);
    FROM_MEMORY_CPP_CHECK(first_output.value.package_size == second_output.value.package_size &&
        std::memcmp(first_output.package.data, second_output.package.data,
            first_output.value.package_size) == 0 &&
        first_output.value.resource_size == second_output.value.resource_size &&
        std::memcmp(first_output.resources.data, second_output.resources.data,
            first_output.value.resource_size) == 0);
    FROM_MEMORY_CPP_CHECK(verify_multi(first_output) == 0);
    FROM_MEMORY_CPP_CHECK(athena_source_compile_finish(&first_session, &first_output.value) ==
        ATHENA_STATUS_INVALID_STATE);
    athena_source_compile_release(&first_session);
    athena_source_compile_release(&second_session);
    FROM_MEMORY_CPP_CHECK(compile_multi(second_session, second_config, second_output, false) ==
        ATHENA_STATUS_SUCCESS);
    FROM_MEMORY_CPP_CHECK(first_output.value.package_size == second_output.value.package_size &&
        std::memcmp(first_output.package.data, second_output.package.data,
            first_output.value.package_size) == 0);
    athena_source_compile_release(&second_session);

    const athena_feature_set_t compiled_features = athena_get_compiled_features();
    const bool reallocation_compiled = athena_feature_set_contains(&compiled_features,
        ATHENA_FEATURE_REALLOCATION) != 0u;
    growth_state growth = {};
    athena_source_compile_config_t growth_config = first_config;
    growth_config.memory_size = 32768u;
    growth_config.flags = static_cast<uint16_t>(growth_config.flags |
        ATHENA_SOURCE_COMPILE_REALLOCATION);
    growth_config.allocate = grow_allocate;
    growth_config.deallocate = grow_deallocate;
    growth_config.user_data = &growth;
    const athena_status_t growth_status = compile_multi(second_session, growth_config,
        second_output, false);
    if (reallocation_compiled)
        FROM_MEMORY_CPP_CHECK(growth_status == ATHENA_STATUS_SUCCESS && growth.allocations != 0u);
    else
        FROM_MEMORY_CPP_CHECK(growth_status == ATHENA_STATUS_NOT_COMPILED && growth.allocations == 0u);
    athena_source_compile_release(&second_session);
    FROM_MEMORY_CPP_CHECK(growth.allocations == growth.deallocations);
    FROM_MEMORY_CPP_CHECK(first_output.value.package_size == second_output.value.package_size &&
        std::memcmp(first_output.package.data, second_output.package.data,
            first_output.value.package_size) == 0);

    FROM_MEMORY_CPP_CHECK(verify_huge_stream(second_memory, second_output) == 0);
    athena_test_render_free(&first_memory);
    athena_test_render_free(&second_memory);
    std::printf("from-memory C++20: independent/reordered sessions, shared resources, "
        "external I/O, bounded streaming, growth callbacks: success\n");
    return 0;
}
