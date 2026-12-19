#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#define ATHENA_REALLOCATION_ENABLED 1
#define ATHENA_PACKAGE_LOADER_ENABLED 1
#define ATHENA_BAKER_ENABLED 1
#include "athena.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace
{
    const uint16_t max_sources = 256u;
    const uint32_t max_blob_bytes = 65535u * 65535u;

    void free_block(athena::memory_resource& memory, void* data, uint32_t bytes,
        uint16_t alignment) ATHENA_NOEXCEPT
    {
        if (data != 0)
        {
            memory.deallocate(data, bytes, alignment);
        }
    }

    char* copy_text(athena::memory_resource& memory, const char* text,
        uint16_t size) ATHENA_NOEXCEPT
    {
        char* result = static_cast<char*>(
            memory.allocate((uint32_t)size + 1u, 1u));
        if (result != 0)
        {
            memcpy(result, text, size);
            result[size] = '\0';
        }
        return result;
    }

    char* trim(char* text) ATHENA_NOEXCEPT
    {
        while ((*text == ' ') || (*text == '\t'))
        {
            ++text;
        }
        char* end = text + strlen(text);
        while ((end != text) &&
               ((end[-1] == ' ') || (end[-1] == '\t') ||
                (end[-1] == '\r') || (end[-1] == '\n')))
        {
            --end;
        }
        *end = '\0';
        return text;
    }

    char* next_token(char*& text) ATHENA_NOEXCEPT
    {
        char* token = text;
        while ((*text != '\0') && (*text != ' ') && (*text != '\t'))
        {
            ++text;
        }
        if (*text != '\0')
        {
            *text = '\0';
            ++text;
            text = trim(text);
        }
        return token;
    }

    athena_status_t normalize_path(athena::memory_resource& memory,
        const char* input, char** output, uint16_t* output_size) ATHENA_NOEXCEPT
    {
        if ((input == 0) || (output == 0) || (output_size == 0))
        {
            return ATHENA_STATUS_INVALID_ARGUMENT;
        }
        *output = 0;
        *output_size = 0u;
        const size_t input_size = strlen(input);
        if ((input_size == 0u) || (input_size > 65535u) || (input[0] == '/') ||
            (input[0] == '\\') ||
            ((input_size >= 2u) && (input[1] == ':')))
        {
            return ATHENA_STATUS_INVALID_ARGUMENT;
        }
        char* normalized = static_cast<char*>(
            memory.allocate((uint32_t)input_size + 1u, 1u));
        if (normalized == 0)
        {
            return ATHENA_STATUS_OUT_OF_MEMORY;
        }
        uint32_t source = 0u;
        uint16_t target = 0u;
        while (source < input_size)
        {
            while ((source < input_size) &&
                   ((input[source] == '/') || (input[source] == '\\')))
            {
                ++source;
            }
            const uint32_t begin = source;
            while ((source < input_size) && (input[source] != '/') &&
                   (input[source] != '\\'))
            {
                const uint8_t value = (uint8_t)input[source];
                if (value < 0x20u)
                {
                    free_block(memory, normalized, (uint32_t)input_size + 1u, 1u);
                    return ATHENA_STATUS_INVALID_ARGUMENT;
                }
                ++source;
            }
            const uint32_t length = source - begin;
            if (length == 0u)
            {
                continue;
            }
            if ((length == 1u) && (input[begin] == '.'))
            {
                continue;
            }
            if ((length == 2u) && (input[begin] == '.') &&
                (input[begin + 1u] == '.'))
            {
                free_block(memory, normalized, (uint32_t)input_size + 1u, 1u);
                return ATHENA_STATUS_INVALID_ARGUMENT;
            }
            if ((target != 0u) && (target < input_size))
            {
                normalized[target++] = '/';
            }
            for (uint32_t index = 0u; index < length; ++index)
            {
                normalized[target++] = input[begin + index];
            }
        }
        normalized[target] = '\0';
        const athena_text_view_t path = athena_text_view_make(normalized, target);
        if ((target == 0u) || !athena_text_view_is_valid_utf8(path))
        {
            free_block(memory, normalized, (uint32_t)input_size + 1u, 1u);
            return ATHENA_STATUS_INVALID_ARGUMENT;
        }
        char* result = copy_text(memory, normalized, target);
        free_block(memory, normalized, (uint32_t)input_size + 1u, 1u);
        if (result == 0)
        {
            return ATHENA_STATUS_OUT_OF_MEMORY;
        }
        *output = result;
        *output_size = target;
        return ATHENA_STATUS_SUCCESS;
    }

    athena_status_t read_source(athena::memory_resource& memory,
        const char* path, uint8_t** data, uint32_t* size) ATHENA_NOEXCEPT
    {
        *data = 0;
        *size = 0u;
        FILE* file = fopen(path, "rb");
        if (file == 0)
        {
            return ATHENA_STATUS_IO_ERROR;
        }
        athena_status_t status = ATHENA_STATUS_SUCCESS;
        if (fseek(file, 0, SEEK_END) != 0)
        {
            status = ATHENA_STATUS_IO_ERROR;
        }
        const long end = status == ATHENA_STATUS_SUCCESS ? ftell(file) : -1L;
        if ((status == ATHENA_STATUS_SUCCESS) &&
            ((end < 0L) || ((unsigned long)end > 0xFFFFFFFFUL) ||
             (fseek(file, 0, SEEK_SET) != 0)))
        {
            status = ATHENA_STATUS_IO_ERROR;
        }
        if (status == ATHENA_STATUS_SUCCESS)
        {
            *size = (uint32_t)(unsigned long)end;
            if (*size != 0u)
            {
                *data = static_cast<uint8_t*>(memory.allocate(*size, 1u));
                if (*data == 0)
                {
                    status = ATHENA_STATUS_OUT_OF_MEMORY;
                }
                else if (fread(*data, 1u, *size, file) != *size)
                {
                    status = ATHENA_STATUS_IO_ERROR;
                }
            }
        }
        if (fclose(file) != 0)
        {
            status = ATHENA_STATUS_IO_ERROR;
        }
        if (status != ATHENA_STATUS_SUCCESS)
        {
            free_block(memory, *data, *size, 1u);
            *data = 0;
            *size = 0u;
        }
        return status;
    }

    athena_status_t html_profile(const char* name, uint16_t* profile)
        ATHENA_NOEXCEPT
    {
        struct entry
        {
            const char* name;
            uint16_t profile;
        };
        const entry entries[] = {
            {"html1.0", ATHENA_HTML_PROFILE_HTML_1_0},
            {"html2.0", ATHENA_HTML_PROFILE_HTML_2_0},
            {"html3.2", ATHENA_HTML_PROFILE_HTML_3_2},
            {"html4.01", ATHENA_HTML_PROFILE_HTML_4_01},
            {"xhtml1.0", ATHENA_HTML_PROFILE_XHTML_1_0},
            {"xhtml1.1", ATHENA_HTML_PROFILE_XHTML_1_1},
            {"html5.0", ATHENA_HTML_PROFILE_HTML_5_0},
            {"html5.1", ATHENA_HTML_PROFILE_HTML_5_1},
            {"html5.2", ATHENA_HTML_PROFILE_HTML_5_2},
            {"html5.3", ATHENA_HTML_PROFILE_HTML_5_3},
            {"rml", ATHENA_HTML_PROFILE_RML}};
        for (uint16_t index = 0u; index < sizeof(entries) / sizeof(entries[0]);
             ++index)
        {
            if (strcmp(name, entries[index].name) == 0)
            {
                *profile = entries[index].profile;
                return ATHENA_STATUS_SUCCESS;
            }
        }
        return ATHENA_STATUS_UNSUPPORTED_FEATURE;
    }

    athena_status_t css_profile(const char* name, uint16_t* profile)
        ATHENA_NOEXCEPT
    {
        if (strcmp(name, "css1") == 0)
        {
            *profile = ATHENA_CSS_PROFILE_LEVEL_1;
        }
        else if (strcmp(name, "css2") == 0)
        {
            *profile = ATHENA_CSS_PROFILE_LEVEL_2;
        }
        else if (strcmp(name, "css2.1") == 0)
        {
            *profile = ATHENA_CSS_PROFILE_LEVEL_2_1;
        }
        else if (strcmp(name, "css3") == 0)
        {
            *profile = ATHENA_CSS_PROFILE_LEVEL_3_MANIFEST;
        }
        else if (strcmp(name, "rcss") == 0)
        {
            *profile = ATHENA_CSS_PROFILE_RCSS;
        }
        else
        {
            return ATHENA_STATUS_UNSUPPORTED_FEATURE;
        }
        return ATHENA_STATUS_SUCCESS;
    }

    uint16_t source_kind(const char* name) ATHENA_NOEXCEPT
    {
        if (strcmp(name, "html") == 0)
        {
            return ATHENA_SOURCE_KIND_HTML;
        }
        if (strcmp(name, "css") == 0)
        {
            return ATHENA_SOURCE_KIND_CSS;
        }
        if (strcmp(name, "resource") == 0)
        {
            return ATHENA_SOURCE_KIND_RESOURCE;
        }
        if (strcmp(name, "rml") == 0)
        {
            return ATHENA_SOURCE_KIND_RML;
        }
        if (strcmp(name, "rcss") == 0)
        {
            return ATHENA_SOURCE_KIND_RCSS;
        }
        return 0u;
    }

    int compare_paths(const char* left, const char* right) ATHENA_NOEXCEPT
    {
        uint32_t index = 0u;
        for (;; ++index)
        {
            const uint8_t a = (uint8_t)left[index];
            const uint8_t b = (uint8_t)right[index];
            if (a != b)
            {
                return a < b ? -1 : 1;
            }
            if (a == 0u)
            {
                return 0;
            }
        }
    }

    struct source_file
    {
        char* logical_path;
        char* file_path;
        uint8_t* bytes;
        uint32_t byte_size;
        uint32_t content_id;
        uint16_t path_size;
        uint16_t kind;
    };

    class source_collection
    {
    public:
        explicit source_collection(athena::memory_resource& memory)
            ATHENA_NOEXCEPT : items(memory), memory_(&memory)
        {
            ready_ = (items.enable_growth(1u) == ATHENA_STATUS_SUCCESS) &&
                (items.reserve(max_sources) == ATHENA_STATUS_SUCCESS);
        }

        ~source_collection() ATHENA_NOEXCEPT
        {
            for (uint16_t index = 0u; index < items.size(); ++index)
            {
                release(items[index]);
            }
        }

        athena_status_t add(const char* logical, const char* root,
            uint32_t root_size, uint16_t kind) ATHENA_NOEXCEPT
        {
            if (!ready_)
            {
                return ATHENA_STATUS_OUT_OF_MEMORY;
            }
            source_file file;
            memset(&file, 0, sizeof(file));
            file.kind = kind;
            athena_status_t status = normalize_path(
                *memory_, logical, &file.logical_path, &file.path_size);
            if (status != ATHENA_STATUS_SUCCESS)
            {
                return status;
            }
            for (uint16_t index = 0u; index < items.size(); ++index)
            {
                if (strcmp(items[index].logical_path, file.logical_path) == 0)
                {
                    release(file);
                    return ATHENA_STATUS_INVALID_ARGUMENT;
                }
            }
            if (items.size() == max_sources)
            {
                release(file);
                return ATHENA_STATUS_OUT_OF_MEMORY;
            }
            const bool separator = (root_size != 0u) &&
                (root[root_size - 1u] != '/') && (root[root_size - 1u] != '\\');
            const uint32_t file_path_size = root_size + (separator ? 1u : 0u) +
                file.path_size;
            file.file_path = static_cast<char*>(
                memory_->allocate(file_path_size + 1u, 1u));
            if (file.file_path == 0)
            {
                release(file);
                return ATHENA_STATUS_OUT_OF_MEMORY;
            }
            uint32_t cursor = 0u;
            for (uint32_t index = 0u; index < root_size; ++index)
            {
                file.file_path[cursor++] = root[index] == '\\' ? '/' : root[index];
            }
            if (separator)
            {
                file.file_path[cursor++] = '/';
            }
            memcpy(file.file_path + cursor, file.logical_path, file.path_size);
            file.file_path[file_path_size] = '\0';
            status = read_source(*memory_, file.file_path, &file.bytes,
                &file.byte_size);
            if (status == ATHENA_STATUS_SUCCESS)
            {
                file.content_id = athena_bake_content_id(file.bytes,
                    file.byte_size);
                status = items.push_back(file);
            }
            if (status != ATHENA_STATUS_SUCCESS)
            {
                release(file);
            }
            return status;
        }

        void sort() ATHENA_NOEXCEPT
        {
            for (uint16_t index = 1u; index < items.size(); ++index)
            {
                source_file value = items[index];
                uint16_t position = index;
                while ((position != 0u) &&
                       (compare_paths(items[position - 1u].logical_path,
                           value.logical_path) > 0))
                {
                    items[position] = items[position - 1u];
                    --position;
                }
                items[position] = value;
            }
        }

        athena::vector<source_file> items;

    private:
        void release(source_file& file) ATHENA_NOEXCEPT
        {
            free_block(*memory_, file.logical_path, file.path_size + 1u, 1u);
            if (file.file_path != 0)
            {
                free_block(*memory_, file.file_path,
                    (uint32_t)strlen(file.file_path) + 1u, 1u);
            }
            free_block(*memory_, file.bytes, file.byte_size, 1u);
            memset(&file, 0, sizeof(file));
        }

        athena::memory_resource* memory_;
        bool ready_;
    };

    athena_status_t parse_manifest(const char* path, source_collection& sources,
        athena_bake_config_t& config) ATHENA_NOEXCEPT
    {
        FILE* file = fopen(path, "rb");
        if (file == 0)
        {
            return ATHENA_STATUS_IO_ERROR;
        }
        uint32_t root_size = 0u;
        const char* separator1 = strrchr(path, '/');
        const char* separator2 = strrchr(path, '\\');
        const char* separator = separator1;
        if ((separator2 != 0) &&
            ((separator == 0) || (separator2 > separator)))
        {
            separator = separator2;
        }
        if (separator != 0)
        {
            root_size = (uint32_t)(separator - path) + 1u;
        }
        athena_status_t status = ATHENA_STATUS_SUCCESS;
        uint32_t line_number = 0u;
        uint16_t document_sources = 0u;
        bool html_seen = false;
        bool css_seen = false;
        char line[1024];
        while ((status == ATHENA_STATUS_SUCCESS) && (fgets(line, sizeof(line), file) != 0))
        {
            ++line_number;
            const size_t length = strlen(line);
            if ((length == sizeof(line) - 1u) && (line[length - 1u] != '\n') &&
                !feof(file))
            {
                status = ATHENA_STATUS_UNSUPPORTED_FORMAT;
                break;
            }
            char* text = trim(line);
            if ((*text == '\0') || (*text == '#'))
            {
                continue;
            }
            char* arguments = text;
            const char* command = next_token(arguments);
            if (strcmp(command, "source") == 0)
            {
                const char* kind_name = next_token(arguments);
                const uint16_t kind = source_kind(kind_name);
                if ((kind == 0u) || (*arguments == '\0'))
                {
                    status = ATHENA_STATUS_INVALID_ARGUMENT;
                    break;
                }
                status = sources.add(arguments, path, root_size, kind);
                if ((kind == ATHENA_SOURCE_KIND_HTML) ||
                    (kind == ATHENA_SOURCE_KIND_RML))
                {
                    ++document_sources;
                }
            }
            else if (strcmp(command, "html-profile") == 0)
            {
                if (html_seen || (*arguments == '\0'))
                {
                    status = ATHENA_STATUS_INVALID_ARGUMENT;
                    break;
                }
                html_seen = true;
                status = html_profile(arguments, &config.html_profile);
            }
            else if (strcmp(command, "css-profile") == 0)
            {
                if (css_seen || (*arguments == '\0'))
                {
                    status = ATHENA_STATUS_INVALID_ARGUMENT;
                    break;
                }
                css_seen = true;
                status = css_profile(arguments, &config.css_profile);
            }
            else
            {
                status = ATHENA_STATUS_INVALID_ARGUMENT;
            }
            if (status != ATHENA_STATUS_SUCCESS)
            {
                fprintf(stderr, "athena_bake: manifest line %u: %s\n",
                    (unsigned int)line_number, athena_status_string(status));
            }
        }
        if (ferror(file) && (status == ATHENA_STATUS_SUCCESS))
        {
            status = ATHENA_STATUS_IO_ERROR;
        }
        if (fclose(file) != 0)
        {
            status = ATHENA_STATUS_IO_ERROR;
        }
        if (status == ATHENA_STATUS_SUCCESS)
        {
            if ((document_sources != 1u) || (sources.items.size() == 0u))
            {
                return ATHENA_STATUS_INVALID_ARGUMENT;
            }
            for (uint16_t index = 0u; index < sources.items.size(); ++index)
            {
                const uint16_t kind = sources.items[index].kind;
                if (((kind == ATHENA_SOURCE_KIND_HTML) &&
                     (config.html_profile == ATHENA_HTML_PROFILE_RML)) ||
                    ((kind == ATHENA_SOURCE_KIND_RML) &&
                     (config.html_profile != ATHENA_HTML_PROFILE_RML)))
                {
                    return ATHENA_STATUS_PROFILE_MISMATCH;
                }
            }
            sources.sort();
        }
        return status;
    }

    class section_storage
    {
    public:
        explicit section_storage(athena::memory_resource& memory) ATHENA_NOEXCEPT
            : items(memory), memory_(&memory), ready_(false)
        {
            ready_ = (items.enable_growth(1u) == ATHENA_STATUS_SUCCESS) &&
                (items.reserve(4u) == ATHENA_STATUS_SUCCESS);
        }

        ~section_storage() ATHENA_NOEXCEPT
        {
            for (uint16_t index = 0u; index < items.size(); ++index)
            {
                free_block(*memory_, const_cast<void*>(items[index].data),
                    items[index].section.size, items[index].section.alignment);
            }
        }

        athena_status_t add(uint16_t id, uint16_t flags, uint16_t stride,
            uint32_t size, uint16_t count, uint16_t chunks, uint16_t alignment)
            ATHENA_NOEXCEPT
        {
            athena_bake_section_input_t input;
            memset(&input, 0, sizeof(input));
            input.section.id = id;
            input.section.flags = flags;
            input.section.version = ATHENA_PACKAGE_SECTION_VERSION;
            input.section.stride = stride;
            input.section.size = size;
            input.section.count = count;
            input.section.chunk_count = chunks;
            input.section.alignment = alignment;
            return items.push_back(input);
        }

        athena_status_t assign(uint16_t index, uint32_t bytes,
            uint16_t alignment) ATHENA_NOEXCEPT
        {
            if (bytes == 0u)
            {
                return ATHENA_STATUS_SUCCESS;
            }
            void* data = memory_->allocate(bytes, alignment);
            if (data == 0)
            {
                return ATHENA_STATUS_OUT_OF_MEMORY;
            }
            memset(data, 0, bytes);
            items[index].data = data;
            return ATHENA_STATUS_SUCCESS;
        }

        bool ready() const ATHENA_NOEXCEPT
        {
            return ready_;
        }

        athena::vector<athena_bake_section_input_t> items;

    private:
        athena::memory_resource* memory_;
        bool ready_;
    };

    void byte_layout(uint32_t bytes, uint16_t& stride, uint32_t& stored_bytes,
        uint16_t& count, uint16_t& chunks, uint16_t& flags) ATHENA_NOEXCEPT
    {
        count = bytes == 0u ? 0u :
            (uint16_t)(bytes / 65535u + (bytes % 65535u != 0u ? 1u : 0u));
        stride = bytes == 0u ? 1u :
            (uint16_t)(bytes / count + (bytes % count != 0u ? 1u : 0u));
        stored_bytes = (uint32_t)stride * count;
        chunks = count;
        flags = count > 1u ? (uint16_t)ATHENA_PACKAGE_SECTION_CHUNKED : (uint16_t)0u;
    }

    athena_status_t build_sections(source_collection& sources,
        section_storage& sections, athena_bake_config_t& config,
        bool debug_maps, bool runtime_sources) ATHENA_NOEXCEPT
    {
        if (!sections.ready())
        {
            return ATHENA_STATUS_OUT_OF_MEMORY;
        }
        const uint16_t source_count = sources.items.size();
        uint32_t string_bytes = 0u;
        uint32_t source_bytes = 0u;
        for (uint16_t index = 0u; index < source_count; ++index)
        {
            const source_file& source = sources.items[index];
            if ((string_bytes > 0xFFFFFFFFu - ((uint32_t)source.path_size + 1u)) ||
                (source_bytes > 0xFFFFFFFFu - source.byte_size))
            {
                return ATHENA_STATUS_OUT_OF_MEMORY;
            }
            string_bytes += (uint32_t)source.path_size + 1u;
            source_bytes += source.byte_size;
        }
        if ((string_bytes > max_blob_bytes) || (source_bytes > max_blob_bytes))
        {
            return ATHENA_STATUS_OUT_OF_MEMORY;
        }
        const bool embed = debug_maps || runtime_sources;
        uint16_t string_stride;
        uint16_t string_count;
        uint16_t string_chunks;
        uint16_t string_flags;
        uint32_t stored_strings;
        byte_layout(string_bytes, string_stride, stored_strings, string_count,
            string_chunks, string_flags);
        athena_status_t status = sections.add(
            ATHENA_PACKAGE_SECTION_SOURCE_MANIFEST, 0u,
            (uint16_t)sizeof(athena_source_record_t),
            (uint32_t)sizeof(athena_source_record_t) * source_count,
            source_count, 1u, 4u);
        if (status == ATHENA_STATUS_SUCCESS)
        {
            status = sections.add(ATHENA_PACKAGE_SECTION_SOURCE_STRINGS,
                string_flags, string_stride, stored_strings, string_count,
                string_chunks, 1u);
        }
        uint16_t source_stride = 1u;
        uint16_t source_count16 = 0u;
        uint16_t source_chunks = 0u;
        uint16_t source_flags = 0u;
        uint32_t stored_sources = 0u;
        if (embed)
        {
            byte_layout(source_bytes, source_stride, stored_sources,
                source_count16, source_chunks, source_flags);
            if (runtime_sources)
            {
                source_flags = (uint16_t)(source_flags |
                    ATHENA_PACKAGE_SECTION_RUNTIME_SOURCE);
                config.package_flags = (uint16_t)(config.package_flags |
                    ATHENA_PACKAGE_HAS_RUNTIME_SOURCES);
            }
            if (status == ATHENA_STATUS_SUCCESS)
            {
                status = sections.add(ATHENA_PACKAGE_SECTION_SOURCES,
                    source_flags, source_stride, stored_sources, source_count16,
                    source_chunks, 1u);
            }
        }
        if (debug_maps && (status == ATHENA_STATUS_SUCCESS))
        {
            status = sections.add(ATHENA_PACKAGE_SECTION_SOURCE_MAPS, 0u,
                (uint16_t)sizeof(athena_source_map_t),
                (uint32_t)sizeof(athena_source_map_t) * source_count,
                source_count, 1u, 4u);
        }
        if (status != ATHENA_STATUS_SUCCESS)
        {
            return status;
        }
        if ((status = sections.assign(0u,
                 (uint32_t)sizeof(athena_source_record_t) * source_count, 4u)) !=
                ATHENA_STATUS_SUCCESS ||
            (status = sections.assign(1u, stored_strings, 1u)) !=
                ATHENA_STATUS_SUCCESS)
        {
            return status;
        }
        athena_source_record_t* manifest = static_cast<athena_source_record_t*>(
            const_cast<void*>(sections.items[0].data));
        char* strings = static_cast<char*>(
            const_cast<void*>(sections.items[1].data));
        uint8_t* source_data = 0;
        athena_source_map_t* maps = 0;
        uint16_t section_index = 2u;
        if (embed)
        {
            status = sections.assign(section_index, stored_sources, 1u);
            if (status != ATHENA_STATUS_SUCCESS)
            {
                return status;
            }
            source_data = static_cast<uint8_t*>(
                const_cast<void*>(sections.items[section_index].data));
            ++section_index;
        }
        if (debug_maps)
        {
            status = sections.assign(section_index,
                (uint32_t)sizeof(athena_source_map_t) * source_count, 4u);
            if (status != ATHENA_STATUS_SUCCESS)
            {
                return status;
            }
            maps = static_cast<athena_source_map_t*>(
                const_cast<void*>(sections.items[section_index].data));
        }
        uint32_t string_cursor = 0u;
        uint32_t source_cursor = 0u;
        for (uint16_t index = 0u; index < source_count; ++index)
        {
            const source_file& source = sources.items[index];
            athena_source_record_t& record = manifest[index];
            record.content_id = source.content_id;
            record.path_offset = string_cursor;
            record.source_offset = embed ? source_cursor : 0u;
            record.source_size = source.byte_size;
            record.path_size = source.path_size;
            record.kind = (uint8_t)source.kind;
            record.flags = (uint8_t)(embed ? (uint8_t)ATHENA_SOURCE_FLAG_EMBEDDED : (uint8_t)0u);
            if (runtime_sources)
            {
                record.flags = (uint8_t)(record.flags | ATHENA_SOURCE_FLAG_RUNTIME);
            }
            memcpy(strings + string_cursor, source.logical_path,
                (uint32_t)source.path_size + 1u);
            if (embed && (source.byte_size != 0u))
            {
                memcpy(source_data + source_cursor, source.bytes,
                    source.byte_size);
            }
            if (debug_maps)
            {
                athena_source_map_t& map = maps[index];
                map.content_id = source.content_id;
                map.target_offset = source_cursor;
                map.source_offset = 0u;
                map.line = 1u;
                map.column = 1u;
                map.target_section_id = ATHENA_PACKAGE_SECTION_SOURCES;
                map.source_index = index;
            }
            string_cursor += (uint32_t)source.path_size + 1u;
            source_cursor += source.byte_size;
        }
        return ATHENA_STATUS_SUCCESS;
    }

    athena_status_t write_file(athena::memory_resource& memory, const char* path,
        const void* data, uint32_t size) ATHENA_NOEXCEPT
    {
        const size_t path_size = strlen(path);
        if (path_size > 65527u)
        {
            return ATHENA_STATUS_INVALID_ARGUMENT;
        }
        char* temporary = static_cast<char*>(
            memory.allocate((uint32_t)path_size + 5u, 1u));
        if (temporary == 0)
        {
            return ATHENA_STATUS_OUT_OF_MEMORY;
        }
        memcpy(temporary, path, path_size);
        memcpy(temporary + path_size, ".tmp", 5u);
        FILE* file = fopen(temporary, "wb");
        athena_status_t status = ATHENA_STATUS_SUCCESS;
        if (file == 0)
        {
            status = ATHENA_STATUS_IO_ERROR;
        }
        else
        {
            if ((size != 0u) && (fwrite(data, 1u, size, file) != size))
            {
                status = ATHENA_STATUS_IO_ERROR;
            }
            if (fclose(file) != 0)
            {
                status = ATHENA_STATUS_IO_ERROR;
            }
        }
        if (status == ATHENA_STATUS_SUCCESS)
        {
#if defined(_WIN32)
            remove(path);
#endif
            if (rename(temporary, path) != 0)
            {
                status = ATHENA_STATUS_IO_ERROR;
            }
        }
        if (status != ATHENA_STATUS_SUCCESS)
        {
            remove(temporary);
        }
        free_block(memory, temporary, (uint32_t)path_size + 5u, 1u);
        return status;
    }

    void usage() ATHENA_NOEXCEPT
    {
        printf("athena_bake 0.0.1\n"
               "Usage: athena_bake --manifest <file> --output <file> [options]\n"
               "  --debug-source-maps       Embed sources and debug source maps\n"
               "  --runtime-sources         Embed sources for a runtime source loader\n"
               "  --html-profile <profile>  Override manifest HTML profile\n"
               "  --css-profile <profile>   Override manifest CSS profile\n"
               "  --version                 Print library and format versions\n"
               "  --help                    Print this help\n");
    }

    int report(athena_status_t status, const char* context) ATHENA_NOEXCEPT
    {
        fprintf(stderr, "athena_bake: %s: %s\n", context,
            athena_status_string(status));
        return 1;
    }

    int run(int argc, char** argv) ATHENA_NOEXCEPT
    {
        const char* manifest_path = 0;
        const char* output_path = 0;
        const char* html_override = 0;
        const char* css_override = 0;
        bool debug_maps = false;
        bool runtime_sources = false;
        for (int index = 1; index < argc; ++index)
        {
            const char* argument = argv[index];
            if (strcmp(argument, "--debug-source-maps") == 0)
            {
                debug_maps = true;
            }
            else if (strcmp(argument, "--runtime-sources") == 0)
            {
                runtime_sources = true;
            }
            else if ((strcmp(argument, "--manifest") == 0) ||
                     (strcmp(argument, "--output") == 0) ||
                     (strcmp(argument, "--html-profile") == 0) ||
                     (strcmp(argument, "--css-profile") == 0))
            {
                if ((index + 1 >= argc) ||
                    ((strcmp(argument, "--manifest") == 0) && (manifest_path != 0)) ||
                    ((strcmp(argument, "--output") == 0) && (output_path != 0)) ||
                    ((strcmp(argument, "--html-profile") == 0) && (html_override != 0)) ||
                    ((strcmp(argument, "--css-profile") == 0) && (css_override != 0)))
                {
                    return report(ATHENA_STATUS_INVALID_ARGUMENT, argument);
                }
                const char* value = argv[++index];
                if (strcmp(argument, "--manifest") == 0)
                {
                    manifest_path = value;
                }
                else if (strcmp(argument, "--output") == 0)
                {
                    output_path = value;
                }
                else if (strcmp(argument, "--html-profile") == 0)
                {
                    html_override = value;
                }
                else
                {
                    css_override = value;
                }
            }
            else
            {
                return report(ATHENA_STATUS_INVALID_ARGUMENT, argument);
            }
        }
        if ((manifest_path == 0) || (output_path == 0) ||
            (strcmp(manifest_path, output_path) == 0))
        {
            usage();
            return report(ATHENA_STATUS_INVALID_ARGUMENT, "manifest and output are required");
        }

        athena::system_memory_resource memory;
        source_collection sources(memory);
        section_storage sections(memory);
        athena_bake_config_t config = athena_bake_config_create();
        config.runtime_flags = ATHENA_BAKE_RUNTIME_WRITE;
        athena_status_t status = parse_manifest(manifest_path, sources, config);
        if (status != ATHENA_STATUS_SUCCESS)
        {
            return report(status, manifest_path);
        }
        if ((html_override != 0) &&
            (status = html_profile(html_override, &config.html_profile)) !=
                ATHENA_STATUS_SUCCESS)
        {
            return report(status, html_override);
        }
        if ((css_override != 0) &&
            (status = css_profile(css_override, &config.css_profile)) !=
                ATHENA_STATUS_SUCCESS)
        {
            return report(status, css_override);
        }
        for (uint16_t index = 0u; index < sources.items.size(); ++index)
        {
            const uint16_t kind = sources.items[index].kind;
            if (((kind == ATHENA_SOURCE_KIND_HTML) &&
                 (config.html_profile == ATHENA_HTML_PROFILE_RML)) ||
                ((kind == ATHENA_SOURCE_KIND_RML) &&
                 (config.html_profile != ATHENA_HTML_PROFILE_RML)))
            {
                return report(ATHENA_STATUS_PROFILE_MISMATCH, "source profile override");
            }
        }
        status = build_sections(sources, sections, config, debug_maps,
            runtime_sources);
        if (status != ATHENA_STATUS_SUCCESS)
        {
            return report(status, "building source sections");
        }
        athena_bake_plan_t plan;
        status = athena_bake_measure(&config, sections.items.data(),
            sections.items.size(), &plan);
        if (status != ATHENA_STATUS_SUCCESS)
        {
            return report(status, "measuring package");
        }
        void* output = memory.allocate(plan.output_size,
            plan.header.payload_alignment);
        if (output == 0)
        {
            return report(ATHENA_STATUS_OUT_OF_MEMORY, "allocating output");
        }
        status = athena_bake_write(&plan, sections.items.data(), output,
            plan.output_size);
        if (status == ATHENA_STATUS_SUCCESS)
        {
            status = write_file(memory, output_path, output, plan.output_size);
        }
        free_block(memory, output, plan.output_size, plan.header.payload_alignment);
        if (status != ATHENA_STATUS_SUCCESS)
        {
            return report(status, output_path);
        }
        printf("athena_bake: bytes=%u sources=%u sections=%u debug=%u runtime-sources=%u\n",
            (unsigned int)plan.output_size, (unsigned int)sources.items.size(),
            (unsigned int)sections.items.size(), debug_maps ? 1u : 0u,
            runtime_sources ? 1u : 0u);
        return 0;
    }
}

int main(int argc, char** argv)
{
    if (argc == 2)
    {
        if (strcmp(argv[1], "--help") == 0)
        {
            usage();
            return 0;
        }
        if (strcmp(argv[1], "--version") == 0)
        {
            const athena_version_t library = athena_get_version();
            const athena_version_t format = athena_get_binary_format_version();
            printf("athena_bake %u.%u.%u; binary format %u.%u.%u\n",
                (unsigned int)library.major, (unsigned int)library.minor,
                (unsigned int)library.patch, (unsigned int)format.major,
                (unsigned int)format.minor, (unsigned int)format.patch);
            return 0;
        }
    }
    if (argc == 1)
    {
        usage();
        return 1;
    }
    return run(argc, argv);
}
