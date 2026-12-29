#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#define ATHENA_REALLOCATION_ENABLED 1
#define ATHENA_PACKAGE_LOADER_ENABLED 1
#define ATHENA_BAKER_ENABLED 1
#define ATHENA_SEMANTIC_ENABLED 1
#define ATHENA_CPU_STREAMING_ENABLED 1
#define ATHENA_SEMANTIC_STREAM_ENABLED 1
#define ATHENA_LAYOUT_ENABLED 1
#define ATHENA_PAINT_ENABLED 1
#define ATHENA_ZOOM_ENABLED 1
#define ATHENA_BMP_ENABLED 1
#define ATHENA_HTML10_ENABLED 1
#define ATHENA_HTML20_ENABLED 1
#define ATHENA_HTML32_ENABLED 1
#define ATHENA_HTML401_ENABLED 1
#define ATHENA_XHTML_ENABLED 1
#ifndef ATHENA_HTML50_ENABLED
    #define ATHENA_HTML50_ENABLED 1
#endif
#include "athena.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace
{
    const uint16_t max_sources = 256u;
    const uint16_t max_document_sources = 4096u;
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
        uint16_t original_index;
        uint16_t resource_mode;
        uint32_t baked_offset;
    };

    void normalize_text_source(source_file& file) ATHENA_NOEXCEPT
    {
        if (file.kind == ATHENA_SOURCE_KIND_RESOURCE)
        {
            return;
        }
        uint32_t source = 0u;
        uint32_t destination = 0u;
        while (source < file.byte_size)
        {
            const uint8_t value = file.bytes[source++];
            if (value == (uint8_t)'\r')
            {
                if ((source < file.byte_size) && (file.bytes[source] == (uint8_t)'\n'))
                {
                    ++source;
                }
                file.bytes[destination++] = (uint8_t)'\n';
            }
            else
            {
                file.bytes[destination++] = value;
            }
        }
        file.byte_size = destination;
    }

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
            uint32_t root_size, uint16_t kind, uint16_t resource_mode,
            uint32_t external_size, uint16_t* added_index) ATHENA_NOEXCEPT
        {
            if (added_index == 0)
            {
                return ATHENA_STATUS_INVALID_ARGUMENT;
            }
            if (!ready_)
            {
                return ATHENA_STATUS_OUT_OF_MEMORY;
            }
            *added_index = ATHENA_INVALID_ID16;
            source_file file;
            memset(&file, 0, sizeof(file));
            file.kind = kind;
            file.resource_mode = resource_mode;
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
                    if ((items[index].kind != kind) ||
                        (items[index].resource_mode != resource_mode))
                    {
                        release(file);
                        return ATHENA_STATUS_INVALID_ARGUMENT;
                    }
                    *added_index = index;
                    release(file);
                    return ATHENA_STATUS_SUCCESS;
                }
            }
            if (items.size() == max_sources)
            {
                release(file);
                return ATHENA_STATUS_OUT_OF_MEMORY;
            }
            if (resource_mode == ATHENA_RESOURCE_MODE_EXTERNAL_RUNTIME)
            {
                file.byte_size = external_size;
                file.original_index = items.size();
                status = items.push_back(file);
                if (status == ATHENA_STATUS_SUCCESS)
                {
                    *added_index = file.original_index;
                }
                else
                {
                    release(file);
                }
                return status;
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
                normalize_text_source(file);
                file.content_id = athena_bake_content_id(file.bytes,
                    file.byte_size);
                file.original_index = items.size();
                status = items.push_back(file);
                if (status == ATHENA_STATUS_SUCCESS)
                {
                    *added_index = file.original_index;
                }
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

    struct document_entry
    {
        athena_document_record_t record;
        char* name;
        uint16_t original_index;
    };

    struct document_reference_entry
    {
        athena_document_reference_t record;
        char* target_name;
    };

    uint16_t document_kind_rank(uint16_t kind) ATHENA_NOEXCEPT
    {
        if ((kind == ATHENA_SOURCE_KIND_HTML) || (kind == ATHENA_SOURCE_KIND_RML))
        {
            return 0u;
        }
        if ((kind == ATHENA_SOURCE_KIND_CSS) || (kind == ATHENA_SOURCE_KIND_RCSS))
        {
            return 1u;
        }
        return 2u;
    }

    class document_collection
    {
    public:
        explicit document_collection(athena::memory_resource& memory)
            ATHENA_NOEXCEPT : items(memory), sources(memory), references(memory),
            memory_(&memory), current_document_(ATHENA_INVALID_ID16),
            default_name_(0), ready_(false)
        {
            ready_ = (items.enable_growth(1u) == ATHENA_STATUS_SUCCESS) &&
                (sources.enable_growth(1u) == ATHENA_STATUS_SUCCESS) &&
                (references.enable_growth(1u) == ATHENA_STATUS_SUCCESS) &&
                (items.reserve(max_sources) == ATHENA_STATUS_SUCCESS) &&
                (sources.reserve(max_sources) == ATHENA_STATUS_SUCCESS) &&
                (references.reserve(max_sources) == ATHENA_STATUS_SUCCESS);
        }

        ~document_collection() ATHENA_NOEXCEPT
        {
            for (uint16_t index = 0u; index < items.size(); ++index)
            {
                free_block(*memory_, items[index].name,
                    (uint32_t)items[index].record.name_size + 1u, 1u);
            }
            for (uint16_t index = 0u; index < references.size(); ++index)
            {
                if (references[index].target_name != 0)
                {
                    free_block(*memory_, references[index].target_name,
                        (uint32_t)strlen(references[index].target_name) + 1u, 1u);
                }
            }
            if (default_name_ != 0)
            {
                free_block(*memory_, default_name_,
                    (uint32_t)strlen(default_name_) + 1u, 1u);
            }
        }

        athena_status_t start(const char* name) ATHENA_NOEXCEPT
        {
            if (!ready_ || (items.size() == max_sources))
            {
                return ATHENA_STATUS_OUT_OF_MEMORY;
            }
            document_entry entry;
            memset(&entry, 0, sizeof(entry));
            athena_status_t status = normalize_path(*memory_, name, &entry.name,
                &entry.record.name_size);
            if (status != ATHENA_STATUS_SUCCESS)
            {
                return status;
            }
            for (uint16_t index = 0u; index < items.size(); ++index)
            {
                if (strcmp(items[index].name, entry.name) == 0)
                {
                    free_block(*memory_, entry.name,
                        (uint32_t)entry.record.name_size + 1u, 1u);
                    return ATHENA_STATUS_INVALID_ARGUMENT;
                }
            }
            entry.original_index = items.size();
            entry.record.html_source_index = ATHENA_INVALID_ID16;
            status = items.push_back(entry);
            if (status == ATHENA_STATUS_SUCCESS)
            {
                current_document_ = entry.original_index;
            }
            else
            {
                free_block(*memory_, entry.name,
                    (uint32_t)entry.record.name_size + 1u, 1u);
            }
            return status;
        }

        athena_status_t ensure_document() ATHENA_NOEXCEPT
        {
            if (current_document_ == ATHENA_INVALID_ID16)
            {
                return start("document");
            }
            return ATHENA_STATUS_SUCCESS;
        }

        athena_status_t add_source(uint16_t source_index, uint16_t kind)
            ATHENA_NOEXCEPT
        {
            if ((current_document_ == ATHENA_INVALID_ID16) ||
                (source_index == ATHENA_INVALID_ID16))
            {
                return ATHENA_STATUS_INVALID_ARGUMENT;
            }
            if (sources.size() == max_document_sources)
            {
                return ATHENA_STATUS_OUT_OF_MEMORY;
            }
            for (uint16_t index = 0u; index < sources.size(); ++index)
            {
                if ((sources[index].document_id == current_document_) &&
                    (sources[index].source_index == source_index))
                {
                    return ATHENA_STATUS_INVALID_ARGUMENT;
                }
            }
            document_entry& document = items[current_document_];
            const bool html = (kind == ATHENA_SOURCE_KIND_HTML) ||
                (kind == ATHENA_SOURCE_KIND_RML);
            if (html && (document.record.html_source_index != ATHENA_INVALID_ID16))
            {
                return ATHENA_STATUS_INVALID_ARGUMENT;
            }
            if (html)
            {
                document.record.html_source_index = source_index;
            }
            else if (kind == ATHENA_SOURCE_KIND_RESOURCE)
            {
                ++document.record.resource_count;
            }
            else
            {
                ++document.record.style_count;
            }
            ++document.record.source_count;
            athena_document_source_t mapping;
            mapping.document_id = current_document_;
            mapping.slot = 0u;
            mapping.source_index = source_index;
            mapping.kind = kind;
            return sources.push_back(mapping);
        }

        athena_status_t add_reference(const char* target) ATHENA_NOEXCEPT
        {
            athena_status_t status = ensure_document();
            if (status != ATHENA_STATUS_SUCCESS)
            {
                return status;
            }
            if (references.size() == max_document_sources)
            {
                return ATHENA_STATUS_OUT_OF_MEMORY;
            }
            document_reference_entry entry;
            memset(&entry, 0, sizeof(entry));
            uint16_t target_size = 0u;
            status = normalize_path(*memory_, target, &entry.target_name,
                &target_size);
            if (status != ATHENA_STATUS_SUCCESS)
            {
                return status;
            }
            for (uint16_t index = 0u; index < references.size(); ++index)
            {
                if ((references[index].record.source_document_id == current_document_) &&
                    (references[index].target_name != 0) &&
                    (strcmp(references[index].target_name, entry.target_name) == 0))
                {
                    free_block(*memory_, entry.target_name,
                        (uint32_t)target_size + 1u, 1u);
                    return ATHENA_STATUS_INVALID_ARGUMENT;
                }
            }
            entry.record.source_document_id = current_document_;
            entry.record.target_document_id = ATHENA_INVALID_ID16;
            entry.record.relation = ATHENA_DOCUMENT_RELATION_NAVIGATION;
            entry.record.source_index = ATHENA_INVALID_ID16;
            status = references.push_back(entry);
            if (status != ATHENA_STATUS_SUCCESS)
            {
                free_block(*memory_, entry.target_name,
                    (uint32_t)target_size + 1u, 1u);
            }
            return status;
        }

        athena_status_t set_default(const char* name) ATHENA_NOEXCEPT
        {
            if (default_name_ != 0)
            {
                return ATHENA_STATUS_INVALID_ARGUMENT;
            }
            uint16_t name_size = 0u;
            return normalize_path(*memory_, name, &default_name_, &name_size);
        }

        athena_status_t finalize(source_collection& global_sources,
            athena_bake_config_t& config) ATHENA_NOEXCEPT
        {
            if (!ready_ || (items.size() == 0u))
            {
                return ATHENA_STATUS_INVALID_ARGUMENT;
            }
            for (uint16_t index = 0u; index < items.size(); ++index)
            {
                if (items[index].record.html_source_index == ATHENA_INVALID_ID16)
                {
                    return ATHENA_STATUS_INVALID_ARGUMENT;
                }
            }
            for (uint16_t index = 0u; index < references.size(); ++index)
            {
                document_reference_entry& reference = references[index];
                reference.record.target_document_id = ATHENA_INVALID_ID16;
                for (uint16_t target = 0u; target < items.size(); ++target)
                {
                    if (strcmp(items[target].name, reference.target_name) == 0)
                    {
                        reference.record.target_document_id = target;
                        break;
                    }
                }
                if (reference.record.target_document_id == ATHENA_INVALID_ID16)
                {
                    return ATHENA_STATUS_INVALID_ARGUMENT;
                }
                free_block(*memory_, reference.target_name,
                    (uint32_t)strlen(reference.target_name) + 1u, 1u);
                reference.target_name = 0;
            }

            uint16_t source_remap[max_sources];
            for (uint16_t index = 0u; index < global_sources.items.size(); ++index)
            {
                source_remap[global_sources.items[index].original_index] = index;
            }
            for (uint16_t index = 0u; index < sources.size(); ++index)
            {
                sources[index].source_index =
                    source_remap[sources[index].source_index];
            }
            for (uint16_t index = 0u; index < items.size(); ++index)
            {
                items[index].record.html_source_index =
                    source_remap[items[index].record.html_source_index];
            }

            for (uint16_t index = 1u; index < items.size(); ++index)
            {
                document_entry value = items[index];
                uint16_t position = index;
                while ((position != 0u) &&
                       (compare_paths(items[position - 1u].name, value.name) > 0))
                {
                    items[position] = items[position - 1u];
                    --position;
                }
                items[position] = value;
            }
            uint16_t document_remap[max_sources];
            for (uint16_t index = 0u; index < items.size(); ++index)
            {
                document_remap[items[index].original_index] = index;
                items[index].record.document_id = index;
            }
            for (uint16_t index = 0u; index < sources.size(); ++index)
            {
                sources[index].document_id =
                    document_remap[sources[index].document_id];
            }
            for (uint16_t index = 1u; index < sources.size(); ++index)
            {
                athena_document_source_t value = sources[index];
                uint16_t position = index;
                while (position != 0u)
                {
                    const athena_document_source_t& previous = sources[position - 1u];
                    const uint16_t previous_rank = document_kind_rank(previous.kind);
                    const uint16_t value_rank = document_kind_rank(value.kind);
                    const int path_order = compare_paths(
                        global_sources.items[previous.source_index].logical_path,
                        global_sources.items[value.source_index].logical_path);
                    if ((previous.document_id < value.document_id) ||
                        ((previous.document_id == value.document_id) &&
                         ((previous_rank < value_rank) ||
                          ((previous_rank == value_rank) && (path_order <= 0)))))
                    {
                        break;
                    }
                    sources[position] = previous;
                    --position;
                }
                sources[position] = value;
            }
            uint16_t current_document = ATHENA_INVALID_ID16;
            uint16_t slot = 0u;
            for (uint16_t index = 0u; index < sources.size(); ++index)
            {
                athena_document_source_t& mapping = sources[index];
                if (mapping.document_id != current_document)
                {
                    current_document = mapping.document_id;
                    slot = 0u;
                    items[current_document].record.first_source_index = index;
                }
                mapping.slot = slot++;
            }

            for (uint16_t index = 0u; index < references.size(); ++index)
            {
                athena_document_reference_t& reference = references[index].record;
                reference.source_document_id =
                    document_remap[reference.source_document_id];
                reference.target_document_id =
                    document_remap[reference.target_document_id];
                reference.source_index =
                    items[reference.source_document_id].record.html_source_index;
            }
            for (uint16_t index = 1u; index < references.size(); ++index)
            {
                athena_document_reference_t value = references[index].record;
                uint16_t position = index;
                while (position != 0u)
                {
                    const athena_document_reference_t& previous =
                        references[position - 1u].record;
                    if ((previous.source_document_id < value.source_document_id) ||
                        ((previous.source_document_id == value.source_document_id) &&
                         ((previous.target_document_id < value.target_document_id) ||
                          ((previous.target_document_id == value.target_document_id) &&
                           (previous.relation <= value.relation)))))
                    {
                        break;
                    }
                    references[position].record = previous;
                    --position;
                }
                references[position].record = value;
            }

            config.document_count = items.size();
            config.default_document_id = 0u;
            if (default_name_ == 0)
            {
                items[0].record.flags = (uint16_t)(items[0].record.flags |
                    ATHENA_DOCUMENT_FLAG_DEFAULT);
                return ATHENA_STATUS_SUCCESS;
            }
            for (uint16_t index = 0u; index < items.size(); ++index)
            {
                if (strcmp(items[index].name, default_name_) == 0)
                {
                    config.default_document_id = index;
                    items[index].record.flags = (uint16_t)(items[index].record.flags |
                        ATHENA_DOCUMENT_FLAG_DEFAULT);
                    return ATHENA_STATUS_SUCCESS;
                }
            }
            return ATHENA_STATUS_INVALID_ARGUMENT;
        }

        athena::vector<document_entry> items;
        athena::vector<athena_document_source_t> sources;
        athena::vector<document_reference_entry> references;

    private:
        athena::memory_resource* memory_;
        uint16_t current_document_;
        char* default_name_;
        bool ready_;
    };

    struct pending_dependency
    {
        char* source_path;
        char* target_path;
        uint16_t relation;
    };

    class resource_collection
    {
    public:
        explicit resource_collection(athena::memory_resource& memory)
            ATHENA_NOEXCEPT : items(memory), pending_(memory), memory_(&memory),
            ready_(false)
        {
            ready_ = (items.enable_growth(1u) == ATHENA_STATUS_SUCCESS) &&
                (pending_.enable_growth(1u) == ATHENA_STATUS_SUCCESS) &&
                (items.reserve(max_sources) == ATHENA_STATUS_SUCCESS) &&
                (pending_.reserve(max_sources) == ATHENA_STATUS_SUCCESS);
        }

        ~resource_collection() ATHENA_NOEXCEPT
        {
            for (uint16_t index = 0u; index < pending_.size(); ++index)
            {
                release(pending_[index]);
            }
        }

        athena_status_t add(const char* source, const char* target,
            uint16_t relation) ATHENA_NOEXCEPT
        {
            if (!ready_)
            {
                return ATHENA_STATUS_OUT_OF_MEMORY;
            }
            if ((relation == 0u) ||
                ((relation & (uint16_t)0xFFFCu) != 0u))
            {
                return ATHENA_STATUS_INVALID_ARGUMENT;
            }
            pending_dependency value;
            memset(&value, 0, sizeof(value));
            uint16_t source_size = 0u;
            uint16_t target_size = 0u;
            athena_status_t status = normalize_path(*memory_, source,
                &value.source_path, &source_size);
            if (status == ATHENA_STATUS_SUCCESS)
            {
                status = normalize_path(*memory_, target,
                    &value.target_path, &target_size);
            }
            if (status != ATHENA_STATUS_SUCCESS)
            {
                release(value);
                return status;
            }
            if (strcmp(value.source_path, value.target_path) == 0)
            {
                release(value);
                return ATHENA_STATUS_INVALID_ARGUMENT;
            }
            if (pending_.size() == max_document_sources)
            {
                release(value);
                return ATHENA_STATUS_OUT_OF_MEMORY;
            }
            for (uint16_t index = 0u; index < pending_.size(); ++index)
            {
                pending_dependency& other = pending_[index];
                if ((strcmp(other.source_path, value.source_path) == 0) &&
                    (strcmp(other.target_path, value.target_path) == 0))
                {
                    other.relation = (uint16_t)(other.relation | relation);
                    release(value);
                    return ATHENA_STATUS_SUCCESS;
                }
            }
            value.relation = relation;
            status = pending_.push_back(value);
            if (status != ATHENA_STATUS_SUCCESS)
            {
                release(value);
            }
            return status;
        }

        athena_status_t finalize(source_collection& sources) ATHENA_NOEXCEPT
        {
            if (!ready_)
            {
                return ATHENA_STATUS_OUT_OF_MEMORY;
            }
            for (uint16_t index = 0u; index < pending_.size(); ++index)
            {
                pending_dependency& pending = pending_[index];
                const uint16_t source = find_source(sources, pending.source_path);
                const uint16_t target = find_source(sources, pending.target_path);
                if ((source == ATHENA_INVALID_ID16) ||
                    (target == ATHENA_INVALID_ID16))
                {
                    return ATHENA_STATUS_INVALID_ARGUMENT;
                }
                athena_resource_dependency_t dependency;
                dependency.source_resource_index = source;
                dependency.target_resource_index = target;
                dependency.relation = pending.relation;
                dependency.reserved = 0u;
                athena_status_t status = items.push_back(dependency);
                if (status != ATHENA_STATUS_SUCCESS)
                {
                    return status;
                }
                release(pending);
            }
            for (uint16_t index = 1u; index < items.size(); ++index)
            {
                const athena_resource_dependency_t value = items[index];
                uint16_t position = index;
                while (position != 0u)
                {
                    const athena_resource_dependency_t& previous = items[position - 1u];
                    if ((previous.source_resource_index < value.source_resource_index) ||
                        ((previous.source_resource_index == value.source_resource_index) &&
                         ((previous.target_resource_index < value.target_resource_index) ||
                          ((previous.target_resource_index == value.target_resource_index) &&
                           (previous.relation <= value.relation)))))
                    {
                        break;
                    }
                    items[position] = previous;
                    --position;
                }
                items[position] = value;
            }
            uint16_t indegree[max_sources] = {};
            uint16_t resolved[max_sources] = {};
            for (uint16_t index = 0u; index < items.size(); ++index)
            {
                ++indegree[items[index].target_resource_index];
            }
            uint16_t remaining = sources.items.size();
            while (remaining != 0u)
            {
                uint16_t current = ATHENA_INVALID_ID16;
                for (uint16_t index = 0u; index < sources.items.size(); ++index)
                {
                    if ((resolved[index] == 0u) && (indegree[index] == 0u))
                    {
                        current = index;
                        break;
                    }
                }
                if (current == ATHENA_INVALID_ID16)
                {
                    return ATHENA_STATUS_INVALID_STATE;
                }
                resolved[current] = 1u;
                --remaining;
                for (uint16_t index = 0u; index < items.size(); ++index)
                {
                    if (items[index].source_resource_index == current)
                    {
                        uint16_t& count = indegree[items[index].target_resource_index];
                        if (count == 0u)
                        {
                            return ATHENA_STATUS_INVALID_STATE;
                        }
                        --count;
                    }
                }
            }
            return ATHENA_STATUS_SUCCESS;
        }

        athena::vector<athena_resource_dependency_t> items;

    private:
        uint16_t find_source(const source_collection& sources,
            const char* path) const ATHENA_NOEXCEPT
        {
            uint16_t left = 0u;
            uint16_t right = sources.items.size();
            while (left < right)
            {
                const uint16_t middle = (uint16_t)(left + (right - left) / 2u);
                const int order = compare_paths(
                    sources.items[middle].logical_path, path);
                if (order < 0)
                {
                    left = (uint16_t)(middle + 1u);
                }
                else
                {
                    right = middle;
                }
            }
            if ((left < sources.items.size()) &&
                (strcmp(sources.items[left].logical_path, path) == 0))
            {
                return left;
            }
            return ATHENA_INVALID_ID16;
        }

        void release(pending_dependency& pending) ATHENA_NOEXCEPT
        {
            if (pending.source_path != 0)
            {
                free_block(*memory_, pending.source_path,
                    (uint32_t)strlen(pending.source_path) + 1u, 1u);
            }
            if (pending.target_path != 0)
            {
                free_block(*memory_, pending.target_path,
                    (uint32_t)strlen(pending.target_path) + 1u, 1u);
            }
            memset(&pending, 0, sizeof(pending));
        }

        athena::vector<pending_dependency> pending_;
        athena::memory_resource* memory_;
        bool ready_;
    };

    char* source_mode_path(char* arguments, uint16_t kind,
        uint16_t* mode) ATHENA_NOEXCEPT
    {
        *mode = kind == ATHENA_SOURCE_KIND_RESOURCE ?
            (uint16_t)ATHENA_RESOURCE_MODE_EMBEDDED :
            (uint16_t)ATHENA_RESOURCE_MODE_METADATA;
        struct mode_name
        {
            const char* name;
            uint16_t mode;
        };
        const mode_name names[] = {
            {"metadata", ATHENA_RESOURCE_MODE_METADATA},
            {"embedded", ATHENA_RESOURCE_MODE_EMBEDDED},
            {"external-baked", ATHENA_RESOURCE_MODE_EXTERNAL_BAKED},
            {"external-runtime", ATHENA_RESOURCE_MODE_EXTERNAL_RUNTIME}};
        for (uint16_t index = 0u; index < sizeof(names) / sizeof(names[0]); ++index)
        {
            const size_t size = strlen(names[index].name);
            if ((strncmp(arguments, names[index].name, size) == 0) &&
                ((arguments[size] == ' ') || (arguments[size] == '\t')))
            {
                *mode = names[index].mode;
                return trim(arguments + size);
            }
        }
        return arguments;
    }

    athena_status_t external_runtime_size(char* arguments,
        uint32_t* external_size) ATHENA_NOEXCEPT
    {
        *external_size = 0u;
        char* token = arguments + strlen(arguments);
        while ((token != arguments) && (token[-1] != ' ') && (token[-1] != '\t'))
        {
            --token;
        }
        if (strncmp(token, "size=", 5u) != 0)
        {
            return ATHENA_STATUS_SUCCESS;
        }
        const char* digits = token + 5u;
        if (*digits == '\0')
        {
            return ATHENA_STATUS_INVALID_ARGUMENT;
        }
        uint32_t value = 0u;
        while (*digits != '\0')
        {
            if ((*digits < '0') || (*digits > '9'))
            {
                return ATHENA_STATUS_INVALID_ARGUMENT;
            }
            const uint32_t digit = (uint32_t)(*digits - '0');
            if (value > (0xFFFFFFFFu - digit) / 10u)
            {
                return ATHENA_STATUS_OUT_OF_MEMORY;
            }
            value = value * 10u + digit;
            ++digits;
        }
        if (token == arguments)
        {
            return ATHENA_STATUS_INVALID_ARGUMENT;
        }
        token[-1] = '\0';
        *external_size = value;
        return ATHENA_STATUS_SUCCESS;
    }

    athena_status_t parse_manifest(const char* path, source_collection& sources,
        document_collection& documents, resource_collection& resources,
        athena_bake_config_t& config, athena_feature_set_t& feature_extensions,
        bool& scripting_off) ATHENA_NOEXCEPT
    {
        memset(&feature_extensions, 0, sizeof(feature_extensions));
        scripting_off = false;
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
        bool html_seen = false;
        bool css_seen = false;
        bool controls_seen = false;
        bool media_seen = false;
        bool comments_seen = false;
        bool document_nodes_seen = false;
        bool scripting_off_seen = false;
        bool html53_seen = false;
        bool color_seen = false;
        bool background_seen = false;
        bool spacing_seen = false;
        bool decoration_seen = false;
        bool transform_seen = false;
        bool align_seen = false;
        bool indent_seen = false;
        bool vertical_align_seen = false;
        bool margin_seen = false;
        bool padding_seen = false;
        bool border_seen = false;
        bool border_color_seen = false;
        bool border_style_seen = false;
        bool border_shorthand_seen = false;
        bool display_seen = false;
        bool float_seen = false;
        bool list_style_seen = false;
        bool box_size_seen = false;
        bool white_space_seen = false;
        bool cascade_seen = false;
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
                status = documents.ensure_document();
                uint16_t source_index = ATHENA_INVALID_ID16;
                uint16_t resource_mode = ATHENA_RESOURCE_MODE_METADATA;
                char* source_path = source_mode_path(arguments, kind,
                    &resource_mode);
                uint32_t external_size = 0u;
                if (*source_path == '\0')
                {
                    status = ATHENA_STATUS_INVALID_ARGUMENT;
                }
                else if (resource_mode == ATHENA_RESOURCE_MODE_EXTERNAL_RUNTIME)
                {
                    status = external_runtime_size(source_path, &external_size);
                }
                if (status == ATHENA_STATUS_SUCCESS)
                {
                    status = sources.add(source_path, path, root_size, kind,
                        resource_mode, external_size, &source_index);
                }
                if (status == ATHENA_STATUS_SUCCESS)
                {
                    status = documents.add_source(source_index, kind);
                }
            }
            else if (strcmp(command, "depends") == 0)
            {
                const char* source_path = next_token(arguments);
                const char* target_path = next_token(arguments);
                uint16_t relation = ATHENA_RESOURCE_DEPENDENCY_USES;
                if ((*source_path == '\0') || (*target_path == '\0'))
                {
                    status = ATHENA_STATUS_INVALID_ARGUMENT;
                }
                else
                {
                    if (*arguments != '\0')
                    {
                        const char* option = next_token(arguments);
                        if ((strcmp(option, "prefetch") != 0) || (*arguments != '\0'))
                        {
                            status = ATHENA_STATUS_INVALID_ARGUMENT;
                        }
                        else
                        {
                            relation = (uint16_t)(relation |
                                ATHENA_RESOURCE_DEPENDENCY_PREFETCH);
                        }
                    }
                    if (status == ATHENA_STATUS_SUCCESS)
                    {
                        status = resources.add(source_path, target_path, relation);
                    }
                }
            }
            else if (strcmp(command, "document") == 0)
            {
                if (*arguments == '\0')
                {
                    status = ATHENA_STATUS_INVALID_ARGUMENT;
                }
                else
                {
                    status = documents.start(arguments);
                }
            }
            else if (strcmp(command, "default-document") == 0)
            {
                if (*arguments == '\0')
                {
                    status = ATHENA_STATUS_INVALID_ARGUMENT;
                }
                else
                {
                    status = documents.set_default(arguments);
                }
            }
            else if (strcmp(command, "reference") == 0)
            {
                if (*arguments == '\0')
                {
                    status = ATHENA_STATUS_INVALID_ARGUMENT;
                }
                else
                {
                    status = documents.add_reference(arguments);
                }
            }
            else if (strcmp(command, "html5-comments") == 0)
            {
                if (comments_seen || (*arguments != '\0') ||
                    (config.html_profile != ATHENA_HTML_PROFILE_HTML_5_0))
                {
                    status = ATHENA_STATUS_INVALID_ARGUMENT;
                    break;
                }
                comments_seen = true;
#if !ATHENA_HTML50_COMMENTS_ENABLED
                status = ATHENA_STATUS_NOT_COMPILED;
#else
                config.optional_features[
                    ATHENA_FEATURE_HTML_5_0_COMMENTS / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.optional_features[
                        ATHENA_FEATURE_HTML_5_0_COMMENTS / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_HTML_5_0_COMMENTS %
                        ATHENA_FEATURE_BITS_PER_WORD)));
                config.package_flags = (uint16_t)(config.package_flags |
                    ATHENA_PACKAGE_HTML5_COMMENTS);
#endif
            }
            else if (strcmp(command, "html5-document-nodes") == 0)
            {
                if (document_nodes_seen || (*arguments != '\0') ||
                    (config.html_profile != ATHENA_HTML_PROFILE_HTML_5_0))
                {
                    status = ATHENA_STATUS_INVALID_ARGUMENT;
                    break;
                }
                document_nodes_seen = true;
#if !ATHENA_HTML50_DOCUMENT_NODES_ENABLED
                status = ATHENA_STATUS_NOT_COMPILED;
#else
                config.optional_features[
                    ATHENA_FEATURE_HTML_5_0_DOCUMENT_NODES / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.optional_features[
                        ATHENA_FEATURE_HTML_5_0_DOCUMENT_NODES / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_HTML_5_0_DOCUMENT_NODES %
                        ATHENA_FEATURE_BITS_PER_WORD)));
                config.package_flags = (uint16_t)(config.package_flags |
                    ATHENA_PACKAGE_HTML5_DOCUMENT_NODES);
#endif
            }
            else if (strcmp(command, "html5-scripting-off") == 0)
            {
                if (scripting_off_seen || (*arguments != '\0') ||
                    (config.html_profile != ATHENA_HTML_PROFILE_HTML_5_0))
                {
                    status = ATHENA_STATUS_INVALID_ARGUMENT;
                    break;
                }
                scripting_off_seen = true;
                scripting_off = true;
            }
            else if (strcmp(command, "html5-media") == 0)
            {
                if (media_seen || (*arguments != '\0') ||
                    (config.html_profile != ATHENA_HTML_PROFILE_HTML_5_0))
                {
                    status = ATHENA_STATUS_INVALID_ARGUMENT;
                    break;
                }
                media_seen = true;
#if !ATHENA_MEDIA_ENABLED
                status = ATHENA_STATUS_NOT_COMPILED;
#else
                config.optional_features[
                    ATHENA_FEATURE_HTML_5_0_MEDIA / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.optional_features[
                        ATHENA_FEATURE_HTML_5_0_MEDIA / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_HTML_5_0_MEDIA %
                        ATHENA_FEATURE_BITS_PER_WORD)));
#endif
            }
            else if (strcmp(command, "html5-controls") == 0)
            {
                if (controls_seen || (*arguments != '\0') ||
                    (config.html_profile != ATHENA_HTML_PROFILE_HTML_5_0))
                {
                    status = ATHENA_STATUS_INVALID_ARGUMENT;
                    break;
                }
                controls_seen = true;
#if !ATHENA_HTML50_CONTROLS_ENABLED
                status = ATHENA_STATUS_NOT_COMPILED;
#else
                config.optional_features[
                    ATHENA_FEATURE_HTML_5_0_CONTROLS / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.optional_features[
                        ATHENA_FEATURE_HTML_5_0_CONTROLS / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_HTML_5_0_CONTROLS %
                        ATHENA_FEATURE_BITS_PER_WORD)));
#endif
            }
            else if (strcmp(command, "css1-background") == 0)
            {
                if (background_seen || (*arguments != '\0') ||
                    (config.css_profile != ATHENA_CSS_PROFILE_LEVEL_1))
                {
                    status = ATHENA_STATUS_INVALID_ARGUMENT;
                    break;
                }
                background_seen = true;
#if !ATHENA_CSS1_BACKGROUND_ENABLED
                status = ATHENA_STATUS_NOT_COMPILED;
#else
                config.optional_features[
                    ATHENA_FEATURE_CSS_1_BACKGROUND / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.optional_features[
                        ATHENA_FEATURE_CSS_1_BACKGROUND / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_CSS_1_BACKGROUND %
                        ATHENA_FEATURE_BITS_PER_WORD)));
#endif
            }
            else if (strcmp(command, "css1-spacing") == 0)
            {
                if (spacing_seen || (*arguments != '\0') ||
                    (config.css_profile != ATHENA_CSS_PROFILE_LEVEL_1))
                {
                    status = ATHENA_STATUS_INVALID_ARGUMENT;
                    break;
                }
                spacing_seen = true;
#if !ATHENA_CSS1_SPACING_ENABLED
                status = ATHENA_STATUS_NOT_COMPILED;
#else
                config.optional_features[
                    ATHENA_FEATURE_CSS_1_SPACING / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.optional_features[
                        ATHENA_FEATURE_CSS_1_SPACING / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_CSS_1_SPACING %
                        ATHENA_FEATURE_BITS_PER_WORD)));
#endif
            }
            else if (strcmp(command, "css1-decoration") == 0)
            {
                if (decoration_seen || (*arguments != '\0') ||
                    (config.css_profile != ATHENA_CSS_PROFILE_LEVEL_1))
                {
                    status = ATHENA_STATUS_INVALID_ARGUMENT;
                    break;
                }
                decoration_seen = true;
#if !ATHENA_CSS1_DECORATION_ENABLED
                status = ATHENA_STATUS_NOT_COMPILED;
#else
                config.optional_features[
                    ATHENA_FEATURE_CSS_1_DECORATION / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.optional_features[
                        ATHENA_FEATURE_CSS_1_DECORATION / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_CSS_1_DECORATION %
                        ATHENA_FEATURE_BITS_PER_WORD)));
#endif
            }
            else if (strcmp(command, "css1-transform") == 0)
            {
                if (transform_seen || (*arguments != '\0') ||
                    (config.css_profile != ATHENA_CSS_PROFILE_LEVEL_1))
                {
                    status = ATHENA_STATUS_INVALID_ARGUMENT;
                    break;
                }
                transform_seen = true;
#if !ATHENA_CSS1_TRANSFORM_ENABLED
                status = ATHENA_STATUS_NOT_COMPILED;
#else
                config.optional_features[
                    ATHENA_FEATURE_CSS_1_TRANSFORM / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.optional_features[
                        ATHENA_FEATURE_CSS_1_TRANSFORM / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_CSS_1_TRANSFORM %
                        ATHENA_FEATURE_BITS_PER_WORD)));
#endif
            }
            else if (strcmp(command, "css1-align") == 0)
            {
                if (align_seen || (*arguments != '\0') ||
                    (config.css_profile != ATHENA_CSS_PROFILE_LEVEL_1))
                {
                    status = ATHENA_STATUS_INVALID_ARGUMENT;
                    break;
                }
                align_seen = true;
#if !ATHENA_CSS1_ALIGN_ENABLED
                status = ATHENA_STATUS_NOT_COMPILED;
#else
                config.optional_features[
                    ATHENA_FEATURE_CSS_1_ALIGN / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.optional_features[
                        ATHENA_FEATURE_CSS_1_ALIGN / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_CSS_1_ALIGN %
                        ATHENA_FEATURE_BITS_PER_WORD)));
#endif
            }
            else if (strcmp(command, "css1-indent") == 0)
            {
                if (indent_seen || (*arguments != '\0') ||
                    (config.css_profile != ATHENA_CSS_PROFILE_LEVEL_1))
                {
                    status = ATHENA_STATUS_INVALID_ARGUMENT;
                    break;
                }
                indent_seen = true;
#if !ATHENA_CSS1_INDENT_ENABLED
                status = ATHENA_STATUS_NOT_COMPILED;
#else
                config.optional_features[
                    ATHENA_FEATURE_CSS_1_INDENT / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.optional_features[
                        ATHENA_FEATURE_CSS_1_INDENT / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_CSS_1_INDENT %
                        ATHENA_FEATURE_BITS_PER_WORD)));
#endif
            }
            else if (strcmp(command, "css1-vertical-align") == 0)
            {
                if (vertical_align_seen || (*arguments != '\0') ||
                    (config.css_profile != ATHENA_CSS_PROFILE_LEVEL_1))
                {
                    status = ATHENA_STATUS_INVALID_ARGUMENT;
                    break;
                }
                vertical_align_seen = true;
#if !ATHENA_CSS1_VERTICAL_ALIGN_ENABLED
                status = ATHENA_STATUS_NOT_COMPILED;
#else
                config.optional_features[
                    ATHENA_FEATURE_CSS_1_VERTICAL_ALIGN / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.optional_features[
                        ATHENA_FEATURE_CSS_1_VERTICAL_ALIGN / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_CSS_1_VERTICAL_ALIGN %
                        ATHENA_FEATURE_BITS_PER_WORD)));
#endif
            }
            else if (strcmp(command, "css1-margin") == 0)
            {
                if (margin_seen || (*arguments != '\0') ||
                    (config.css_profile != ATHENA_CSS_PROFILE_LEVEL_1))
                {
                    status = ATHENA_STATUS_INVALID_ARGUMENT;
                    break;
                }
                margin_seen = true;
#if !ATHENA_CSS1_MARGIN_ENABLED
                status = ATHENA_STATUS_NOT_COMPILED;
#else
                config.optional_features[
                    ATHENA_FEATURE_CSS_1_MARGIN / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.optional_features[
                        ATHENA_FEATURE_CSS_1_MARGIN / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_CSS_1_MARGIN %
                        ATHENA_FEATURE_BITS_PER_WORD)));
#endif
            }
            else if (strcmp(command, "css1-padding") == 0)
            {
                if (padding_seen || (*arguments != '\0') ||
                    (config.css_profile != ATHENA_CSS_PROFILE_LEVEL_1))
                {
                    status = ATHENA_STATUS_INVALID_ARGUMENT;
                    break;
                }
                padding_seen = true;
#if !ATHENA_CSS1_PADDING_ENABLED
                status = ATHENA_STATUS_NOT_COMPILED;
#else
                config.optional_features[
                    ATHENA_FEATURE_CSS_1_PADDING / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.optional_features[
                        ATHENA_FEATURE_CSS_1_PADDING / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_CSS_1_PADDING %
                        ATHENA_FEATURE_BITS_PER_WORD)));
#endif
            }
            else if (strcmp(command, "css1-border-width") == 0)
            {
                if (border_seen || (*arguments != '\0') ||
                    (config.css_profile != ATHENA_CSS_PROFILE_LEVEL_1))
                {
                    status = ATHENA_STATUS_INVALID_ARGUMENT;
                    break;
                }
                border_seen = true;
#if !ATHENA_CSS1_BORDER_WIDTH_ENABLED
                status = ATHENA_STATUS_NOT_COMPILED;
#else
                config.optional_features[
                    ATHENA_FEATURE_CSS_1_BORDER_WIDTH / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.optional_features[
                        ATHENA_FEATURE_CSS_1_BORDER_WIDTH / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_CSS_1_BORDER_WIDTH %
                        ATHENA_FEATURE_BITS_PER_WORD)));
#endif
            }
            else if (strcmp(command, "css1-border-color") == 0)
            {
                if (border_color_seen || (*arguments != '\0') ||
                    (config.css_profile != ATHENA_CSS_PROFILE_LEVEL_1))
                {
                    status = ATHENA_STATUS_INVALID_ARGUMENT;
                    break;
                }
                border_color_seen = true;
#if !ATHENA_CSS1_BORDER_COLOR_ENABLED
                status = ATHENA_STATUS_NOT_COMPILED;
#else
                config.optional_features[
                    ATHENA_FEATURE_CSS_1_BORDER_COLOR / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.optional_features[
                        ATHENA_FEATURE_CSS_1_BORDER_COLOR / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_CSS_1_BORDER_COLOR %
                        ATHENA_FEATURE_BITS_PER_WORD)));
#endif
            }
            else if (strcmp(command, "css1-border-style") == 0)
            {
                if (border_style_seen || (*arguments != '\0') ||
                    (config.css_profile != ATHENA_CSS_PROFILE_LEVEL_1))
                {
                    status = ATHENA_STATUS_INVALID_ARGUMENT;
                    break;
                }
                border_style_seen = true;
#if !ATHENA_CSS1_BORDER_STYLE_ENABLED || !ATHENA_CSS1_BORDER_WIDTH_ENABLED
                status = ATHENA_STATUS_NOT_COMPILED;
#else
                feature_extensions.words[(ATHENA_FEATURE_CSS_1_BORDER_STYLE -
                    ATHENA_FEATURE_EXTENSION_BASE) / ATHENA_FEATURE_BITS_PER_WORD] |=
                    (uint16_t)((uint16_t)1u << ((ATHENA_FEATURE_CSS_1_BORDER_STYLE -
                    ATHENA_FEATURE_EXTENSION_BASE) % ATHENA_FEATURE_BITS_PER_WORD));
#endif
            }
            else if (strcmp(command, "css1-border-shorthand") == 0)
            {
                if (border_shorthand_seen || (*arguments != '\0') ||
                    (config.css_profile != ATHENA_CSS_PROFILE_LEVEL_1))
                {
                    status = ATHENA_STATUS_INVALID_ARGUMENT;
                    break;
                }
                border_shorthand_seen = true;
#if !ATHENA_CSS1_BORDER_SHORTHAND_ENABLED || !ATHENA_CSS1_BORDER_STYLE_ENABLED || \
    !ATHENA_CSS1_BORDER_COLOR_ENABLED || !ATHENA_CSS1_BORDER_WIDTH_ENABLED
                status = ATHENA_STATUS_NOT_COMPILED;
#else
                config.optional_features[ATHENA_FEATURE_CSS_1_BORDER_WIDTH /
                    ATHENA_FEATURE_BITS_PER_WORD] |= (uint16_t)((uint16_t)1u <<
                    (ATHENA_FEATURE_CSS_1_BORDER_WIDTH % ATHENA_FEATURE_BITS_PER_WORD));
                config.optional_features[ATHENA_FEATURE_CSS_1_BORDER_COLOR /
                    ATHENA_FEATURE_BITS_PER_WORD] |= (uint16_t)((uint16_t)1u <<
                    (ATHENA_FEATURE_CSS_1_BORDER_COLOR % ATHENA_FEATURE_BITS_PER_WORD));
                feature_extensions.words[(ATHENA_FEATURE_CSS_1_BORDER_STYLE -
                    ATHENA_FEATURE_EXTENSION_BASE) / ATHENA_FEATURE_BITS_PER_WORD] |=
                    (uint16_t)((uint16_t)1u << ((ATHENA_FEATURE_CSS_1_BORDER_STYLE -
                    ATHENA_FEATURE_EXTENSION_BASE) % ATHENA_FEATURE_BITS_PER_WORD));
                feature_extensions.words[(ATHENA_FEATURE_CSS_1_BORDER_SHORTHAND -
                    ATHENA_FEATURE_EXTENSION_BASE) / ATHENA_FEATURE_BITS_PER_WORD] |=
                    (uint16_t)((uint16_t)1u << ((ATHENA_FEATURE_CSS_1_BORDER_SHORTHAND -
                    ATHENA_FEATURE_EXTENSION_BASE) % ATHENA_FEATURE_BITS_PER_WORD));
#endif
            }
            else if (strcmp(command, "css1-display") == 0)
            {
                if (display_seen || (*arguments != '\0') ||
                    (config.css_profile != ATHENA_CSS_PROFILE_LEVEL_1))
                {
                    status = ATHENA_STATUS_INVALID_ARGUMENT;
                    break;
                }
                display_seen = true;
#if !ATHENA_CSS1_DISPLAY_ENABLED
                status = ATHENA_STATUS_NOT_COMPILED;
#else
                feature_extensions.words[(ATHENA_FEATURE_CSS_1_DISPLAY -
                    ATHENA_FEATURE_EXTENSION_BASE) / ATHENA_FEATURE_BITS_PER_WORD] |=
                    (uint16_t)((uint16_t)1u << ((ATHENA_FEATURE_CSS_1_DISPLAY -
                    ATHENA_FEATURE_EXTENSION_BASE) % ATHENA_FEATURE_BITS_PER_WORD));
#endif
            }
            else if (strcmp(command, "css1-float") == 0)
            {
                if (float_seen || (*arguments != '\0') ||
                    (config.css_profile != ATHENA_CSS_PROFILE_LEVEL_1))
                {
                    status = ATHENA_STATUS_INVALID_ARGUMENT;
                    break;
                }
                float_seen = true;
#if !ATHENA_CSS1_FLOAT_ENABLED
                status = ATHENA_STATUS_NOT_COMPILED;
#else
                feature_extensions.words[(ATHENA_FEATURE_CSS_1_FLOAT -
                    ATHENA_FEATURE_EXTENSION_BASE) / ATHENA_FEATURE_BITS_PER_WORD] |=
                    (uint16_t)((uint16_t)1u << ((ATHENA_FEATURE_CSS_1_FLOAT -
                    ATHENA_FEATURE_EXTENSION_BASE) % ATHENA_FEATURE_BITS_PER_WORD));
#endif
            }
            else if (strcmp(command, "css1-list-style") == 0)
            {
                if (list_style_seen || (*arguments != '\0') ||
                    (config.css_profile != ATHENA_CSS_PROFILE_LEVEL_1))
                {
                    status = ATHENA_STATUS_INVALID_ARGUMENT;
                    break;
                }
                list_style_seen = true;
#if !ATHENA_CSS1_LIST_STYLE_ENABLED
                status = ATHENA_STATUS_NOT_COMPILED;
#else
                feature_extensions.words[(ATHENA_FEATURE_CSS_1_LIST_STYLE -
                    ATHENA_FEATURE_EXTENSION_BASE) / ATHENA_FEATURE_BITS_PER_WORD] |=
                    (uint16_t)((uint16_t)1u << ((ATHENA_FEATURE_CSS_1_LIST_STYLE -
                    ATHENA_FEATURE_EXTENSION_BASE) % ATHENA_FEATURE_BITS_PER_WORD));
#endif
            }
            else if (strcmp(command, "css1-box-size") == 0)
            {
                if (box_size_seen || (*arguments != '\0') ||
                    (config.css_profile != ATHENA_CSS_PROFILE_LEVEL_1))
                {
                    status = ATHENA_STATUS_INVALID_ARGUMENT;
                    break;
                }
                box_size_seen = true;
#if !ATHENA_CSS1_BOX_SIZE_ENABLED
                status = ATHENA_STATUS_NOT_COMPILED;
#else
                feature_extensions.words[(ATHENA_FEATURE_CSS_1_BOX_SIZE -
                    ATHENA_FEATURE_EXTENSION_BASE) / ATHENA_FEATURE_BITS_PER_WORD] |=
                    (uint16_t)((uint16_t)1u << ((ATHENA_FEATURE_CSS_1_BOX_SIZE -
                    ATHENA_FEATURE_EXTENSION_BASE) % ATHENA_FEATURE_BITS_PER_WORD));
#endif
            }
            else if (strcmp(command, "css1-white-space") == 0)
            {
                if (white_space_seen || (*arguments != '\0') ||
                    (config.css_profile != ATHENA_CSS_PROFILE_LEVEL_1))
                {
                    status = ATHENA_STATUS_INVALID_ARGUMENT;
                    break;
                }
                white_space_seen = true;
#if !ATHENA_CSS1_WHITE_SPACE_ENABLED
                status = ATHENA_STATUS_NOT_COMPILED;
#else
                feature_extensions.words[(ATHENA_FEATURE_CSS_1_WHITE_SPACE -
                    ATHENA_FEATURE_EXTENSION_BASE) / ATHENA_FEATURE_BITS_PER_WORD] |=
                    (uint16_t)((uint16_t)1u << ((ATHENA_FEATURE_CSS_1_WHITE_SPACE -
                    ATHENA_FEATURE_EXTENSION_BASE) % ATHENA_FEATURE_BITS_PER_WORD));
#endif
            }
            else if (strcmp(command, "css1-cascade") == 0)
            {
                if (cascade_seen || (*arguments != '\0') ||
                    (config.css_profile != ATHENA_CSS_PROFILE_LEVEL_1))
                {
                    status = ATHENA_STATUS_INVALID_ARGUMENT;
                    break;
                }
                cascade_seen = true;
#if !ATHENA_CSS1_CASCADE_ENABLED
                status = ATHENA_STATUS_NOT_COMPILED;
#else
                feature_extensions.words[(ATHENA_FEATURE_CSS_1_CASCADE -
                    ATHENA_FEATURE_EXTENSION_BASE) / ATHENA_FEATURE_BITS_PER_WORD] |=
                    (uint16_t)((uint16_t)1u << ((ATHENA_FEATURE_CSS_1_CASCADE -
                    ATHENA_FEATURE_EXTENSION_BASE) % ATHENA_FEATURE_BITS_PER_WORD));
#endif
            }
            else if (strcmp(command, "css1-color") == 0)
            {
                if (color_seen || (*arguments != '\0') ||
                    (config.css_profile != ATHENA_CSS_PROFILE_LEVEL_1))
                {
                    status = ATHENA_STATUS_INVALID_ARGUMENT;
                    break;
                }
                color_seen = true;
#if !ATHENA_CSS1_COLOR_ENABLED
                status = ATHENA_STATUS_NOT_COMPILED;
#else
                config.optional_features[
                    ATHENA_FEATURE_CSS_1_COLOR / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.optional_features[
                        ATHENA_FEATURE_CSS_1_COLOR / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_CSS_1_COLOR %
                        ATHENA_FEATURE_BITS_PER_WORD)));
#endif
            }
            else if (strcmp(command, "html53-delta") == 0)
            {
                if (html53_seen || (*arguments != '\0') ||
                    (config.html_profile != ATHENA_HTML_PROFILE_HTML_5_3))
                {
                    status = ATHENA_STATUS_INVALID_ARGUMENT;
                    break;
                }
                html53_seen = true;
#if !ATHENA_HTML53_ENABLED
                status = ATHENA_STATUS_NOT_COMPILED;
#else
                static const uint16_t features[] = {
                    ATHENA_FEATURE_HTML_5_0, ATHENA_FEATURE_HTML_5_1,
                    ATHENA_FEATURE_HTML_5_2, ATHENA_FEATURE_HTML_5_3
                };
                for (uint16_t index = 0u; index < sizeof(features) / sizeof(features[0]); ++index)
                {
                    const uint16_t feature = features[index];
                    config.optional_features[feature / ATHENA_FEATURE_BITS_PER_WORD] =
                        (uint16_t)(config.optional_features[feature / ATHENA_FEATURE_BITS_PER_WORD] |
                        (uint16_t)((uint16_t)1u << (feature % ATHENA_FEATURE_BITS_PER_WORD)));
                }
#endif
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
            status = documents.finalize(sources, config);
            if (status == ATHENA_STATUS_SUCCESS)
            {
                status = resources.finalize(sources);
            }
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
                (items.reserve(10u) == ATHENA_STATUS_SUCCESS);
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

        uint16_t find(uint16_t id) const ATHENA_NOEXCEPT
        {
            for (uint16_t index = 0u; index < items.size(); ++index)
            {
                if (items[index].section.id == id)
                {
                    return index;
                }
            }
            return items.size();
        }

        void sort() ATHENA_NOEXCEPT
        {
            for (uint16_t index = 1u; index < items.size(); ++index)
            {
                const athena_bake_section_input_t value = items[index];
                uint16_t position = index;
                while ((position != 0u) &&
                    (items[position - 1u].section.id > value.section.id))
                {
                    items[position] = items[position - 1u];
                    --position;
                }
                items[position] = value;
            }
        }

        athena::vector<athena_bake_section_input_t> items;

    private:
        athena::memory_resource* memory_;
        bool ready_;
    };

    class semantic_chunk_output
    {
    public:
        explicit semantic_chunk_output(athena::memory_resource& memory)
            ATHENA_NOEXCEPT : chunks(memory), bytes(memory), byte_size_(0u), ready_(false)
        {
            ready_ = chunks.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                bytes.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                chunks.reserve(64u) == ATHENA_STATUS_SUCCESS &&
                bytes.reserve_chunks(64u) == ATHENA_STATUS_SUCCESS;
            for (uint16_t index = 0u; ready_ && index < 16u; ++index)
                ready_ = append(0u) == ATHENA_STATUS_SUCCESS;
        }

        bool ready() const ATHENA_NOEXCEPT
        {
            return ready_;
        }

        athena_status_t append(uint8_t value) ATHENA_NOEXCEPT
        {
            const athena_status_t status = bytes.push_back(value);
            if (status == ATHENA_STATUS_SUCCESS) ++byte_size_;
            return status;
        }

        athena_status_t add_section(section_storage& sections, uint16_t id,
            uint16_t stride, uint16_t record_count, uint16_t alignment,
            const void* data, uint32_t byte_size, uint32_t chunk_bytes,
            bool byte_range) ATHENA_NOEXCEPT
        {
            if (!ready_ || (stride == 0u) || (chunk_bytes == 0u) ||
                (alignment == 0u) || (byte_size != 0u && data == 0))
            {
                return ATHENA_STATUS_INVALID_ARGUMENT;
            }
            if ((!byte_range && (chunk_bytes < stride)) ||
                (byte_range && byte_size > 65535u))
            {
                return ATHENA_STATUS_INVALID_ARGUMENT;
            }
            const uint16_t section_chunks = byte_size == 0u ? 0u :
                byte_range ? (uint16_t)(byte_size / chunk_bytes +
                    (byte_size % chunk_bytes != 0u ? 1u : 0u)) :
                (uint16_t)(record_count / (chunk_bytes / stride) +
                    (record_count % (chunk_bytes / stride) != 0u ? 1u : 0u));
            const uint16_t stored_stride = byte_range && byte_size != 0u ?
                (uint16_t)(byte_size / section_chunks +
                    (byte_size % section_chunks != 0u ? 1u : 0u)) : stride;
            const uint16_t flags = (uint16_t)(ATHENA_PACKAGE_SECTION_EXTERNAL |
                (section_chunks != 0u ?
                    (uint16_t)ATHENA_PACKAGE_SECTION_CHUNKED : (uint16_t)0u));
            const uint16_t count = byte_range ? section_chunks : record_count;
            const uint32_t stored_size = byte_range ?
                (uint32_t)stored_stride * section_chunks : byte_size;
            athena_status_t status = sections.add(id, flags, stored_stride, stored_size,
                count, section_chunks, alignment);
            if (status != ATHENA_STATUS_SUCCESS)
            {
                return status;
            }
            while ((byte_size_ % alignment) != 0u)
            {
                status = append(0u);
                if (status != ATHENA_STATUS_SUCCESS)
                {
                    return status;
                }
            }
            const uint16_t section_index = sections.find(id);
            sections.items[section_index].section.offset = byte_size_;
            if (!byte_range && (byte_size != (uint32_t)stride * record_count))
            {
                return ATHENA_STATUS_INVALID_ARGUMENT;
            }
            uint32_t cursor = 0u;
            uint16_t first_record = 0u;
            while (cursor < byte_size)
            {
                const uint32_t remaining = byte_size - cursor;
                const uint32_t current = byte_range ?
                    (remaining < stored_stride ? remaining : stored_stride) :
                    (remaining < chunk_bytes ? remaining :
                        (chunk_bytes / stride) * stride);
                const uint32_t stored_current = byte_range ? stored_stride : current;
                athena_semantic_chunk_t chunk;
                chunk.offset = byte_size_;
                chunk.size = stored_current;
                chunk.section_id = id;
                chunk.first_record = byte_range ? 0u : first_record;
                chunk.record_count = byte_range ? 0u :
                    (uint16_t)(current / stride);
                chunk.flags = byte_range ?
                    (uint16_t)ATHENA_SEMANTIC_CHUNK_BYTE_RANGE : 0u;
                status = chunks.push_back(chunk);
                if (status != ATHENA_STATUS_SUCCESS)
                {
                    return status;
                }
                const uint8_t* source = static_cast<const uint8_t*>(data) + cursor;
                for (uint32_t index = 0u; index < current; ++index)
                {
                    status = append(source[index]);
                    if (status != ATHENA_STATUS_SUCCESS)
                    {
                        return status;
                    }
                }
                for (uint32_t index = current; index < stored_current; ++index)
                {
                    status = append(0u);
                    if (status != ATHENA_STATUS_SUCCESS)
                    {
                        return status;
                    }
                }
                cursor += current;
                first_record = (uint16_t)(first_record + current / stride);
            }
            return ATHENA_STATUS_SUCCESS;
        }

        athena_chunk_file_header_t header() const ATHENA_NOEXCEPT
        {
            athena_chunk_file_header_t header;
            memset(&header, 0, sizeof(header));
            header.magic[0] = (uint8_t)'A';
            header.magic[1] = (uint8_t)'T';
            header.magic[2] = (uint8_t)'C';
            header.magic[3] = (uint8_t)'H';
            header.format_version = (uint16_t)ATHENA_CHUNK_FILE_VERSION;
            header.chunk_count = chunks.size();
            header.payload_size = byte_size_ - 16u;
            return header;
        }

        athena_status_t write(athena::memory_resource& memory, const char* path) const
            ATHENA_NOEXCEPT;

        athena::vector<athena_semantic_chunk_t> chunks;
        athena::chunked_vector<uint8_t> bytes;

    private:
        uint32_t byte_size_;
        bool ready_;
    };

    void byte_layout(uint32_t bytes, uint16_t& stride, uint32_t& stored_bytes,
        uint16_t& count, uint16_t& chunks, uint16_t& flags) ATHENA_NOEXCEPT;

    struct css1_font_shorthand_parts
    {
        uint32_t size_begin;
        uint32_t size_size;
        uint32_t line_height_begin;
        uint32_t line_height_size;
        uint32_t family_begin;
        uint32_t family_size;
        uint16_t style;
        uint16_t variant;
        uint16_t weight;
        uint8_t relative_weight;
        uint8_t has_line_height;
    };

    /* Semantic baking is an offline, explicitly enabled operation. Indices are
     * stable while parsing; the final string-table permutation remaps them once. */
    class semantic_builder
    {
        friend class layout_builder;
        friend class paint_builder;

        struct string_lookup_entry
        {
            uint32_t offset;
            uint16_t size;
            uint16_t id;
        };

        athena::vector<athena_interned_string_t> strings_;
        athena::vector<string_lookup_entry> string_lookup_;
        athena::vector<uint16_t> remap_;
        athena::vector<athena_interned_string_t> sorted_strings_;
        athena::vector<uint8_t> pool_;
        athena::vector<uint8_t> scratch_;
        athena::vector<uint8_t> encoding_scratch_;
        athena::vector<uint8_t> html20_normalized_;
        athena::vector<athena_dom_node_t> nodes_;
        athena::vector<athena_dom_attribute_t> attributes_;
        athena::vector<athena_dom_id_lookup_t> id_lookup_;
        athena::vector<athena_dom_doctype_t> doctypes_;
        athena::vector<athena_css_rule_t> rules_;
        athena::vector<athena_css_selector_part_t> parts_;
        athena::vector<athena_css_declaration_t> declarations_;
        athena::vector<athena_css_lookup_t> lookup_;
        athena::vector<uint16_t> classes_;
        uint8_t css_parsed_[256];
        const source_collection* css_sources_ = 0;
        uint8_t css1_cascade_ = 0u;
        uint16_t html_profile_;
        uint8_t html20_mode_;
        bool html5_comments_ = false;
        bool html5_document_nodes_ = false;
        bool html5_scripting_ = true;
        uint16_t cell_marker_table_ = 0u;
        bool fostered_anchor_ = false;
        char html5_fragment_context_[16];
        bool xhtml_case_sensitive_;
        bool ready_;

        static uint8_t fold(uint8_t value) ATHENA_NOEXCEPT
        {
            return (value >= (uint8_t)'A' && value <= (uint8_t)'Z') ?
                (uint8_t)(value + 32u) : value;
        }

        static bool space(uint8_t value) ATHENA_NOEXCEPT
        {
            return value == (uint8_t)' ' || value == (uint8_t)'\t' ||
                value == (uint8_t)'\r' || value == (uint8_t)'\n' ||
                value == (uint8_t)'\f';
        }

        static bool name_start(uint8_t value) ATHENA_NOEXCEPT
        {
            return (value >= (uint8_t)'a' && value <= (uint8_t)'z') ||
                (value >= (uint8_t)'A' && value <= (uint8_t)'Z') ||
                value == (uint8_t)'_' || value == (uint8_t)'-' || value >= 0x80u;
        }

        static bool name_byte(uint8_t value) ATHENA_NOEXCEPT
        {
            return name_start(value) ||
                (value >= (uint8_t)'0' && value <= (uint8_t)'9') ||
                value == (uint8_t)':';
        }

        static bool equal_literal(const uint8_t* data, uint32_t size,
            const char* literal, uint32_t literal_size, bool fold_case = false)
            ATHENA_NOEXCEPT
        {
            if (size != literal_size)
            {
                return false;
            }
            for (uint32_t index = 0u; index < size; ++index)
            {
                const uint8_t left = fold_case ? fold(data[index]) : data[index];
                const uint8_t right = fold_case ? fold((uint8_t)literal[index]) : (uint8_t)literal[index];
                if (left != right)
                {
                    return false;
                }
            }
            return true;
        }

        int compare_bytes(const uint8_t* left, uint16_t left_size,
            const uint8_t* right, uint32_t right_size, bool fold_case) const
            ATHENA_NOEXCEPT
        {
            const uint32_t count = left_size < right_size ? left_size : right_size;
            for (uint32_t index = 0u; index < count; ++index)
            {
                const uint8_t a = fold_case ? fold(left[index]) : left[index];
                const uint8_t b = fold_case ? fold(right[index]) : right[index];
                if (a != b)
                {
                    return a < b ? -1 : 1;
                }
            }
            return left_size < right_size ? -1 : (left_size > right_size ? 1 : 0);
        }

        const uint8_t* bytes(const athena_interned_string_t& record) const
            ATHENA_NOEXCEPT
        {
            return pool_.data() != 0 ? pool_.data() + record.offset : 0;
        }

        int compare_normalized(const uint8_t* left, uint16_t left_size,
            const uint8_t* right, uint32_t right_size, bool fold_right) const
            ATHENA_NOEXCEPT
        {
            const uint32_t count = left_size < right_size ? left_size : right_size;
            for (uint32_t index = 0u; index < count; ++index)
            {
                const uint8_t a = left[index];
                const uint8_t b = fold_right ? fold(right[index]) : right[index];
                if (a != b)
                {
                    return a < b ? -1 : 1;
                }
            }
            return left_size < right_size ? -1 : (left_size > right_size ? 1 : 0);
        }

        int compare_ids(uint16_t left, uint16_t right) const ATHENA_NOEXCEPT
        {
            const athena_interned_string_t& a = strings_[left];
            const athena_interned_string_t& b = strings_[right];
            const int order = compare_bytes(bytes(a), a.size, bytes(b), b.size, false);
            return order != 0 ? order : (left < right ? -1 : (left > right ? 1 : 0));
        }

        athena_status_t intern(const uint8_t* data, uint32_t size, bool fold_case,
            uint16_t* id) ATHENA_NOEXCEPT
        {
            if ((id == 0) || (data == 0 && size != 0u) || (size > 65535u) ||
                !athena_text_view_is_valid_utf8(
                    athena_text_view_make((const char*)data, size)))
            {
                return ATHENA_STATUS_INVALID_ARGUMENT;
            }
            uint32_t left = 0u;
            uint32_t right = string_lookup_.size();
            while (left < right)
            {
                const uint32_t middle = left + (right - left) / 2u;
                const string_lookup_entry& entry = string_lookup_[(uint16_t)middle];
                const int order = compare_normalized(bytes(strings_[entry.id]),
                    entry.size, data, size, fold_case);
                if (order < 0)
                {
                    left = middle + 1u;
                }
                else
                {
                    right = middle;
                }
            }
            const uint16_t insert_at = (uint16_t)left;
            if ((insert_at != string_lookup_.size()) &&
                (compare_normalized(bytes(strings_[string_lookup_[insert_at].id]),
                     string_lookup_[insert_at].size, data, size, fold_case) == 0))
            {
                *id = string_lookup_[insert_at].id;
                return ATHENA_STATUS_SUCCESS;
            }
            if ((strings_.size() == 65535u) ||
                (size > 65535u - pool_.size()))
            {
                return ATHENA_STATUS_OUT_OF_MEMORY;
            }
            const uint16_t old_pool_size = pool_.size();
            for (uint32_t index = 0u; index < size; ++index)
            {
                const athena_status_t status = pool_.push_back(
                    fold_case ? fold(data[index]) : data[index]);
                if (status != ATHENA_STATUS_SUCCESS)
                {
                    (void)pool_.resize(old_pool_size);
                    return status;
                }
            }
            athena_interned_string_t record;
            record.offset = old_pool_size;
            record.size = (uint16_t)size;
            record.reserved = 0u;
            const uint16_t new_id = strings_.size();
            athena_status_t status = strings_.push_back(record);
            if (status == ATHENA_STATUS_SUCCESS)
            {
                string_lookup_entry entry;
                entry.offset = record.offset;
                entry.size = record.size;
                entry.id = new_id;
                status = string_lookup_.push_back(entry);
                if (status == ATHENA_STATUS_SUCCESS)
                {
                    for (uint16_t index = (uint16_t)(string_lookup_.size() - 1u);
                         index > insert_at; --index)
                    {
                        string_lookup_[index] = string_lookup_[index - 1u];
                    }
                    string_lookup_[insert_at] = entry;
                    *id = new_id;
                    return ATHENA_STATUS_SUCCESS;
                }
            }
            (void)strings_.resize(new_id);
            (void)pool_.resize(old_pool_size);
            return status != ATHENA_STATUS_SUCCESS ? status :
                (athena_status_t)ATHENA_STATUS_OUT_OF_MEMORY;
        }

        athena_status_t append_scratch(const uint8_t* data, uint32_t size)
            ATHENA_NOEXCEPT
        {
            for (uint32_t index = 0u; index < size; ++index)
            {
                const athena_status_t status = scratch_.push_back(data[index]);
                if (status != ATHENA_STATUS_SUCCESS)
                {
                    return status;
                }
            }
            return ATHENA_STATUS_SUCCESS;
        }

        athena_status_t append_codepoint(uint32_t codepoint) ATHENA_NOEXCEPT
        {
            uint8_t bytes[4];
            uint16_t size = 0u;
            if ((codepoint == 0u) || (codepoint > 0x10FFFFu) ||
                (codepoint >= 0xD800u && codepoint <= 0xDFFFu))
            {
                codepoint = 0xFFFDu;
            }
            if (codepoint <= 0x7Fu)
            {
                bytes[0] = (uint8_t)codepoint;
                size = 1u;
            }
            else if (codepoint <= 0x7FFu)
            {
                bytes[0] = (uint8_t)(0xC0u | (codepoint >> 6u));
                bytes[1] = (uint8_t)(0x80u | (codepoint & 0x3Fu));
                size = 2u;
            }
            else if (codepoint <= 0xFFFFu)
            {
                bytes[0] = (uint8_t)(0xE0u | (codepoint >> 12u));
                bytes[1] = (uint8_t)(0x80u | ((codepoint >> 6u) & 0x3Fu));
                bytes[2] = (uint8_t)(0x80u | (codepoint & 0x3Fu));
                size = 3u;
            }
            else
            {
                bytes[0] = (uint8_t)(0xF0u | (codepoint >> 18u));
                bytes[1] = uint8_t(0x80u | ((codepoint >> 12u) & 0x3Fu));
                bytes[2] = uint8_t(0x80u | ((codepoint >> 6u) & 0x3Fu));
                bytes[3] = uint8_t(0x80u | (codepoint & 0x3Fu));
                size = 4u;
            }
            return append_scratch(bytes, size);
        }

        bool html1_entity(const uint8_t* name, uint32_t size,
            uint32_t* codepoint) const ATHENA_NOEXCEPT
        {
            struct named_entity { const char* name; uint32_t codepoint; };
            static const named_entity entities[] = {
                {"AElig", 198u}, {"Aacute", 193u}, {"Acirc", 194u}, {"Agrave", 192u},
                {"Aring", 197u}, {"Atilde", 195u}, {"Auml", 196u}, {"Ccedil", 199u},
                {"ETH", 208u}, {"Eacute", 201u}, {"Ecirc", 202u}, {"Egrave", 200u},
                {"Euml", 203u}, {"Iacute", 205u}, {"Icirc", 206u}, {"Igrave", 204u},
                {"Iuml", 207u}, {"Ntilde", 209u}, {"Oacute", 211u}, {"Ocirc", 212u},
                {"Ograve", 210u}, {"Oslash", 216u}, {"Otilde", 213u}, {"Ouml", 214u},
                {"THORN", 222u}, {"Uacute", 218u}, {"Ucirc", 219u}, {"Ugrave", 217u},
                {"Uuml", 220u}, {"Yacute", 221u}, {"aacute", 225u}, {"acirc", 226u},
                {"aelig", 230u}, {"agrave", 224u}, {"amp", 38u}, {"aring", 229u},
                {"atilde", 227u}, {"auml", 228u}, {"ccedil", 231u}, {"eacute", 233u},
                {"ecirc", 234u}, {"egrave", 232u}, {"eth", 240u}, {"euml", 235u},
                {"gt", 62u}, {"iacute", 237u}, {"icirc", 238u}, {"igrave", 236u},
                {"iuml", 239u}, {"lt", 60u}, {"ntilde", 241u}, {"oacute", 243u},
                {"ocirc", 244u}, {"ograve", 242u}, {"oslash", 248u}, {"otilde", 245u},
                {"ouml", 246u}, {"szlig", 223u}, {"thorn", 254u}, {"uacute", 250u},
                {"ucirc", 251u}, {"ugrave", 249u}, {"uuml", 252u}, {"yacute", 253u},
                {"yuml", 255u}
            };
            for (uint16_t index = 0u; index < sizeof(entities) / sizeof(entities[0]); ++index)
            {
                if (equal_literal(name, size, entities[index].name,
                    (uint32_t)strlen(entities[index].name)))
                {
                    *codepoint = entities[index].codepoint;
                    return true;
                }
            }
            return false;
        }

        bool html32_entity(const uint8_t* name, uint32_t size,
            uint32_t* codepoint) const ATHENA_NOEXCEPT
        {
            struct named_entity { const char* name; uint8_t codepoint; };
            static const named_entity entities[] = {
                {"nbsp", 160u}, {"iexcl", 161u}, {"cent", 162u}, {"pound", 163u},
                {"curren", 164u}, {"yen", 165u}, {"brvbar", 166u}, {"sect", 167u},
                {"uml", 168u}, {"copy", 169u}, {"ordf", 170u}, {"laquo", 171u},
                {"not", 172u}, {"shy", 173u}, {"reg", 174u}, {"macr", 175u},
                {"deg", 176u}, {"plusmn", 177u}, {"sup2", 178u}, {"sup3", 179u},
                {"acute", 180u}, {"micro", 181u}, {"para", 182u}, {"middot", 183u},
                {"cedil", 184u}, {"sup1", 185u}, {"ordm", 186u}, {"raquo", 187u},
                {"frac14", 188u}, {"frac12", 189u}, {"frac34", 190u}, {"iquest", 191u},
                {"times", 215u}, {"divide", 247u}
            };
            for (uint16_t index = 0u; index < sizeof(entities) / sizeof(entities[0]); ++index)
                if (equal_literal(name, size, entities[index].name,
                    (uint32_t)strlen(entities[index].name)))
                {
                    *codepoint = entities[index].codepoint;
                    return true;
                }
            return false;
        }

        bool xhtml_entity(const uint8_t* name, uint32_t size, uint32_t* codepoint) const
            ATHENA_NOEXCEPT
        {
            struct entity { const char* name; uint16_t codepoint; };
            static const entity entities[] = {
                {"Alpha", 913u}, {"Beta", 914u}, {"Chi", 935u}, {"Dagger", 8225u},
                {"Delta", 916u}, {"Epsilon", 917u}, {"Eta", 919u}, {"Gamma", 915u},
                {"Iota", 921u}, {"Kappa", 922u}, {"Lambda", 923u}, {"Mu", 924u},
                {"Nu", 925u}, {"OElig", 338u}, {"Omega", 937u}, {"Omicron", 927u},
                {"Phi", 934u}, {"Pi", 928u}, {"Prime", 8243u}, {"Psi", 936u},
                {"Rho", 929u}, {"Scaron", 352u}, {"Sigma", 931u}, {"Tau", 932u},
                {"Theta", 920u}, {"Upsilon", 933u}, {"Xi", 926u}, {"Yuml", 376u},
                {"Zeta", 918u}, {"alefsym", 8501u}, {"alpha", 945u}, {"and", 8743u},
                {"ang", 8736u}, {"asymp", 8776u}, {"bdquo", 8222u}, {"beta", 946u},
                {"bull", 8226u}, {"cap", 8745u}, {"chi", 967u}, {"circ", 710u},
                {"clubs", 9827u}, {"cong", 8773u}, {"crarr", 8629u}, {"cup", 8746u},
                {"dArr", 8659u}, {"dagger", 8224u}, {"darr", 8595u}, {"delta", 948u},
                {"diams", 9830u}, {"empty", 8709u}, {"emsp", 8195u}, {"ensp", 8194u},
                {"epsilon", 949u}, {"equiv", 8801u}, {"eta", 951u}, {"euro", 8364u},
                {"exist", 8707u}, {"fnof", 402u}, {"forall", 8704u}, {"frasl", 8260u},
                {"gamma", 947u}, {"ge", 8805u}, {"hArr", 8660u}, {"harr", 8596u},
                {"hearts", 9829u}, {"hellip", 8230u}, {"image", 8465u}, {"infin", 8734u},
                {"int", 8747u}, {"iota", 953u}, {"isin", 8712u}, {"kappa", 954u},
                {"lArr", 8656u}, {"lambda", 955u}, {"lang", 9001u}, {"larr", 8592u},
                {"lceil", 8968u}, {"ldquo", 8220u}, {"le", 8804u}, {"lfloor", 8970u},
                {"lowast", 8727u}, {"loz", 9674u}, {"lrm", 8206u}, {"lsaquo", 8249u},
                {"lsquo", 8216u}, {"mdash", 8212u}, {"minus", 8722u}, {"mu", 956u},
                {"nabla", 8711u}, {"ndash", 8211u}, {"ne", 8800u}, {"ni", 8715u},
                {"notin", 8713u}, {"nsub", 8836u}, {"nu", 957u}, {"oelig", 339u},
                {"oline", 8254u}, {"omega", 969u}, {"omicron", 959u}, {"oplus", 8853u},
                {"or", 8744u}, {"otimes", 8855u}, {"part", 8706u}, {"permil", 8240u},
                {"perp", 8869u}, {"phi", 966u}, {"pi", 960u}, {"piv", 982u},
                {"prime", 8242u}, {"prod", 8719u}, {"prop", 8733u}, {"psi", 968u},
                {"rArr", 8658u}, {"radic", 8730u}, {"rang", 9002u}, {"rarr", 8594u},
                {"rceil", 8969u}, {"rdquo", 8221u}, {"real", 8476u}, {"rfloor", 8971u},
                {"rho", 961u}, {"rlm", 8207u}, {"rsaquo", 8250u}, {"rsquo", 8217u},
                {"sbquo", 8218u}, {"scaron", 353u}, {"sdot", 8901u}, {"sigma", 963u},
                {"sigmaf", 962u}, {"sim", 8764u}, {"spades", 9824u}, {"sub", 8834u},
                {"sube", 8838u}, {"sum", 8721u}, {"sup", 8835u}, {"supe", 8839u},
                {"tau", 964u}, {"there4", 8756u}, {"theta", 952u}, {"thetasym", 977u},
                {"thinsp", 8201u}, {"tilde", 732u}, {"trade", 8482u}, {"uArr", 8657u},
                {"uarr", 8593u}, {"upsih", 978u}, {"upsilon", 965u}, {"weierp", 8472u},
                {"xi", 958u}, {"zeta", 950u}, {"zwj", 8205u}, {"zwnj", 8204u}
            };
            uint16_t left = 0u;
            uint16_t right = (uint16_t)(sizeof(entities) / sizeof(entities[0]));
            while (left < right)
            {
                const uint16_t middle = (uint16_t)(left + (right - left) / 2u);
                const char* candidate = entities[middle].name;
                uint32_t index = 0u;
                while (index < size && candidate[index] != '\0' &&
                    name[index] == (uint8_t)candidate[index]) ++index;
                const uint8_t next = (uint8_t)candidate[index];
                if (index == size && next == 0u)
                {
                    *codepoint = entities[middle].codepoint;
                    return true;
                }
                if (index == size || name[index] < next) right = middle;
                else left = (uint16_t)(middle + 1u);
            }
            return html1_entity(name, size, codepoint) || html32_entity(name, size, codepoint);
        }

        uint8_t html5_entity_sequence(const uint8_t* name, uint32_t size,
            uint32_t* first, uint32_t* second, bool* legacy) const ATHENA_NOEXCEPT
        {
#include "html50_entities.inc"
            static_assert(sizeof(html5_entity_record) == 10u, "HTML5 entity record layout");
            uint16_t left = 0u;
            uint16_t right = (uint16_t)(sizeof(html5_entities) / sizeof(html5_entities[0]));
            while (left < right)
            {
                const uint16_t middle = (uint16_t)(left + (right - left) / 2u);
                const html5_entity_record& record = html5_entities[middle];
                const uint32_t common = size < record.name_size ? size : record.name_size;
                int comparison = memcmp(name, html5_entity_names + record.name_offset, common);
                if (comparison == 0)
                {
                    if (size < record.name_size) comparison = -1;
                    else if (size > record.name_size) comparison = 1;
                }
                if (comparison < 0)
                {
                    right = middle;
                    continue;
                }
                if (comparison > 0)
                {
                    left = (uint16_t)(middle + 1u);
                    continue;
                }
                *first = (uint32_t)record.first[0] | ((uint32_t)record.first[1] << 8) |
                    ((uint32_t)record.first[2] << 16);
                *second = (record.flags & 2u) != 0u ?
                    ((uint32_t)record.second[0] | ((uint32_t)record.second[1] << 8) |
                        ((uint32_t)record.second[2] << 16)) : 0u;
                *legacy = (record.flags & 1u) != 0u;
                return (record.flags & 2u) != 0u ? 2u : 1u;
            }
            return 0u;
        }

        athena_status_t intern_html5_text(const uint8_t* data, uint32_t size,
            bool fold_case, bool attribute, uint16_t* id) ATHENA_NOEXCEPT
        {
            (void)scratch_.resize(0u);
            for (uint32_t index = 0u; index < size;)
            {
                if (data[index] != (uint8_t)'&')
                {
                    const athena_status_t status = append_scratch(data + index, 1u);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                    ++index;
                    continue;
                }
                const uint32_t reference = index;
                if (index + 1u < size && data[index + 1u] == (uint8_t)'#')
                {
                    uint32_t cursor = index + 2u;
                    uint32_t base = 10u;
                    if (cursor < size && (data[cursor] == (uint8_t)'x' ||
                        data[cursor] == (uint8_t)'X'))
                    {
                        base = 16u;
                        ++cursor;
                    }
                    const uint32_t digits = cursor;
                    uint32_t codepoint = 0u;
                    while (cursor < size)
                    {
                        const uint8_t value = data[cursor];
                        uint32_t number = 0u;
                        if (value >= (uint8_t)'0' && value <= (uint8_t)'9')
                            number = value - (uint8_t)'0';
                        else if (base == 16u && value >= (uint8_t)'a' && value <= (uint8_t)'f')
                            number = value - (uint8_t)'a' + 10u;
                        else if (base == 16u && value >= (uint8_t)'A' && value <= (uint8_t)'F')
                            number = value - (uint8_t)'A' + 10u;
                        else break;
                        if (codepoint <= 0x10FFFFu)
                        {
                            codepoint = codepoint > (0x10FFFFu - number) / base ?
                                0x110000u : codepoint * base + number;
                        }
                        ++cursor;
                    }
                    if (cursor != digits)
                    {
                        if (cursor < size && data[cursor] == (uint8_t)';') ++cursor;
                        const athena_status_t status = append_codepoint(codepoint);
                        if (status != ATHENA_STATUS_SUCCESS) return status;
                        index = cursor;
                        continue;
                    }
                }
                else
                {
                    uint32_t end = index + 1u;
                    while (end < size && end - index <= 32u &&
                        ((data[end] >= (uint8_t)'A' && data[end] <= (uint8_t)'Z') ||
                         (data[end] >= (uint8_t)'a' && data[end] <= (uint8_t)'z') ||
                         (data[end] >= (uint8_t)'0' && data[end] <= (uint8_t)'9'))) ++end;
                    for (uint32_t length = end - index - 1u; length != 0u; --length)
                    {
                        const uint8_t* name = data + index + 1u;
                        uint32_t first = 0u;
                        uint32_t second = 0u;
                        bool legacy = false;
                        const uint8_t sequence = html5_entity_sequence(
                            name, length, &first, &second, &legacy);
                        if (sequence == 0u) continue;
                        const uint32_t next = index + 1u + length;
                        const bool semicolon = next < size && data[next] == (uint8_t)';';
                        if (!semicolon && (!legacy || (attribute && next < size &&
                            (((data[next] >= (uint8_t)'A' && data[next] <= (uint8_t)'Z') ||
                              (data[next] >= (uint8_t)'a' && data[next] <= (uint8_t)'z') ||
                              (data[next] >= (uint8_t)'0' && data[next] <= (uint8_t)'9')) ||
                             data[next] == (uint8_t)'=')))) continue;
                        athena_status_t status = append_codepoint(first);
                        if (status == ATHENA_STATUS_SUCCESS && sequence == 2u)
                            status = append_codepoint(second);
                        if (status != ATHENA_STATUS_SUCCESS) return status;
                        index = next + (semicolon ? 1u : 0u);
                        break;
                    }
                }
                if (index != reference) continue;
                const athena_status_t status = append_scratch(data + index, 1u);
                if (status != ATHENA_STATUS_SUCCESS) return status;
                ++index;
            }
            return intern(scratch_.data(), scratch_.size(), fold_case, id);
        }

        athena_status_t intern_html5_attribute(const uint8_t* data, uint32_t size,
            uint16_t* id) ATHENA_NOEXCEPT
        {
            return intern_html5_text(data, size, false, true, id);
        }

        athena_status_t intern_html_text(const uint8_t* data, uint32_t size,
            bool fold_case, uint16_t* id) ATHENA_NOEXCEPT
        {
            if (html_profile_ >= ATHENA_HTML_PROFILE_HTML_5_0)
                return intern_html5_text(data, size, fold_case, false, id);
            bool has_entity = false;
            for (uint32_t index = 0u; index < size; ++index)
            {
                if (data[index] == (uint8_t)'&')
                {
                    has_entity = true;
                    break;
                }
            }
            if (!has_entity)
            {
                return intern(data, size, fold_case, id);
            }
            (void)scratch_.resize(0u);
            for (uint32_t index = 0u; index < size;)
            {
                if (data[index] != (uint8_t)'&')
                {
                    const athena_status_t status = append_scratch(data + index, 1u);
                    if (status != ATHENA_STATUS_SUCCESS)
                    {
                        return status;
                    }
                    ++index;
                    continue;
                }
                uint32_t end = index + 1u;
                while ((end < size) && (data[end] != (uint8_t)';') &&
                    (end - index <= 32u))
                {
                    ++end;
                }
                if ((end == size) || (data[end] != (uint8_t)';'))
                {
                    const athena_status_t status = append_scratch(data + index, 1u);
                    if (status != ATHENA_STATUS_SUCCESS)
                    {
                        return status;
                    }
                    ++index;
                    continue;
                }
                const uint8_t* entity = data + index + 1u;
                const uint32_t entity_size = end - index - 1u;
                uint32_t codepoint = 0u;
                bool known = true;
                if (equal_literal(entity, entity_size, "amp", 3u)) codepoint = 38u;
                else if (equal_literal(entity, entity_size, "lt", 2u)) codepoint = 60u;
                else if (equal_literal(entity, entity_size, "gt", 2u)) codepoint = 62u;
                else if (equal_literal(entity, entity_size, "quot", 4u)) codepoint = 34u;
                else if ((html_profile_ != ATHENA_HTML_PROFILE_HTML_1_0) &&
                    (html_profile_ != ATHENA_HTML_PROFILE_HTML_2_0) &&
                    (html_profile_ != ATHENA_HTML_PROFILE_HTML_3_2) &&
                    (!html401_profile()) &&
                    equal_literal(entity, entity_size, "apos", 4u)) codepoint = 39u;
                else if (((html_profile_ == ATHENA_HTML_PROFILE_HTML_1_0) ||
                    html20_legacy()) &&
                    html1_entity(entity, entity_size, &codepoint)) {}
                else if ((html_profile_ == ATHENA_HTML_PROFILE_HTML_3_2 ||
                    html401_profile()) &&
                    html32_entity(entity, entity_size, &codepoint)) {}
                else if (html_profile_ >= ATHENA_HTML_PROFILE_HTML_5_0 &&
                    xhtml_entity(entity, entity_size, &codepoint)) {}
                else if ((entity_size > 1u) && (entity[0] == (uint8_t)'#'))
                {
                    uint32_t digit = 1u;
                    uint32_t base = 10u;
                    if ((digit < entity_size) &&
                        ((entity[digit] == (uint8_t)'x') ||
                         (entity[digit] == (uint8_t)'X')))
                    {
                        base = 16u;
                        ++digit;
                    }
                    if (digit == entity_size)
                    {
                        known = false;
                    }
                    for (; known && digit < entity_size; ++digit)
                    {
                        const uint8_t value = entity[digit];
                        uint32_t number = 0u;
                        if (value >= (uint8_t)'0' && value <= (uint8_t)'9') number = value - (uint8_t)'0';
                        else if (base == 16u && value >= (uint8_t)'a' && value <= (uint8_t)'f') number = value - (uint8_t)'a' + 10u;
                        else if (base == 16u && value >= (uint8_t)'A' && value <= (uint8_t)'F') number = value - (uint8_t)'A' + 10u;
                        else { known = false; break; }
                        if (codepoint > (0x10FFFFu - number) / base)
                        {
                            codepoint = 0xFFFDu;
                        }
                        else
                        {
                            codepoint = codepoint * base + number;
                        }
                    }
                }
                else
                {
                    known = false;
                }
                athena_status_t status;
                if (((html_profile_ == ATHENA_HTML_PROFILE_HTML_1_0) ||
                    html20_legacy()) &&
                    (!known || (codepoint == 0u) || (codepoint > 255u)))
                    return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                if (known)
                {
                    status = append_codepoint(codepoint);
                    index = end + 1u;
                }
                else
                {
                    status = append_scratch(data + index, 1u);
                    ++index;
                }
                if (status != ATHENA_STATUS_SUCCESS)
                {
                    return status;
                }
            }
            return intern(scratch_.data(), scratch_.size(), fold_case, id);
        }

        athena_status_t push_node(uint16_t kind, uint16_t document_id,
            uint16_t source_index, uint16_t* node_index) ATHENA_NOEXCEPT
        {
            if (nodes_.size() == 65535u)
            {
                return ATHENA_STATUS_OUT_OF_MEMORY;
            }
            athena_dom_node_t node;
            memset(&node, 0, sizeof(node));
            node.name_id = ATHENA_INVALID_ID16;
            node.text_id = ATHENA_INVALID_ID16;
            node.parent = ATHENA_INVALID_ID16;
            node.first_child = ATHENA_INVALID_ID16;
            node.next_sibling = ATHENA_INVALID_ID16;
            node.previous_sibling = ATHENA_INVALID_ID16;
            node.subtree_end = nodes_.size() + 1u;
            node.first_attribute = attributes_.size();
            node.document_id = document_id;
            node.source_index = source_index;
            node.flags = kind;
            *node_index = nodes_.size();
            return nodes_.push_back(node);
        }

        athena_status_t push_child(uint16_t parent, uint16_t kind,
            uint16_t document_id, uint16_t source_index, uint16_t* last_child,
            uint16_t* node_index) ATHENA_NOEXCEPT
        {
            const athena_status_t status = push_node(kind, document_id,
                source_index, node_index);
            if (status != ATHENA_STATUS_SUCCESS)
            {
                return status;
            }
            athena_dom_node_t& node = nodes_[*node_index];
            node.parent = parent;
            node.previous_sibling = *last_child;
            if (*last_child == ATHENA_INVALID_ID16)
            {
                nodes_[parent].first_child = *node_index;
            }
            else
            {
                nodes_[*last_child].next_sibling = *node_index;
            }
            *last_child = *node_index;
            return ATHENA_STATUS_SUCCESS;
        }

        athena_status_t push_html1_root(uint16_t document_id, uint16_t source_index,
            uint16_t* open, uint16_t* last_child, uint16_t& depth) ATHENA_NOEXCEPT
        {
            uint16_t node_index = 0u;
            athena_status_t status = push_child(open[0], ATHENA_DOM_NODE_ELEMENT,
                document_id, source_index, &last_child[0], &node_index);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            status = intern(reinterpret_cast<const uint8_t*>("html"), 4u, true,
                &nodes_[node_index].name_id);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            open[1] = node_index;
            last_child[1] = ATHENA_INVALID_ID16;
            depth = 2u;
            return ATHENA_STATUS_SUCCESS;
        }

        bool html1_named(const uint8_t* name, uint32_t size,
            const char* literal, uint32_t literal_size) const ATHENA_NOEXCEPT
        {
            return equal_literal(name, size, literal, literal_size, true);
        }

        bool html1_void(const uint8_t* name, uint32_t size) const ATHENA_NOEXCEPT
        {
            return html1_named(name, size, "isindex", 7u) ||
                html1_named(name, size, "nextid", 6u) ||
                html1_named(name, size, "link", 4u) ||
                html1_named(name, size, "base", 4u) ||
                html1_named(name, size, "img", 3u) ||
                html1_named(name, size, "p", 1u) ||
                html1_named(name, size, "dt", 2u) ||
                html1_named(name, size, "dd", 2u) ||
                html1_named(name, size, "li", 2u) ||
                html1_named(name, size, "plaintext", 9u);
        }

        bool html1_rawtext(const uint8_t* name, uint32_t size) const ATHENA_NOEXCEPT
        {
            return html1_named(name, size, "title", 5u) ||
                html1_named(name, size, "xmp", 3u) ||
                html1_named(name, size, "listing", 7u) ||
                html1_named(name, size, "plaintext", 9u);
        }

        bool html1_preformatted(const uint8_t* name, uint32_t size) const
            ATHENA_NOEXCEPT
        {
            return html1_named(name, size, "pre", 3u) ||
                html1_named(name, size, "xmp", 3u) ||
                html1_named(name, size, "listing", 7u) ||
                html1_named(name, size, "plaintext", 9u);
        }

        bool html1_inline(const uint8_t* name, uint32_t size) const ATHENA_NOEXCEPT
        {
            return html1_named(name, size, "em", 2u) ||
                html1_named(name, size, "tt", 2u) ||
                html1_named(name, size, "strong", 6u) ||
                html1_named(name, size, "b", 1u) ||
                html1_named(name, size, "i", 1u) ||
                html1_named(name, size, "u", 1u) ||
                html1_named(name, size, "code", 4u) ||
                html1_named(name, size, "samp", 4u) ||
                html1_named(name, size, "kbd", 3u) ||
                html1_named(name, size, "key", 3u) ||
                html1_named(name, size, "var", 3u) ||
                html1_named(name, size, "dfn", 3u) ||
                html1_named(name, size, "cite", 4u);
        }

        bool html1_known(const uint8_t* name, uint32_t size) const ATHENA_NOEXCEPT
        {
            static const char* const names[] = {
                "a", "address", "b", "base", "blockquote", "body", "cite", "code",
                "dd", "dfn", "dir", "dl", "dt", "em", "h1", "h2", "h3", "h4",
                "h5", "h6", "head", "html", "i", "img", "isindex", "kbd", "key",
                "li", "link", "listing", "menu", "nextid", "ol", "p", "plaintext",
                "pre", "samp", "strong", "title", "tt", "u", "ul", "var", "xmp"
            };
            for (uint16_t index = 0u; index < sizeof(names) / sizeof(names[0]); ++index)
            {
                if (html1_named(name, size, names[index],
                    (uint32_t)strlen(names[index]))) return true;
            }
            return false;
        }

        bool html1_ascii_name(const athena_interned_string_t& value,
            bool token) const ATHENA_NOEXCEPT
        {
            const uint8_t* data = bytes(value);
            if (value.size == 0u) return false;
            for (uint16_t index = 0u; index < value.size; ++index)
            {
                const uint8_t c = data[index];
                const bool alpha = (fold(c) >= (uint8_t)'a') &&
                    (fold(c) <= (uint8_t)'z');
                const bool digit = (c >= (uint8_t)'0') && (c <= (uint8_t)'9');
                if (!alpha && !digit && (c != (uint8_t)'_') &&
                    (c != (uint8_t)':') && (c != (uint8_t)'-') &&
                    (c != (uint8_t)'.')) return false;
                if ((index == 0u) && !token && !alpha) return false;
            }
            return true;
        }

        bool html1_ascii_number(const athena_interned_string_t& value) const
            ATHENA_NOEXCEPT
        {
            const uint8_t* data = bytes(value);
            if (value.size == 0u) return false;
            for (uint16_t index = 0u; index < value.size; ++index)
                if ((data[index] < (uint8_t)'0') || (data[index] > (uint8_t)'9'))
                    return false;
            return true;
        }

        bool html1_attributes(const athena_dom_node_t& node) const ATHENA_NOEXCEPT
        {
            const athena_interned_string_t& tag = strings_[node.name_id];
            const uint8_t* name = bytes(tag);
            bool nextid_name = false;
            for (uint16_t index = node.first_attribute;
                 index < node.first_attribute + node.attribute_count; ++index)
            {
                const athena_interned_string_t& attribute = strings_[attributes_[index].name_id];
                const uint8_t* attribute_name = bytes(attribute);
                const uint16_t size = attribute.size;
                bool allowed = false;
                if (html1_named(name, tag.size, "a", 1u) ||
                    html1_named(name, tag.size, "link", 4u))
                {
                    allowed = html1_named(attribute_name, size, "name", 4u) ||
                        html1_named(attribute_name, size, "href", 4u) ||
                        html1_named(attribute_name, size, "rel", 3u) ||
                        html1_named(attribute_name, size, "rev", 3u) ||
                        html1_named(attribute_name, size, "urn", 3u) ||
                        html1_named(attribute_name, size, "title", 5u) ||
                        html1_named(attribute_name, size, "methods", 7u);
                }
                else if (html1_named(name, tag.size, "img", 3u))
                {
                    allowed = html1_named(attribute_name, size, "src", 3u);
                }
                else if (html1_named(name, tag.size, "nextid", 6u))
                {
                    allowed = html1_named(attribute_name, size, "n", 1u);
                    nextid_name = nextid_name || allowed;
                }
                else if (html1_named(name, tag.size, "pre", 3u))
                {
                    allowed = html1_named(attribute_name, size, "width", 5u);
                }
                else if (html1_named(name, tag.size, "ul", 2u) ||
                    html1_named(name, tag.size, "ol", 2u) ||
                    html1_named(name, tag.size, "dir", 3u) ||
                    html1_named(name, tag.size, "menu", 4u))
                {
                    allowed = html1_named(attribute_name, size, "compact", 7u);
                }
                else if (html1_named(name, tag.size, "base", 4u))
                {
                    allowed = html1_named(attribute_name, size, "href", 4u);
                }
                if (!allowed) return false;
                if (allowed && html1_named(attribute_name, size, "name", 4u) &&
                    !html1_ascii_name(strings_[attributes_[index].value_id], true))
                    return false;
                if (allowed && html1_named(attribute_name, size, "n", 1u) &&
                    !html1_ascii_name(strings_[attributes_[index].value_id], false))
                    return false;
                if (allowed && html1_named(attribute_name, size, "width", 5u) &&
                    !html1_ascii_number(strings_[attributes_[index].value_id]))
                    return false;
            }
            return !html1_named(name, tag.size, "nextid", 6u) || nextid_name;
        }

        bool html1_unique_anchor_names() const ATHENA_NOEXCEPT
        {
            for (uint16_t index = 0u; index < nodes_.size(); ++index)
            {
                const athena_dom_node_t& node = nodes_[index];
                if (((node.flags & ATHENA_DOM_NODE_KIND_MASK) != ATHENA_DOM_NODE_ELEMENT) ||
                    !html1_named(bytes(strings_[node.name_id]), strings_[node.name_id].size,
                        "a", 1u)) continue;
                for (uint16_t first = node.first_attribute;
                     first < node.first_attribute + node.attribute_count; ++first)
                {
                    const athena_dom_attribute_t& attribute = attributes_[first];
                    if (!html1_named(bytes(strings_[attribute.name_id]),
                        strings_[attribute.name_id].size, "name", 4u)) continue;
                    for (uint16_t previous = 0u; previous < index; ++previous)
                    {
                        const athena_dom_node_t& other = nodes_[previous];
                        if ((other.document_id != node.document_id) ||
                            ((other.flags & ATHENA_DOM_NODE_KIND_MASK) !=
                                ATHENA_DOM_NODE_ELEMENT) ||
                            !html1_named(bytes(strings_[other.name_id]),
                                strings_[other.name_id].size, "a", 1u)) continue;
                        for (uint16_t second = other.first_attribute;
                             second < other.first_attribute + other.attribute_count; ++second)
                        {
                            const athena_dom_attribute_t& candidate = attributes_[second];
                            if (html1_named(bytes(strings_[candidate.name_id]),
                                strings_[candidate.name_id].size, "name", 4u) &&
                                candidate.value_id == attribute.value_id) return false;
                        }
                    }
                }
            }
            return true;
        }

        bool html1_heading(const uint8_t* name, uint32_t size) const ATHENA_NOEXCEPT
        {
            return (size == 2u) && (fold(name[0]) == (uint8_t)'h') &&
                (name[1] >= (uint8_t)'1') && (name[1] <= (uint8_t)'6');
        }

        bool html1_text(const uint8_t* name, uint32_t size) const ATHENA_NOEXCEPT
        {
            return html1_inline(name, size) || html1_named(name, size, "img", 3u);
        }

        bool html1_htext(const uint8_t* name, uint32_t size) const ATHENA_NOEXCEPT
        {
            return html1_text(name, size) || html1_named(name, size, "a", 1u);
        }

        bool html1_body_child(const uint8_t* name, uint32_t size) const ATHENA_NOEXCEPT
        {
            return html1_htext(name, size) || html1_heading(name, size) ||
                html1_named(name, size, "p", 1u) ||
                html1_named(name, size, "dl", 2u) ||
                html1_named(name, size, "ul", 2u) ||
                html1_named(name, size, "ol", 2u) ||
                html1_named(name, size, "dir", 3u) ||
                html1_named(name, size, "menu", 4u) ||
                html1_named(name, size, "address", 7u) ||
                html1_named(name, size, "pre", 3u) ||
                html1_named(name, size, "blockquote", 10u) ||
                html1_named(name, size, "xmp", 3u) ||
                html1_named(name, size, "listing", 7u);
        }

        bool html1_child_allowed(const athena_dom_node_t& parent,
            const uint8_t* child, uint32_t child_size) const ATHENA_NOEXCEPT
        {
            if ((parent.flags & ATHENA_DOM_NODE_KIND_MASK) == ATHENA_DOM_NODE_DOCUMENT)
                return html1_named(child, child_size, "html", 4u);
            const athena_interned_string_t& tag = strings_[parent.name_id];
            const uint8_t* name = bytes(tag);
            if (html1_named(name, tag.size, "head", 4u))
            {
                return html1_named(child, child_size, "title", 5u) ||
                    html1_named(child, child_size, "isindex", 7u) ||
                    html1_named(child, child_size, "nextid", 6u) ||
                    html1_named(child, child_size, "link", 4u) ||
                    html1_named(child, child_size, "base", 4u);
            }
            if (html1_named(name, tag.size, "html", 4u))
            {
                return html1_body_child(child, child_size) ||
                    html1_named(child, child_size, "head", 4u) ||
                    html1_named(child, child_size, "body", 4u) ||
                    html1_named(child, child_size, "title", 5u) ||
                    html1_named(child, child_size, "isindex", 7u) ||
                    html1_named(child, child_size, "nextid", 6u) ||
                    html1_named(child, child_size, "plaintext", 9u);
            }
            if (html1_named(name, tag.size, "body", 4u))
                return html1_body_child(child, child_size) ||
                    html1_named(child, child_size, "plaintext", 9u);
            if (html1_heading(name, tag.size)) return html1_htext(child, child_size);
            if (html1_named(name, tag.size, "a", 1u))
                return html1_text(child, child_size);
            if (html1_inline(name, tag.size) || html1_rawtext(name, tag.size))
                return false;
            if (html1_named(name, tag.size, "pre", 3u))
            {
                return html1_inline(child, child_size) ||
                    html1_named(child, child_size, "a", 1u) ||
                    html1_named(child, child_size, "p", 1u);
            }
            if (html1_named(name, tag.size, "dl", 2u))
            {
                return html1_htext(child, child_size) ||
                    html1_named(child, child_size, "dt", 2u) ||
                    html1_named(child, child_size, "dd", 2u) ||
                    html1_named(child, child_size, "p", 1u);
            }
            if (html1_named(name, tag.size, "ul", 2u) ||
                html1_named(name, tag.size, "ol", 2u))
            {
                return html1_htext(child, child_size) ||
                    html1_named(child, child_size, "li", 2u) ||
                    html1_named(child, child_size, "p", 1u);
            }
            if (html1_named(name, tag.size, "dir", 3u) ||
                html1_named(name, tag.size, "menu", 4u))
            {
                return html1_htext(child, child_size) ||
                    html1_named(child, child_size, "li", 2u);
            }
            if (html1_named(name, tag.size, "blockquote", 10u) ||
                html1_named(name, tag.size, "address", 7u))
            {
                return html1_htext(child, child_size) ||
                    html1_named(child, child_size, "p", 1u);
            }
            return false;
        }

        bool html1_content_complete(const athena_dom_node_t& node) const
            ATHENA_NOEXCEPT
        {
            const athena_interned_string_t& tag = strings_[node.name_id];
            const uint8_t* name = bytes(tag);
            if (html1_named(name, tag.size, "head", 4u))
            {
                uint8_t seen = 0u;
                uint16_t child = node.first_child;
                while (child != ATHENA_INVALID_ID16)
                {
                    const athena_dom_node_t& item = nodes_[child];
                    if ((item.flags & ATHENA_DOM_NODE_KIND_MASK) == ATHENA_DOM_NODE_TEXT)
                    {
                        const athena_interned_string_t& text = strings_[item.text_id];
                        for (uint16_t index = 0u; index < text.size; ++index)
                            if (!space(bytes(text)[index])) return false;
                    }
                    else
                    {
                        const athena_interned_string_t& child_tag = strings_[item.name_id];
                        uint8_t bit = 0u;
                        if (html1_named(bytes(child_tag), child_tag.size, "title", 5u)) bit = 1u;
                        else if (html1_named(bytes(child_tag), child_tag.size, "isindex", 7u)) bit = 2u;
                        else if (html1_named(bytes(child_tag), child_tag.size, "nextid", 6u)) bit = 4u;
                        else if (html1_named(bytes(child_tag), child_tag.size, "base", 4u)) bit = 8u;
                        if (bit != 0u)
                        {
                            if ((seen & bit) != 0u) return false;
                            seen = (uint8_t)(seen | bit);
                        }
                    }
                    child = item.next_sibling;
                }
                return true;
            }
            const bool required = html1_heading(name, tag.size) ||
                html1_named(name, tag.size, "ul", 2u) ||
                html1_named(name, tag.size, "ol", 2u) ||
                html1_named(name, tag.size, "dir", 3u) ||
                html1_named(name, tag.size, "menu", 4u) ||
                html1_named(name, tag.size, "blockquote", 10u) ||
                html1_named(name, tag.size, "address", 7u) ||
                html1_named(name, tag.size, "pre", 3u);
            return !required || node.first_child != ATHENA_INVALID_ID16;
        }

        bool html1_raw_end(const uint8_t* data, uint32_t size, uint32_t cursor,
            const uint8_t* name, uint32_t name_size) const ATHENA_NOEXCEPT
        {
            if (html1_named(name, name_size, "plaintext", 9u) ||
                cursor + 2u + name_size > size || data[cursor] != (uint8_t)'<' ||
                data[cursor + 1u] != (uint8_t)'/' ||
                !html1_named(data + cursor + 2u, name_size, (const char*)name, name_size))
                return false;
            const uint32_t end = cursor + 2u + name_size;
            return end == size || space(data[end]) || data[end] == (uint8_t)'>';
        }

        bool void_element(const uint8_t* name, uint32_t size) const ATHENA_NOEXCEPT
        {
            if (html_profile_ == ATHENA_HTML_PROFILE_HTML_1_0)
                return html1_void(name, size);
            if (html20_legacy())
                return html20_void(name, size);
            return equal_literal(name, size, "area", 4u) ||
                equal_literal(name, size, "base", 4u) ||
                equal_literal(name, size, "br", 2u) ||
                equal_literal(name, size, "col", 3u) ||
                equal_literal(name, size, "embed", 5u) ||
                equal_literal(name, size, "hr", 2u) ||
                equal_literal(name, size, "img", 3u) ||
                equal_literal(name, size, "input", 5u) ||
                equal_literal(name, size, "link", 4u) ||
                equal_literal(name, size, "meta", 4u) ||
                equal_literal(name, size, "param", 5u) ||
                equal_literal(name, size, "source", 6u) ||
                equal_literal(name, size, "track", 5u) ||
                equal_literal(name, size, "wbr", 3u);
        }

        athena_status_t sort_attributes(uint16_t first, uint16_t count)
            ATHENA_NOEXCEPT
        {
            for (uint16_t index = 1u; index < count; ++index)
            {
                const athena_dom_attribute_t value = attributes_[first + index];
                uint16_t position = index;
                while ((position != 0u) &&
                    (compare_ids(attributes_[first + position - 1u].name_id,
                         value.name_id) > 0))
                {
                    attributes_[first + position] = attributes_[first + position - 1u];
                    --position;
                }
                attributes_[first + position] = value;
            }
            for (uint16_t index = 1u; index < count; ++index)
            {
                if (attributes_[first + index - 1u].name_id ==
                    attributes_[first + index].name_id)
                {
                    return ATHENA_STATUS_INVALID_ARGUMENT;
                }
            }
            return ATHENA_STATUS_SUCCESS;
        }

        bool xhtml_profile() const ATHENA_NOEXCEPT
        {
            return html_profile_ == ATHENA_HTML_PROFILE_XHTML_1_0 ||
                html_profile_ == ATHENA_HTML_PROFILE_XHTML_1_1;
        }

        bool html401_profile() const ATHENA_NOEXCEPT
        {
            return html_profile_ == ATHENA_HTML_PROFILE_HTML_4_01 || xhtml_profile();
        }

        bool html20_legacy() const ATHENA_NOEXCEPT
        {
            return html_profile_ == ATHENA_HTML_PROFILE_HTML_2_0 ||
                html_profile_ == ATHENA_HTML_PROFILE_HTML_3_2 || html401_profile();
        }

        bool html20_named(const uint8_t* name, uint32_t size,
            const char* literal, uint32_t literal_size) const ATHENA_NOEXCEPT
        {
            return equal_literal(name, size, literal, literal_size,
                !xhtml_case_sensitive_);
        }

        bool html20_declaration(const uint8_t* data, uint32_t size) ATHENA_NOEXCEPT
        {
            uint32_t cursor = 7u;
            if (size < cursor || !equal_literal(data, cursor, "doctype", cursor, true) ||
                cursor == size || !space(data[cursor])) return false;
            while (cursor < size && space(data[cursor])) ++cursor;
            if (cursor + 4u > size || !html20_named(data + cursor, 4u, "html", 4u))
                return false;
            cursor += 4u;
            while (cursor < size && space(data[cursor])) ++cursor;
            if (cursor == size)
            {
                html20_mode_ = 0u;
                return true;
            }
            if (cursor + 6u > size || !html20_named(data + cursor, 6u, "public", 6u))
                return false;
            cursor += 6u;
            if (cursor == size || !space(data[cursor])) return false;
            while (cursor < size && space(data[cursor])) ++cursor;
            if (cursor == size || (data[cursor] != (uint8_t)'\"' &&
                data[cursor] != (uint8_t)'\'')) return false;
            const uint8_t quote = data[cursor++];
            const uint32_t identifier = cursor;
            while (cursor < size && data[cursor] != quote) ++cursor;
            if (cursor == size) return false;
            const uint8_t* text = data + identifier;
            const uint32_t text_size = cursor - identifier;
            ++cursor;
            while (cursor < size && space(data[cursor])) ++cursor;
            if (cursor != size) return false;
            if (html_profile_ == ATHENA_HTML_PROFILE_HTML_3_2)
                return equal_literal(text, text_size, "-//W3C//DTD HTML 3.2//EN",
                    sizeof("-//W3C//DTD HTML 3.2//EN") - 1u);
            if (html401_profile())
            {
                if (equal_literal(text, text_size, "-//W3C//DTD HTML 4.01//EN",
                    sizeof("-//W3C//DTD HTML 4.01//EN") - 1u))
                {
                    html20_mode_ = 0u;
                    return true;
                }
                if (equal_literal(text, text_size, "-//W3C//DTD HTML 4.01 Transitional//EN",
                    sizeof("-//W3C//DTD HTML 4.01 Transitional//EN") - 1u))
                {
                    html20_mode_ = 1u;
                    return true;
                }
                if (equal_literal(text, text_size, "-//W3C//DTD HTML 4.01 Frameset//EN",
                    sizeof("-//W3C//DTD HTML 4.01 Frameset//EN") - 1u))
                {
                    html20_mode_ = 2u;
                    return true;
                }
                return false;
            }
            uint8_t mode = 0u;
            if (equal_literal(text, text_size, "-//IETF//DTD HTML 2.0 Strict Level 1//EN",
                sizeof("-//IETF//DTD HTML 2.0 Strict Level 1//EN") - 1u))
                mode = 3u;
            else if (equal_literal(text, text_size, "-//IETF//DTD HTML 2.0 Strict//EN",
                sizeof("-//IETF//DTD HTML 2.0 Strict//EN") - 1u))
                mode = 2u;
            else if (equal_literal(text, text_size, "-//IETF//DTD HTML 2.0 Level 1//EN",
                sizeof("-//IETF//DTD HTML 2.0 Level 1//EN") - 1u))
                mode = 1u;
            else if (!equal_literal(text, text_size, "-//IETF//DTD HTML 2.0//EN",
                sizeof("-//IETF//DTD HTML 2.0//EN") - 1u))
                return false;
            html20_mode_ = mode;
            return true;
        }

        bool html20_void(const uint8_t* name, uint32_t size) const ATHENA_NOEXCEPT
        {
            if (html401_profile())
            {
                if (html20_named(name, size, "col", 3u) ||
                    html20_named(name, size, "frame", 5u) ||
                    html20_named(name, size, "area", 4u) ||
                    html20_named(name, size, "param", 5u)) return true;
                if (html20_mode_ != 0u && html20_named(name, size, "basefont", 8u))
                    return true;
            }
            if (html_profile_ == ATHENA_HTML_PROFILE_HTML_3_2 &&
                (html20_named(name, size, "basefont", 8u) ||
                    html20_named(name, size, "area", 4u) ||
                    html20_named(name, size, "param", 5u))) return true;
            return html20_named(name, size, "base", 4u) ||
                html20_named(name, size, "br", 2u) ||
                html20_named(name, size, "hr", 2u) ||
                html20_named(name, size, "img", 3u) ||
                html20_named(name, size, "input", 5u) ||
                html20_named(name, size, "isindex", 7u) ||
                html20_named(name, size, "link", 4u) ||
                html20_named(name, size, "meta", 4u) ||
                html20_named(name, size, "nextid", 6u);
        }

        bool html20_rawtext(const uint8_t* name, uint32_t size) const ATHENA_NOEXCEPT
        {
            if ((html_profile_ == ATHENA_HTML_PROFILE_HTML_3_2 ||
                html401_profile()) &&
                (html20_named(name, size, "style", 5u) ||
                    html20_named(name, size, "script", 6u))) return true;
            return html20_named(name, size, "title", 5u) ||
                html20_named(name, size, "textarea", 8u) ||
                html20_named(name, size, "xmp", 3u) ||
                html20_named(name, size, "listing", 7u) ||
                html20_named(name, size, "plaintext", 9u);
        }

        bool html20_preformatted(const uint8_t* name, uint32_t size) const ATHENA_NOEXCEPT
        {
            return html20_named(name, size, "pre", 3u) ||
                html20_named(name, size, "textarea", 8u) ||
                html20_named(name, size, "xmp", 3u) ||
                html20_named(name, size, "listing", 7u) ||
                html20_named(name, size, "plaintext", 9u);
        }

        bool html20_inline(const uint8_t* name, uint32_t size) const ATHENA_NOEXCEPT
        {
            if (html401_profile())
            {
                if (xhtml_ruby(name, size)) return true;
                if (html20_named(name, size, "abbr", 4u) ||
                    html20_named(name, size, "acronym", 7u) ||
                    html20_named(name, size, "bdo", 3u) ||
                    html20_named(name, size, "button", 6u) ||
                    html20_named(name, size, "del", 3u) ||
                    html20_named(name, size, "ins", 3u) ||
                    html20_named(name, size, "label", 5u) ||
                    html20_named(name, size, "legend", 6u) ||
                    html20_named(name, size, "noscript", 8u) ||
                    html20_named(name, size, "object", 6u) ||
                    html20_named(name, size, "q", 1u) ||
                    html20_named(name, size, "span", 4u) ||
                    html20_named(name, size, "dfn", 3u) ||
                    html20_named(name, size, "big", 3u) ||
                    html20_named(name, size, "small", 5u) ||
                    html20_named(name, size, "sub", 3u) ||
                    html20_named(name, size, "sup", 3u) ||
                    html20_named(name, size, "script", 6u) ||
                    html20_named(name, size, "map", 3u)) return true;
                if (html20_mode_ != 0u &&
                    (html20_named(name, size, "applet", 6u) ||
                        html20_named(name, size, "basefont", 8u) ||
                        html20_named(name, size, "font", 4u) ||
                        html20_named(name, size, "strike", 6u) ||
                        html20_named(name, size, "s", 1u) ||
                        html20_named(name, size, "u", 1u) ||
                        html20_named(name, size, "iframe", 6u))) return true;
            }
            if (html_profile_ == ATHENA_HTML_PROFILE_HTML_3_2 &&
                (html20_named(name, size, "dfn", 3u) ||
                    html20_named(name, size, "u", 1u) ||
                    html20_named(name, size, "big", 3u) ||
                    html20_named(name, size, "small", 5u) ||
                    html20_named(name, size, "strike", 6u) ||
                    html20_named(name, size, "sub", 3u) ||
                    html20_named(name, size, "sup", 3u) ||
                    html20_named(name, size, "font", 4u) ||
                    html20_named(name, size, "basefont", 8u) ||
                    html20_named(name, size, "applet", 6u) ||
                    html20_named(name, size, "map", 3u) ||
                    html20_named(name, size, "script", 6u))) return true;
            return html20_named(name, size, "a", 1u) ||
                html20_named(name, size, "b", 1u) ||
                html20_named(name, size, "br", 2u) ||
                html20_named(name, size, "cite", 4u) ||
                html20_named(name, size, "code", 4u) ||
                html20_named(name, size, "em", 2u) ||
                html20_named(name, size, "i", 1u) ||
                html20_named(name, size, "img", 3u) ||
                html20_named(name, size, "input", 5u) ||
                html20_named(name, size, "kbd", 3u) ||
                html20_named(name, size, "samp", 4u) ||
                html20_named(name, size, "select", 6u) ||
                html20_named(name, size, "strong", 6u) ||
                html20_named(name, size, "textarea", 8u) ||
                html20_named(name, size, "tt", 2u) ||
                html20_named(name, size, "var", 3u);
        }

        bool html20_heading(const uint8_t* name, uint32_t size) const ATHENA_NOEXCEPT
        {
            return (size == 2u) && ((xhtml_case_sensitive_ ? name[0] : fold(name[0])) ==
                (uint8_t)'h') && (name[1] >= (uint8_t)'1') && (name[1] <= (uint8_t)'6');
        }

        bool html20_head_element(const uint8_t* name, uint32_t size) const ATHENA_NOEXCEPT
        {
            if (html401_profile())
            {
                if (html20_named(name, size, "style", 5u) ||
                    html20_named(name, size, "script", 6u)) return true;
                if (html20_named(name, size, "isindex", 7u)) return html20_mode_ != 0u;
                return html20_named(name, size, "title", 5u) ||
                    html20_named(name, size, "base", 4u) ||
                    html20_named(name, size, "meta", 4u) ||
                    html20_named(name, size, "object", 6u) ||
                    html20_named(name, size, "link", 4u);
            }
            if ((html_profile_ == ATHENA_HTML_PROFILE_HTML_3_2 ||
                html401_profile()) &&
                (html20_named(name, size, "style", 5u) ||
                    html20_named(name, size, "script", 6u))) return true;
            return html20_named(name, size, "title", 5u) ||
                html20_named(name, size, "isindex", 7u) ||
                html20_named(name, size, "base", 4u) ||
                (html_profile_ == ATHENA_HTML_PROFILE_HTML_2_0 &&
                    html20_named(name, size, "nextid", 6u)) ||
                html20_named(name, size, "meta", 4u) ||
                html20_named(name, size, "link", 4u);
        }

        bool html20_body_child(const uint8_t* name, uint32_t size) const ATHENA_NOEXCEPT
        {
            if (html401_profile())
            {
                if (html20_named(name, size, "table", 5u) ||
                    html20_named(name, size, "div", 3u) ||
                    html20_named(name, size, "fieldset", 8u)) return true;
                if (html20_mode_ != 0u &&
                    (html20_named(name, size, "center", 6u) ||
                        html20_named(name, size, "dir", 3u) ||
                        html20_named(name, size, "menu", 4u))) return true;
            }
            if (html_profile_ == ATHENA_HTML_PROFILE_HTML_3_2 &&
                (html20_named(name, size, "table", 5u) ||
                    html20_named(name, size, "div", 3u) ||
                    html20_named(name, size, "center", 6u))) return true;
            return html20_inline(name, size) || html20_heading(name, size) ||
                html20_named(name, size, "p", 1u) ||
                html20_named(name, size, "dl", 2u) ||
                html20_named(name, size, "ul", 2u) ||
                html20_named(name, size, "ol", 2u) ||
                html20_named(name, size, "dir", 3u) ||
                html20_named(name, size, "menu", 4u) ||
                html20_named(name, size, "address", 7u) ||
                html20_named(name, size, "pre", 3u) ||
                html20_named(name, size, "blockquote", 10u) ||
                html20_named(name, size, "xmp", 3u) ||
                html20_named(name, size, "listing", 7u) ||
                html20_named(name, size, "form", 4u) ||
                html20_named(name, size, "hr", 2u) ||
                html20_named(name, size, "plaintext", 9u);
        }

        bool html20_known(const uint8_t* name, uint32_t size) const ATHENA_NOEXCEPT
        {
            if (html401_profile())
            {
                if (xhtml_ruby(name, size)) return true;
                static const char* const strict[] = {
                    "a", "abbr", "acronym", "address", "area", "b", "base", "bdo",
                    "big", "blockquote", "body", "br", "button", "caption", "cite",
                    "code", "col", "colgroup", "dd", "del", "dfn", "div", "dl", "dt",
                    "em", "fieldset", "form", "h1", "h2", "h3", "h4", "h5", "h6",
                    "head", "hr", "html", "i", "img", "input", "ins", "kbd", "label",
                    "legend", "li", "link", "map", "meta", "noscript", "object", "ol",
                    "optgroup", "option", "p", "param", "pre", "q", "samp", "script",
                    "select", "small", "span", "strong", "style", "sub", "sup", "table",
                    "tbody", "td", "textarea", "tfoot", "th", "thead", "title", "tr",
                    "tt", "ul", "var"
                };
                for (uint16_t index = 0u; index < sizeof(strict) / sizeof(strict[0]); ++index)
                    if (html20_named(name, size, strict[index], (uint32_t)strlen(strict[index])))
                        return true;
                if (html20_mode_ != 0u)
                {
                    static const char* const transitional[] = {
                        "applet", "basefont", "center", "dir", "font", "iframe", "isindex",
                        "listing", "menu", "plaintext", "s", "strike", "u", "xmp"
                    };
                    for (uint16_t index = 0u;
                        index < sizeof(transitional) / sizeof(transitional[0]); ++index)
                        if (html20_named(name, size, transitional[index],
                            (uint32_t)strlen(transitional[index]))) return true;
                }
                if (html20_mode_ == 2u &&
                    (html20_named(name, size, "frame", 5u) ||
                        html20_named(name, size, "frameset", 8u) ||
                        html20_named(name, size, "noframes", 8u))) return true;
                return false;
            }
            if (html_profile_ == ATHENA_HTML_PROFILE_HTML_3_2)
            {
                if (html20_named(name, size, "nextid", 6u)) return false;
                static const char* const additions[] = {
                    "applet", "area", "basefont", "big", "caption", "center",
                    "dfn", "div", "font", "map", "param", "script", "small",
                    "strike", "style", "sub", "sup", "table", "td", "th", "tr", "u"
                };
                for (uint16_t index = 0u; index < sizeof(additions) / sizeof(additions[0]); ++index)
                    if (html20_named(name, size, additions[index],
                        (uint32_t)strlen(additions[index]))) return true;
            }
            static const char* const names[] = {
                "a", "address", "b", "base", "blockquote", "body", "br", "cite",
                "code", "dd", "dir", "dl", "dt", "em", "form", "h1", "h2", "h3",
                "h4", "h5", "h6", "head", "hr", "html", "i", "img", "input",
                "isindex", "kbd", "li", "link", "listing", "menu", "meta", "nextid",
                "ol", "option", "p", "plaintext", "pre", "samp", "select", "strong",
                "textarea", "title", "tt", "ul", "var", "xmp"
            };
            for (uint16_t index = 0u; index < sizeof(names) / sizeof(names[0]); ++index)
                if (html20_named(name, size, names[index], (uint32_t)strlen(names[index])))
                {
                    if ((html20_mode_ & 1u) != 0u &&
                        (html20_named(name, size, "form", 4u) ||
                            html20_named(name, size, "input", 5u) ||
                            html20_named(name, size, "select", 6u) ||
                            html20_named(name, size, "option", 6u) ||
                            html20_named(name, size, "textarea", 8u))) return false;
                    if ((html20_mode_ & 2u) != 0u &&
                        (html20_named(name, size, "xmp", 3u) ||
                            html20_named(name, size, "listing", 7u) ||
                            html20_named(name, size, "plaintext", 9u))) return false;
                    return true;
                }
            return false;
        }

        bool html20_child_allowed(const athena_dom_node_t& parent,
            const uint8_t* child, uint32_t child_size) const ATHENA_NOEXCEPT
        {
            if ((parent.flags & ATHENA_DOM_NODE_KIND_MASK) == ATHENA_DOM_NODE_DOCUMENT)
                return html20_named(child, child_size, "html", 4u) ||
                    (html401_profile() && html20_mode_ == 2u &&
                        html20_named(child, child_size, "frameset", 8u)) ||
                    html20_named(child, child_size, "head", 4u) ||
                    html20_named(child, child_size, "body", 4u) ||
                    html20_head_element(child, child_size) ||
                    html20_body_child(child, child_size);
            const athena_interned_string_t& tag = strings_[parent.name_id];
            const uint8_t* name = bytes(tag);
            if (html401_profile())
            {
                if (html20_named(name, tag.size, "table", 5u))
                    return html20_named(child, child_size, "caption", 7u) ||
                        html20_named(child, child_size, "col", 3u) ||
                        html20_named(child, child_size, "colgroup", 8u) ||
                        html20_named(child, child_size, "thead", 5u) ||
                        html20_named(child, child_size, "tbody", 5u) ||
                        html20_named(child, child_size, "tfoot", 5u) ||
                        html20_named(child, child_size, "tr", 2u);
                if (html20_named(name, tag.size, "colgroup", 8u))
                    return html20_named(child, child_size, "col", 3u);
                if (html20_named(name, tag.size, "thead", 5u) ||
                    html20_named(name, tag.size, "tbody", 5u) ||
                    html20_named(name, tag.size, "tfoot", 5u))
                    return html20_named(child, child_size, "tr", 2u);
                if (html20_named(name, tag.size, "tr", 2u))
                    return html20_named(child, child_size, "th", 2u) ||
                        html20_named(child, child_size, "td", 2u);
                if (html20_named(name, tag.size, "th", 2u) ||
                    html20_named(name, tag.size, "td", 2u))
                    return html20_body_child(child, child_size);
                if (html20_named(name, tag.size, "caption", 7u))
                    return html20_inline(child, child_size);
                if (html20_named(name, tag.size, "noframes", 8u))
                    return html20_named(child, child_size, "body", 4u) ||
                        html20_body_child(child, child_size);
                if (html20_named(name, tag.size, "fieldset", 8u) ||
                    html20_named(name, tag.size, "noscript", 8u))
                    return html20_body_child(child, child_size);
                if (html20_named(name, tag.size, "object", 6u))
                    return html20_named(child, child_size, "param", 5u) ||
                        html20_body_child(child, child_size);
                if (html20_named(name, tag.size, "optgroup", 8u))
                    return html20_named(child, child_size, "option", 6u);
                if (html20_named(name, tag.size, "map", 3u))
                    return html20_named(child, child_size, "area", 4u);
                if (html20_named(name, tag.size, "div", 3u) ||
                    (html20_mode_ != 0u && html20_named(name, tag.size, "center", 6u)))
                    return html20_body_child(child, child_size);
                if (html20_named(name, tag.size, "abbr", 4u) ||
                    html20_named(name, tag.size, "acronym", 7u) ||
                    html20_named(name, tag.size, "bdo", 3u) ||
                    html20_named(name, tag.size, "button", 6u) ||
                    html20_named(name, tag.size, "label", 5u) ||
                    html20_named(name, tag.size, "q", 1u) ||
                    html20_named(name, tag.size, "span", 4u) ||
                    html20_named(name, tag.size, "del", 3u) ||
                    html20_named(name, tag.size, "ins", 3u))
                    return html20_inline(child, child_size);
                if (html20_named(name, tag.size, "frameset", 8u))
                    return html20_named(child, child_size, "frameset", 8u) ||
                        html20_named(child, child_size, "frame", 5u) ||
                        html20_named(child, child_size, "noframes", 8u);
            }
            if (html_profile_ == ATHENA_HTML_PROFILE_HTML_3_2)
            {
                if (html20_named(name, tag.size, "table", 5u))
                    return html20_named(child, child_size, "caption", 7u) ||
                        html20_named(child, child_size, "tr", 2u);
                if (html20_named(name, tag.size, "tr", 2u))
                    return html20_named(child, child_size, "th", 2u) ||
                        html20_named(child, child_size, "td", 2u);
                if (html20_named(name, tag.size, "th", 2u) ||
                    html20_named(name, tag.size, "td", 2u))
                    return html20_body_child(child, child_size);
                if (html20_named(name, tag.size, "caption", 7u))
                    return html20_inline(child, child_size);
                if (html20_named(name, tag.size, "applet", 6u))
                    return html20_named(child, child_size, "param", 5u) ||
                        html20_inline(child, child_size);
                if (html20_named(name, tag.size, "map", 3u))
                    return html20_named(child, child_size, "area", 4u);
                if (html20_named(name, tag.size, "div", 3u) ||
                    html20_named(name, tag.size, "center", 6u))
                    return html20_body_child(child, child_size);
                if (html20_named(name, tag.size, "dfn", 3u) ||
                    html20_named(name, tag.size, "u", 1u) ||
                    html20_named(name, tag.size, "big", 3u) ||
                    html20_named(name, tag.size, "small", 5u) ||
                    html20_named(name, tag.size, "strike", 6u) ||
                    html20_named(name, tag.size, "sub", 3u) ||
                    html20_named(name, tag.size, "sup", 3u) ||
                    html20_named(name, tag.size, "font", 4u))
                    return html20_inline(child, child_size);
            }
            if (html20_named(name, tag.size, "html", 4u))
                return html20_named(child, child_size, "head", 4u) ||
                    (html401_profile() && html20_mode_ == 2u &&
                        html20_named(child, child_size, "frameset", 8u)) ||
                    html20_named(child, child_size, "body", 4u) ||
                    html20_head_element(child, child_size) ||
                    html20_body_child(child, child_size);
            if (html20_named(name, tag.size, "head", 4u))
                return html20_head_element(child, child_size);
            if (html20_named(name, tag.size, "body", 4u) ||
                html20_named(name, tag.size, "blockquote", 10u) ||
                html20_named(name, tag.size, "address", 7u))
                return html20_body_child(child, child_size);
            if (html20_named(name, tag.size, "form", 4u))
                return html20_body_child(child, child_size) &&
                    !html20_named(child, child_size, "form", 4u);
            if (html20_named(name, tag.size, "select", 6u))
                return html20_named(child, child_size, "option", 6u) ||
                    (html401_profile() &&
                        html20_named(child, child_size, "optgroup", 8u));
            if (html20_named(name, tag.size, "p", 1u) ||
                html20_named(name, tag.size, "dt", 2u))
                return html20_inline(child, child_size);
            if (html20_named(name, tag.size, "li", 2u) ||
                html20_named(name, tag.size, "dd", 2u))
                return html20_body_child(child, child_size);
            if (html20_named(name, tag.size, "dl", 2u))
                return html20_named(child, child_size, "dt", 2u) ||
                    html20_named(child, child_size, "dd", 2u);
            if (html20_named(name, tag.size, "ul", 2u) ||
                html20_named(name, tag.size, "ol", 2u) ||
                html20_named(name, tag.size, "dir", 3u) ||
                html20_named(name, tag.size, "menu", 4u))
                return html20_named(child, child_size, "li", 2u);
            if (html20_named(name, tag.size, "pre", 3u))
                return (html20_inline(child, child_size) &&
                    !(html401_profile() &&
                        (html20_named(child, child_size, "img", 3u) ||
                            html20_named(child, child_size, "big", 3u) ||
                            html20_named(child, child_size, "small", 5u) ||
                            html20_named(child, child_size, "sub", 3u) ||
                            html20_named(child, child_size, "sup", 3u) ||
                            html20_named(child, child_size, "font", 4u)))) ||
                    html20_named(child, child_size, "form", 4u) ||
                    html20_named(child, child_size, "hr", 2u);
            if (html401_profile() && html20_mode_ != 0u &&
                (html20_named(name, tag.size, "applet", 6u) ||
                    html20_named(name, tag.size, "iframe", 6u)))
                return html20_named(child, child_size, "param", 5u) ||
                    html20_body_child(child, child_size);
            if (html20_named(name, tag.size, "a", 1u))
                return html20_inline(child, child_size) &&
                    !html20_named(child, child_size, "a", 1u);
            if (html20_inline(name, tag.size))
                return html20_inline(child, child_size);
            if (html20_heading(name, tag.size))
                return html20_inline(child, child_size);
            return false;
        }

        athena_status_t html20_append(const uint8_t* data, uint32_t size) ATHENA_NOEXCEPT
        {
            for (uint32_t index = 0u; index < size; ++index)
            {
                const athena_status_t status = html20_normalized_.push_back(data[index]);
                if (status != ATHENA_STATUS_SUCCESS) return status;
            }
            return ATHENA_STATUS_SUCCESS;
        }

        athena_status_t html20_literal(const char* text, uint32_t size) ATHENA_NOEXCEPT
        {
            return html20_append(reinterpret_cast<const uint8_t*>(text), size);
        }

        athena_status_t html20_prepare(const source_file& source, source_file& normalized)
            ATHENA_NOEXCEPT
        {
            (void)html20_normalized_.resize(0u);
            html20_mode_ = 0u;
            uint32_t cursor = 0u;
            uint32_t first_content = source.byte_size;
            uint32_t first_body = source.byte_size;
            bool has_head = false;
            bool has_body = false;
            while (cursor < source.byte_size)
            {
                if (source.bytes[cursor] != (uint8_t)'<')
                {
                    ++cursor;
                    continue;
                }
                if (cursor + 4u <= source.byte_size &&
                    memcmp(source.bytes + cursor, "<!--", 4u) == 0)
                {
                    cursor += 4u;
                    bool closed = false;
                    while (cursor + 2u <= source.byte_size)
                    {
                        if (source.bytes[cursor] == (uint8_t)'-' &&
                            source.bytes[cursor + 1u] == (uint8_t)'-')
                        {
                            uint32_t end = cursor + 2u;
                            while (end < source.byte_size && space(source.bytes[end])) ++end;
                            if (end < source.byte_size && source.bytes[end] == (uint8_t)'>')
                            {
                                cursor = end + 1u;
                                closed = true;
                                break;
                            }
                        }
                        ++cursor;
                    }
                    if (!closed) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    continue;
                }
                const uint32_t tag_begin = cursor++;
                const bool closing = cursor < source.byte_size && source.bytes[cursor] == (uint8_t)'/';
                if (closing) ++cursor;
                if (cursor < source.byte_size && source.bytes[cursor] == (uint8_t)'!')
                {
                    if (closing || cursor + 8u > source.byte_size ||
                        !equal_literal(source.bytes + cursor + 1u, 7u, "doctype", 7u, true))
                        return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    const uint32_t declaration = cursor + 1u;
                    cursor += 8u;
                    while (cursor < source.byte_size && source.bytes[cursor] != (uint8_t)'>')
                        ++cursor;
                    if (cursor == source.byte_size) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    const uint8_t* text = source.bytes + declaration;
                    const uint32_t size = cursor - declaration;
                    if (!html20_declaration(text, size)) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    if (first_content == source.byte_size) first_content = cursor + 1u;
                    ++cursor;
                    continue;
                }
                const uint32_t name_begin = cursor;
                while (cursor < source.byte_size && name_byte(source.bytes[cursor])) ++cursor;
                if (cursor == name_begin || !name_start(source.bytes[name_begin])) continue;
                const uint32_t name_size = cursor - name_begin;
                const uint8_t* name = source.bytes + name_begin;
                while (cursor < source.byte_size && source.bytes[cursor] != (uint8_t)'>') ++cursor;
                if (cursor == source.byte_size) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                const uint32_t tag_end = cursor + 1u;
                if (html20_named(name, name_size, "html", 4u))
                {
                    if (closing)
                    {
                        if (first_body == source.byte_size) first_body = tag_begin;
                    }
                    else if (first_content == source.byte_size) first_content = tag_end;
                }
                else if (html20_named(name, name_size, "head", 4u)) has_head = true;
                else if (html401_profile() && html20_mode_ == 2u &&
                    html20_named(name, name_size, "frameset", 8u)) has_body = true;
                else if (html20_named(name, name_size, "body", 4u))
                {
                    has_body = true;
                    if (first_body == source.byte_size) first_body = tag_begin;
                }
                if (first_content == source.byte_size && !closing &&
                    !html20_named(name, name_size, "html", 4u) &&
                    !html20_named(name, name_size, "head", 4u) &&
                    !html20_named(name, name_size, "body", 4u)) first_content = tag_begin;
                if (first_body == source.byte_size && !closing &&
                    !html20_named(name, name_size, "html", 4u) &&
                    !html20_named(name, name_size, "head", 4u) &&
                    !html20_named(name, name_size, "body", 4u) &&
                    !html20_head_element(name, name_size)) first_body = tag_begin;
                cursor = tag_end;
                if (!closing && (html20_named(name, name_size, "title", 5u) ||
                    html20_named(name, name_size, "textarea", 8u) ||
                    ((html_profile_ == ATHENA_HTML_PROFILE_HTML_3_2 ||
                        html401_profile()) &&
                        (html20_named(name, name_size, "style", 5u) ||
                            html20_named(name, name_size, "script", 6u)))))
                {
                    while (cursor < source.byte_size &&
                        !html1_raw_end(source.bytes, source.byte_size, cursor, name, name_size))
                        ++cursor;
                    if (cursor == source.byte_size) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    cursor += name_size + 2u;
                    while (cursor < source.byte_size && space(source.bytes[cursor])) ++cursor;
                    if (cursor == source.byte_size || source.bytes[cursor] != (uint8_t)'>')
                        return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    ++cursor;
                }
            }
            if (has_head && has_body)
            {
                normalized = source;
                return ATHENA_STATUS_SUCCESS;
            }
            if (first_content > source.byte_size || first_body > source.byte_size ||
                first_body < first_content) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            athena_status_t status = html20_append(source.bytes, first_content);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            if (!has_head)
            {
                status = html20_literal("<head>", 6u);
                if (status != ATHENA_STATUS_SUCCESS) return status;
            }
            if (!has_body)
            {
                status = html20_append(source.bytes + first_content, first_body - first_content);
                if (status != ATHENA_STATUS_SUCCESS) return status;
                status = has_head ? html20_literal("<body>", 6u) :
                    html20_literal("</head><body>", 13u);
                if (status != ATHENA_STATUS_SUCCESS) return status;
                status = html20_append(source.bytes + first_body, source.byte_size - first_body);
                normalized = source;
                normalized.bytes = html20_normalized_.data();
                normalized.byte_size = html20_normalized_.size();
                return status;
            }
            status = html20_append(source.bytes + first_content, first_body - first_content);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            status = html20_literal("</head>", 7u);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            status = html20_append(source.bytes + first_body, source.byte_size - first_body);
            normalized = source;
            normalized.bytes = html20_normalized_.data();
            normalized.byte_size = html20_normalized_.size();
            return status;
        }

        uint16_t html20_attribute(const athena_dom_node_t& node,
            const char* name, uint32_t name_size) const ATHENA_NOEXCEPT
        {
            for (uint16_t index = node.first_attribute;
                index < node.first_attribute + node.attribute_count; ++index)
            {
                const athena_dom_attribute_t& attribute = attributes_[index];
                if (html20_named(bytes(strings_[attribute.name_id]),
                    strings_[attribute.name_id].size, name, name_size)) return attribute.value_id;
            }
            return ATHENA_INVALID_ID16;
        }

        bool html20_number(uint16_t id) const ATHENA_NOEXCEPT
        {
            return id != ATHENA_INVALID_ID16 && html1_ascii_number(strings_[id]);
        }

        uint8_t html32_length(uint16_t id, float* result) const ATHENA_NOEXCEPT
        {
            if (id == ATHENA_INVALID_ID16) return 0u;
            const athena_interned_string_t& string = strings_[id];
            if (string.size == 0u) return 0u;
            uint32_t value = 0u;
            const uint8_t* data = bytes(string);
            for (uint16_t index = 0u; index < string.size; ++index)
            {
                if (data[index] >= (uint8_t)'0' && data[index] <= (uint8_t)'9')
                {
                    if (value > 65535u) return 0u;
                    value = value * 10u + (uint32_t)(data[index] - (uint8_t)'0');
                    continue;
                }
                if (data[index] == (uint8_t)'%' && index + 1u == string.size && index != 0u)
                {
                    *result = (float)value;
                    return 2u;
                }
                return 0u;
            }
            *result = (float)value;
            return 1u;
        }

        bool html32_color(uint16_t id, uint32_t* rgba) const ATHENA_NOEXCEPT
        {
            if (id == ATHENA_INVALID_ID16) return false;
            const athena_interned_string_t& string = strings_[id];
            const uint8_t* data = bytes(string);
            if (string.size == 7u && data[0] == (uint8_t)'#')
            {
                uint32_t value = 0u;
                for (uint16_t index = 1u; index < 7u; ++index)
                {
                    const uint8_t c = data[index];
                    uint8_t digit = 0u;
                    if (c >= (uint8_t)'0' && c <= (uint8_t)'9') digit = (uint8_t)(c - (uint8_t)'0');
                    else if (c >= (uint8_t)'a' && c <= (uint8_t)'f') digit = (uint8_t)(c - (uint8_t)'a' + 10u);
                    else if (c >= (uint8_t)'A' && c <= (uint8_t)'F') digit = (uint8_t)(c - (uint8_t)'A' + 10u);
                    else return false;
                    value = (value << 4u) | digit;
                }
                *rgba = (value << 8u) | 255u;
                return true;
            }
            struct named_color { const char* name; uint32_t rgba; };
            static const named_color colors[] = {
                {"aqua", 0x00FFFFFFu}, {"black", 0x000000FFu}, {"blue", 0x0000FFFFu},
                {"fuchsia", 0xFF00FFFFu}, {"gray", 0x808080FFu}, {"green", 0x008000FFu},
                {"lime", 0x00FF00FFu}, {"maroon", 0x800000FFu}, {"navy", 0x000080FFu},
                {"olive", 0x808000FFu}, {"purple", 0x800080FFu}, {"red", 0xFF0000FFu},
                {"silver", 0xC0C0C0FFu}, {"teal", 0x008080FFu}, {"white", 0xFFFFFFFFu},
                {"yellow", 0xFFFF00FFu}
            };
            for (uint16_t index = 0u; index < sizeof(colors) / sizeof(colors[0]); ++index)
                if (html20_named(data, string.size, colors[index].name,
                    (uint32_t)strlen(colors[index].name)))
                {
                    *rgba = colors[index].rgba;
                    return true;
                }
            return false;
        }

        int16_t html32_font_size(uint16_t id) const ATHENA_NOEXCEPT
        {
            if (id == ATHENA_INVALID_ID16) return 0;
            const athena_interned_string_t& string = strings_[id];
            const uint8_t* data = bytes(string);
            uint16_t cursor = 0u;
            int16_t sign = 1;
            if (cursor < string.size && (data[cursor] == (uint8_t)'+' ||
                data[cursor] == (uint8_t)'-'))
            {
                sign = data[cursor] == (uint8_t)'-' ? -1 : 1;
                ++cursor;
            }
            if (cursor + 1u != string.size || data[cursor] < (uint8_t)'1' ||
                data[cursor] > (uint8_t)'7') return 0;
            return (int16_t)(sign * (int16_t)(data[cursor] - (uint8_t)'0'));
        }

        uint8_t html32_attributes(const athena_dom_node_t& node) const ATHENA_NOEXCEPT
        {
            const athena_interned_string_t& tag = strings_[node.name_id];
            const uint8_t* tag_name = bytes(tag);
            for (uint16_t index = node.first_attribute;
                index < node.first_attribute + node.attribute_count; ++index)
            {
                const athena_dom_attribute_t& attribute = attributes_[index];
                const athena_interned_string_t& name_record = strings_[attribute.name_id];
                const uint8_t* name = bytes(name_record);
                const uint16_t size = name_record.size;
                bool allowed = false;
                if (html20_named(tag_name, tag.size, "table", 5u))
                    allowed = html20_named(name, size, "align", 5u) ||
                        html20_named(name, size, "width", 5u) ||
                        html20_named(name, size, "border", 6u) ||
                        html20_named(name, size, "cellspacing", 11u) ||
                        html20_named(name, size, "cellpadding", 11u);
                else if (html20_named(tag_name, tag.size, "caption", 7u))
                    allowed = html20_named(name, size, "align", 5u);
                else if (html20_named(tag_name, tag.size, "tr", 2u))
                    allowed = html20_named(name, size, "align", 5u) ||
                        html20_named(name, size, "valign", 6u);
                else if (html20_named(tag_name, tag.size, "th", 2u) ||
                    html20_named(tag_name, tag.size, "td", 2u))
                    allowed = html20_named(name, size, "nowrap", 6u) ||
                        html20_named(name, size, "rowspan", 7u) ||
                        html20_named(name, size, "colspan", 7u) ||
                        html20_named(name, size, "align", 5u) ||
                        html20_named(name, size, "valign", 6u) ||
                        html20_named(name, size, "width", 5u) ||
                        html20_named(name, size, "height", 6u);
                else if (html20_named(tag_name, tag.size, "font", 4u) ||
                    html20_named(tag_name, tag.size, "basefont", 8u))
                    allowed = html20_named(name, size, "size", 4u) ||
                        (html20_named(tag_name, tag.size, "font", 4u) &&
                            html20_named(name, size, "color", 5u));
                else if (html20_named(tag_name, tag.size, "body", 4u))
                    allowed = html20_named(name, size, "background", 10u) ||
                        html20_named(name, size, "bgcolor", 7u) ||
                        html20_named(name, size, "text", 4u) ||
                        html20_named(name, size, "link", 4u) ||
                        html20_named(name, size, "vlink", 5u) ||
                        html20_named(name, size, "alink", 5u);
                else if (html20_named(tag_name, tag.size, "hr", 2u))
                    allowed = html20_named(name, size, "align", 5u) ||
                        html20_named(name, size, "noshade", 7u) ||
                        html20_named(name, size, "size", 4u) ||
                        html20_named(name, size, "width", 5u);
                else if (html20_named(tag_name, tag.size, "ol", 2u))
                    allowed = html20_named(name, size, "type", 4u) ||
                        html20_named(name, size, "start", 5u) ||
                        html20_named(name, size, "compact", 7u);
                else if (html20_named(tag_name, tag.size, "ul", 2u))
                    allowed = html20_named(name, size, "type", 4u) ||
                        html20_named(name, size, "compact", 7u);
                else if (html20_named(tag_name, tag.size, "li", 2u))
                    allowed = html20_named(name, size, "type", 4u) ||
                        html20_named(name, size, "value", 5u);
                else if (html20_named(tag_name, tag.size, "br", 2u))
                    allowed = html20_named(name, size, "clear", 5u);
                else if (html20_named(tag_name, tag.size, "map", 3u))
                    allowed = html20_named(name, size, "id", 2u) ||
                        html20_named(name, size, "name", 4u);
                else if (html20_named(tag_name, tag.size, "area", 4u))
                    allowed = html20_named(name, size, "shape", 5u) ||
                        html20_named(name, size, "coords", 6u) ||
                        html20_named(name, size, "href", 4u) ||
                        html20_named(name, size, "nohref", 6u) ||
                        html20_named(name, size, "alt", 3u);
                else if (html20_named(tag_name, tag.size, "applet", 6u))
                    allowed = html20_named(name, size, "codebase", 8u) ||
                        html20_named(name, size, "code", 4u) ||
                        html20_named(name, size, "alt", 3u) ||
                        html20_named(name, size, "name", 4u) ||
                        html20_named(name, size, "width", 5u) ||
                        html20_named(name, size, "height", 6u) ||
                        html20_named(name, size, "align", 5u) ||
                        html20_named(name, size, "hspace", 6u) ||
                        html20_named(name, size, "vspace", 6u);
                else if (html20_named(tag_name, tag.size, "param", 5u))
                    allowed = html20_named(name, size, "name", 4u) ||
                        html20_named(name, size, "value", 5u);
                else if (html20_named(tag_name, tag.size, "a", 1u))
                    allowed = html20_named(name, size, "name", 4u) ||
                        html20_named(name, size, "href", 4u) ||
                        html20_named(name, size, "rel", 3u) ||
                        html20_named(name, size, "rev", 3u) ||
                        html20_named(name, size, "title", 5u);
                else if (html20_named(tag_name, tag.size, "link", 4u))
                    allowed = html20_named(name, size, "href", 4u) ||
                        html20_named(name, size, "rel", 3u) ||
                        html20_named(name, size, "rev", 3u) ||
                        html20_named(name, size, "title", 5u);
                else if (html20_named(tag_name, tag.size, "img", 3u))
                    allowed = html20_named(name, size, "src", 3u) ||
                        html20_named(name, size, "alt", 3u) ||
                        html20_named(name, size, "align", 5u) ||
                        html20_named(name, size, "ismap", 5u) ||
                        html20_named(name, size, "width", 5u) ||
                        html20_named(name, size, "height", 6u) ||
                        html20_named(name, size, "border", 6u) ||
                        html20_named(name, size, "hspace", 6u) ||
                        html20_named(name, size, "vspace", 6u) ||
                        html20_named(name, size, "usemap", 6u);
                else if (html20_named(tag_name, tag.size, "p", 1u) ||
                    html20_named(tag_name, tag.size, "div", 3u) ||
                    html20_heading(tag_name, tag.size))
                    allowed = html20_named(name, size, "align", 5u);
                else
                    return 0u;
                if (!allowed) return 2u;
                const uint16_t value = attribute.value_id;
                if ((html20_named(name, size, "border", 6u) ||
                    html20_named(name, size, "cellspacing", 11u) ||
                    html20_named(name, size, "cellpadding", 11u) ||
                    html20_named(name, size, "hspace", 6u) ||
                    html20_named(name, size, "vspace", 6u) ||
                    (html20_named(name, size, "width", 5u) &&
                        !html20_named(tag_name, tag.size, "table", 5u) &&
                        !html20_named(tag_name, tag.size, "hr", 2u)) ||
                    html20_named(name, size, "height", 6u) ||
                    (html20_named(name, size, "size", 4u) &&
                        html20_named(tag_name, tag.size, "hr", 2u)) ||
                    (html20_named(name, size, "start", 5u) &&
                        html20_named(tag_name, tag.size, "ol", 2u)) ||
                    (html20_named(name, size, "value", 5u) &&
                        html20_named(tag_name, tag.size, "li", 2u))) &&
                    !html20_number(value)) return 2u;
                if (html20_named(name, size, "rowspan", 7u) ||
                    html20_named(name, size, "colspan", 7u))
                {
                    float span = 0.0f;
                    if (html32_length(value, &span) != 1u || span < 1.0f || span > 255.0f)
                        return 2u;
                }
                if (html20_named(name, size, "color", 5u) ||
                    html20_named(name, size, "bgcolor", 7u) ||
                    html20_named(name, size, "text", 4u) ||
                    html20_named(name, size, "link", 4u) ||
                    html20_named(name, size, "vlink", 5u) ||
                    html20_named(name, size, "alink", 5u))
                {
                    uint32_t color = 0u;
                    if (!html32_color(value, &color)) return 2u;
                }
                if (html20_named(name, size, "width", 5u) &&
                    (html20_named(tag_name, tag.size, "table", 5u) ||
                        html20_named(tag_name, tag.size, "hr", 2u)))
                {
                    float length = 0.0f;
                    if (html32_length(value, &length) == 0u) return 2u;
                }
                if (html20_named(name, size, "size", 4u) &&
                    (html20_named(tag_name, tag.size, "font", 4u) ||
                        html20_named(tag_name, tag.size, "basefont", 8u)) &&
                    (html32_font_size(value) == 0 ||
                        (html20_named(tag_name, tag.size, "basefont", 8u) &&
                            !html20_number(value)))) return 2u;
                if (html20_named(name, size, "align", 5u))
                {
                    const athena_interned_string_t& align = strings_[value];
                    const uint8_t* text = bytes(align);
                    const uint16_t text_size = align.size;
                    const bool ordinary = html20_named(text, text_size, "left", 4u) ||
                        html20_named(text, text_size, "center", 6u) ||
                        html20_named(text, text_size, "right", 5u);
                    const bool vertical = html20_named(text, text_size, "top", 3u) ||
                        html20_named(text, text_size, "middle", 6u) ||
                        html20_named(text, text_size, "bottom", 6u);
                    const bool image = ordinary || vertical;
                    if (html20_named(tag_name, tag.size, "caption", 7u) &&
                        !html20_named(text, text_size, "top", 3u) &&
                        !html20_named(text, text_size, "bottom", 6u)) return 2u;
                    if (!html20_named(tag_name, tag.size, "caption", 7u) &&
                        !html20_named(tag_name, tag.size, "img", 3u) &&
                        !html20_named(tag_name, tag.size, "applet", 6u) && !ordinary)
                        return 2u;
                    if ((html20_named(tag_name, tag.size, "img", 3u) ||
                        html20_named(tag_name, tag.size, "applet", 6u)) && !image)
                        return 2u;
                }
                if (html20_named(name, size, "valign", 6u) &&
                    !html20_named(bytes(strings_[value]), strings_[value].size, "top", 3u) &&
                    !html20_named(bytes(strings_[value]), strings_[value].size, "middle", 6u) &&
                    !html20_named(bytes(strings_[value]), strings_[value].size, "bottom", 6u))
                    return 2u;
                if (html20_named(name, size, "shape", 5u) &&
                    !html20_named(bytes(strings_[value]), strings_[value].size, "rect", 4u) &&
                    !html20_named(bytes(strings_[value]), strings_[value].size, "circle", 6u) &&
                    !html20_named(bytes(strings_[value]), strings_[value].size, "poly", 4u))
                    return 2u;
                if (html20_named(name, size, "clear", 5u) &&
                    !html20_named(bytes(strings_[value]), strings_[value].size, "left", 4u) &&
                    !html20_named(bytes(strings_[value]), strings_[value].size, "all", 3u) &&
                    !html20_named(bytes(strings_[value]), strings_[value].size, "right", 5u) &&
                    !html20_named(bytes(strings_[value]), strings_[value].size, "none", 4u))
                    return 2u;
                if ((html20_named(name, size, "nowrap", 6u) ||
                    html20_named(name, size, "nohref", 6u) ||
                    html20_named(name, size, "noshade", 7u) ||
                    html20_named(name, size, "compact", 7u) ||
                    html20_named(name, size, "ismap", 5u)) &&
                    strings_[value].size != 0u &&
                    !html20_named(bytes(strings_[value]), strings_[value].size,
                        reinterpret_cast<const char*>(name), size)) return 2u;
            }
            if (html20_named(tag_name, tag.size, "applet", 6u) &&
                (html20_attribute(node, "code", 4u) == ATHENA_INVALID_ID16 ||
                    html20_attribute(node, "width", 5u) == ATHENA_INVALID_ID16 ||
                    html20_attribute(node, "height", 6u) == ATHENA_INVALID_ID16)) return 2u;
            if (html20_named(tag_name, tag.size, "area", 4u) &&
                html20_attribute(node, "alt", 3u) == ATHENA_INVALID_ID16) return 2u;
            if (html20_named(tag_name, tag.size, "param", 5u) &&
                html20_attribute(node, "name", 4u) == ATHENA_INVALID_ID16) return 2u;
            if (html20_named(tag_name, tag.size, "img", 3u) &&
                html20_attribute(node, "src", 3u) == ATHENA_INVALID_ID16) return 2u;
            return 1u;
        }

        uint8_t xhtml_attribute(const athena_dom_node_t& node,
            const athena_dom_attribute_t& attribute) const ATHENA_NOEXCEPT
        {
            const athena_interned_string_t& name_record = strings_[attribute.name_id];
            const uint8_t* name = bytes(name_record);
            const uint16_t size = name_record.size;
            if (html20_named(name, size, "xmlns", 5u))
            {
                if (!xhtml_named(node, "html", 4u) ||
                    !equal_literal(bytes(strings_[attribute.value_id]),
                        strings_[attribute.value_id].size, "http://www.w3.org/1999/xhtml",
                        sizeof("http://www.w3.org/1999/xhtml") - 1u)) return 2u;
                return 1u;
            }
            if (html20_named(name, size, "xml:lang", 8u)) return 1u;
            if (html20_named(name, size, "xml:space", 9u))
            {
                if ((!xhtml_named(node, "pre", 3u) && !xhtml_named(node, "style", 5u) &&
                    !xhtml_named(node, "script", 6u)) ||
                    !html20_named(bytes(strings_[attribute.value_id]),
                        strings_[attribute.value_id].size, "preserve", 8u)) return 2u;
                return 1u;
            }
            if (html_profile_ == ATHENA_HTML_PROFILE_XHTML_1_1 &&
                xhtml_named(node, "rt", 2u) && html20_named(name, size, "rbspan", 6u))
                return html20_number(attribute.value_id) &&
                    bytes(strings_[attribute.value_id])[0] != (uint8_t)'0' ? 1u : 2u;
            return 0u;
        }

        uint8_t html401_attributes(const athena_dom_node_t& node) const ATHENA_NOEXCEPT
        {
            const athena_interned_string_t& tag = strings_[node.name_id];
            const uint8_t* tag_name = bytes(tag);
            for (uint16_t index = node.first_attribute;
                index < node.first_attribute + node.attribute_count; ++index)
            {
                const athena_dom_attribute_t& attribute = attributes_[index];
                const athena_interned_string_t& name_record = strings_[attribute.name_id];
                const uint8_t* name = bytes(name_record);
                const uint16_t size = name_record.size;
                if (xhtml_profile())
                {
                    const uint8_t special = xhtml_attribute(node, attribute);
                    if (special == 2u) return 2u;
                    if (special == 1u) continue;
                    if (html20_mode_ == 0u && html20_named(name, size, "target", 6u)) return 2u;
                    if (html_profile_ == ATHENA_HTML_PROFILE_XHTML_1_1 &&
                        html20_named(name, size, "name", 4u) &&
                        (html20_named(tag_name, tag.size, "a", 1u) ||
                            html20_named(tag_name, tag.size, "map", 3u) ||
                            html20_named(tag_name, tag.size, "img", 3u) ||
                            html20_named(tag_name, tag.size, "form", 4u))) return 2u;
                }
                if (html20_named(name, size, "id", 2u) ||
                    html20_named(name, size, "class", 5u) ||
                    html20_named(name, size, "style", 5u) ||
                    html20_named(name, size, "title", 5u) ||
                    html20_named(name, size, "lang", 4u))
                {
                    if (html20_named(name, size, "id", 2u) &&
                        strings_[attribute.value_id].size == 0u) return 2u;
                    continue;
                }
                if (html20_named(name, size, "dir", 3u))
                {
                    if (!html20_named(bytes(strings_[attribute.value_id]),
                        strings_[attribute.value_id].size, "ltr", 3u) &&
                        !html20_named(bytes(strings_[attribute.value_id]),
                            strings_[attribute.value_id].size, "rtl", 3u)) return 2u;
                    continue;
                }
                if (html20_named(name, size, "onclick", 7u) ||
                    html20_named(name, size, "ondblclick", 10u) ||
                    html20_named(name, size, "onmousedown", 11u) ||
                    html20_named(name, size, "onmouseup", 9u) ||
                    html20_named(name, size, "onmouseover", 10u) ||
                    html20_named(name, size, "onmousemove", 11u) ||
                    html20_named(name, size, "onmouseout", 10u) ||
                    html20_named(name, size, "onkeypress", 10u) ||
                    html20_named(name, size, "onkeydown", 9u) ||
                    html20_named(name, size, "onkeyup", 7u)) continue;
                if (html20_named(tag_name, tag.size, "body", 4u) &&
                    (html20_named(name, size, "onload", 6u) ||
                        html20_named(name, size, "onunload", 8u))) continue;
                if (html20_named(tag_name, tag.size, "form", 4u) &&
                    (html20_named(name, size, "onsubmit", 8u) ||
                        html20_named(name, size, "onreset", 7u))) continue;
                if ((html20_named(tag_name, tag.size, "a", 1u) ||
                    html20_named(tag_name, tag.size, "area", 4u) ||
                    html20_named(tag_name, tag.size, "label", 5u) ||
                    html20_named(tag_name, tag.size, "input", 5u) ||
                    html20_named(tag_name, tag.size, "select", 6u) ||
                    html20_named(tag_name, tag.size, "textarea", 8u) ||
                    html20_named(tag_name, tag.size, "button", 6u)) &&
                    (html20_named(name, size, "onfocus", 7u) ||
                        html20_named(name, size, "onblur", 6u))) continue;
                if ((html20_named(tag_name, tag.size, "input", 5u) ||
                    html20_named(tag_name, tag.size, "select", 6u) ||
                    html20_named(tag_name, tag.size, "textarea", 8u)) &&
                    html20_named(name, size, "onchange", 8u)) continue;
                if ((html20_named(tag_name, tag.size, "input", 5u) ||
                    html20_named(tag_name, tag.size, "textarea", 8u)) &&
                    html20_named(name, size, "onselect", 8u)) continue;
                if (html20_mode_ == 0u &&
                    ((html20_named(tag_name, tag.size, "body", 4u) &&
                        (html20_named(name, size, "background", 10u) ||
                            html20_named(name, size, "bgcolor", 7u) ||
                            html20_named(name, size, "text", 4u) ||
                            html20_named(name, size, "link", 4u) ||
                            html20_named(name, size, "vlink", 5u) ||
                            html20_named(name, size, "alink", 5u))) ||
                    ((html20_named(tag_name, tag.size, "p", 1u) ||
                        html20_named(tag_name, tag.size, "div", 3u) ||
                        html20_heading(tag_name, tag.size)) &&
                        html20_named(name, size, "align", 5u)) ||
                    (html20_named(tag_name, tag.size, "hr", 2u) &&
                        (html20_named(name, size, "align", 5u) ||
                            html20_named(name, size, "noshade", 7u) ||
                            html20_named(name, size, "size", 4u) ||
                            html20_named(name, size, "width", 5u))) ||
                    ((html20_named(tag_name, tag.size, "ol", 2u) ||
                        html20_named(tag_name, tag.size, "ul", 2u) ||
                        html20_named(tag_name, tag.size, "li", 2u) ||
                        html20_named(tag_name, tag.size, "dl", 2u)) &&
                        (html20_named(name, size, "type", 4u) ||
                            html20_named(name, size, "start", 5u) ||
                            html20_named(name, size, "compact", 7u))))) return 2u;
                if (html20_named(tag_name, tag.size, "button", 6u))
                {
                    if (html20_named(name, size, "name", 4u) ||
                        html20_named(name, size, "value", 5u) ||
                        html20_named(name, size, "type", 4u) ||
                        html20_named(name, size, "disabled", 8u) ||
                        html20_named(name, size, "tabindex", 8u) ||
                        html20_named(name, size, "accesskey", 9u)) continue;
                    return 2u;
                }
                if (html20_named(tag_name, tag.size, "object", 6u))
                {
                    if (html20_named(name, size, "declare", 7u) ||
                        html20_named(name, size, "classid", 7u) ||
                        html20_named(name, size, "codebase", 8u) ||
                        html20_named(name, size, "data", 4u) ||
                        html20_named(name, size, "type", 4u) ||
                        html20_named(name, size, "codetype", 8u) ||
                        html20_named(name, size, "archive", 7u) ||
                        html20_named(name, size, "standby", 7u) ||
                        html20_named(name, size, "height", 6u) ||
                        html20_named(name, size, "width", 5u) ||
                        html20_named(name, size, "usemap", 6u) ||
                        html20_named(name, size, "name", 4u) ||
                        html20_named(name, size, "tabindex", 8u)) continue;
                    return 2u;
                }
                if (html20_named(tag_name, tag.size, "param", 5u))
                {
                    if (html20_named(name, size, "name", 4u) ||
                        html20_named(name, size, "value", 5u) ||
                        html20_named(name, size, "valuetype", 9u) ||
                        html20_named(name, size, "type", 4u)) continue;
                    return 2u;
                }
                if (html20_named(tag_name, tag.size, "optgroup", 8u))
                {
                    if (html20_named(name, size, "label", 5u) ||
                        html20_named(name, size, "disabled", 8u)) continue;
                    return 2u;
                }
                if (html20_named(tag_name, tag.size, "bdo", 3u))
                {
                    if (html20_named(name, size, "dir", 3u)) continue;
                    return 2u;
                }
                if (html20_named(tag_name, tag.size, "script", 6u))
                {
                    if (html20_named(name, size, "src", 3u) ||
                        html20_named(name, size, "charset", 7u) ||
                        html20_named(name, size, "type", 4u) ||
                        html20_named(name, size, "language", 8u) ||
                        html20_named(name, size, "defer", 5u)) continue;
                    return 2u;
                }
                if (html20_named(tag_name, tag.size, "style", 5u))
                {
                    if (html20_named(name, size, "type", 4u) ||
                        html20_named(name, size, "media", 5u) ||
                        html20_named(name, size, "title", 5u)) continue;
                    return 2u;
                }
                if (html20_named(tag_name, tag.size, "fieldset", 8u) ||
                    html20_named(tag_name, tag.size, "noscript", 8u) ||
                    html20_named(tag_name, tag.size, "noframes", 8u) ||
                    html20_named(tag_name, tag.size, "abbr", 4u) ||
                    html20_named(tag_name, tag.size, "acronym", 7u) ||
                    html20_named(tag_name, tag.size, "span", 4u) ||
                    html20_named(tag_name, tag.size, "del", 3u) ||
                    html20_named(tag_name, tag.size, "ins", 3u) ||
                    html20_named(tag_name, tag.size, "q", 1u))
                {
                    if (html20_named(name, size, "cite", 4u) ||
                        html20_named(name, size, "datetime", 8u)) continue;
                    if (html20_named(tag_name, tag.size, "del", 3u) ||
                        html20_named(tag_name, tag.size, "ins", 3u) ||
                        html20_named(tag_name, tag.size, "q", 1u)) continue;
                    return 2u;
                }
                if (html20_named(tag_name, tag.size, "label", 5u) ||
                    html20_named(tag_name, tag.size, "legend", 6u))
                {
                    if (html20_named(name, size, "for", 3u) ||
                        html20_named(name, size, "accesskey", 9u) ||
                        (html20_mode_ != 0u && html20_named(name, size, "align", 5u))) continue;
                    return 2u;
                }
                if (html20_named(tag_name, tag.size, "col", 3u) ||
                    html20_named(tag_name, tag.size, "colgroup", 8u))
                {
                    if (html20_named(name, size, "span", 4u) ||
                        html20_named(name, size, "width", 5u) ||
                        html20_named(name, size, "align", 5u) ||
                        html20_named(name, size, "valign", 6u) ||
                        html20_named(name, size, "char", 4u) ||
                        html20_named(name, size, "charoff", 7u)) continue;
                    return 2u;
                }
                if (html20_named(tag_name, tag.size, "thead", 5u) ||
                    html20_named(tag_name, tag.size, "tbody", 5u) ||
                    html20_named(tag_name, tag.size, "tfoot", 5u) ||
                    html20_named(tag_name, tag.size, "tr", 2u))
                {
                    if (html20_named(name, size, "align", 5u) ||
                        html20_named(name, size, "valign", 6u) ||
                        (html20_mode_ != 0u && html20_named(name, size, "bgcolor", 7u))) continue;
                    return 2u;
                }
                if (html20_named(tag_name, tag.size, "th", 2u) ||
                    html20_named(tag_name, tag.size, "td", 2u))
                {
                    if (html20_named(name, size, "abbr", 4u) ||
                        html20_named(name, size, "axis", 4u) ||
                        html20_named(name, size, "headers", 7u) ||
                        html20_named(name, size, "scope", 5u) ||
                        html20_named(name, size, "char", 4u) ||
                        html20_named(name, size, "charoff", 7u) ||
                        html20_named(name, size, "rowspan", 7u) ||
                        html20_named(name, size, "colspan", 7u) ||
                        html20_named(name, size, "align", 5u) ||
                        html20_named(name, size, "valign", 6u) ||
                        (html20_mode_ != 0u &&
                            (html20_named(name, size, "nowrap", 6u) ||
                                html20_named(name, size, "width", 5u) ||
                                html20_named(name, size, "height", 6u) ||
                                html20_named(name, size, "bgcolor", 7u)))) continue;
                    return 2u;
                }
                if (html20_named(tag_name, tag.size, "table", 5u))
                {
                    if (html20_named(name, size, "summary", 7u) ||
                        html20_named(name, size, "frame", 5u) ||
                        html20_named(name, size, "rules", 5u) ||
                        (html20_mode_ != 0u && html20_named(name, size, "bgcolor", 7u))) continue;
                    if (html20_named(name, size, "width", 5u))
                    {
                        float length = 0.0f;
                        if (html32_length(attribute.value_id, &length) == 0u) return 2u;
                        continue;
                    }
                    if (html20_named(name, size, "border", 6u) ||
                        html20_named(name, size, "cellspacing", 11u) ||
                        html20_named(name, size, "cellpadding", 11u))
                    {
                        if (!html20_number(attribute.value_id)) return 2u;
                        continue;
                    }
                    if (html20_mode_ != 0u && html20_named(name, size, "align", 5u))
                    {
                        const athena_interned_string_t& align = strings_[attribute.value_id];
                        if (!html20_named(bytes(align), align.size, "left", 4u) &&
                            !html20_named(bytes(align), align.size, "center", 6u) &&
                            !html20_named(bytes(align), align.size, "right", 5u)) return 2u;
                        continue;
                    }
                    return 2u;
                }
                if (html20_named(tag_name, tag.size, "caption", 7u) &&
                    html20_mode_ == 0u && html20_named(name, size, "align", 5u)) return 2u;
                if (html20_named(tag_name, tag.size, "input", 5u))
                {
                    if (html20_named(name, size, "type", 4u) ||
                        html20_named(name, size, "name", 4u) ||
                        html20_named(name, size, "value", 5u) ||
                        html20_named(name, size, "src", 3u) ||
                        html20_named(name, size, "checked", 7u) ||
                        html20_named(name, size, "size", 4u) ||
                        html20_named(name, size, "maxlength", 9u) ||
                        html20_named(name, size, "align", 5u) ||
                        html20_named(name, size, "disabled", 8u) ||
                        html20_named(name, size, "readonly", 8u) ||
                        html20_named(name, size, "alt", 3u) ||
                        html20_named(name, size, "usemap", 6u) ||
                        html20_named(name, size, "tabindex", 8u) ||
                        html20_named(name, size, "accesskey", 9u) ||
                        html20_named(name, size, "accept", 6u)) continue;
                    return 2u;
                }
                if (html20_named(tag_name, tag.size, "form", 4u))
                {
                    if (html20_named(name, size, "action", 6u) ||
                        html20_named(name, size, "method", 6u) ||
                        html20_named(name, size, "enctype", 7u) ||
                        html20_named(name, size, "accept-charset", 14u) ||
                        html20_named(name, size, "accept", 6u) ||
                        html20_named(name, size, "target", 6u) ||
                        html20_named(name, size, "name", 4u)) continue;
                    return 2u;
                }
                if (html20_named(tag_name, tag.size, "a", 1u) ||
                    html20_named(tag_name, tag.size, "area", 4u))
                {
                    if (html20_named(name, size, "href", 4u) ||
                        html20_named(name, size, "rel", 3u) ||
                        html20_named(name, size, "rev", 3u) ||
                        (html20_named(tag_name, tag.size, "a", 1u) &&
                            html20_named(name, size, "name", 4u)) ||
                        (html20_named(tag_name, tag.size, "area", 4u) &&
                            (html20_named(name, size, "nohref", 6u) ||
                                html20_named(name, size, "alt", 3u))) ||
                        html20_named(name, size, "charset", 7u) ||
                        html20_named(name, size, "type", 4u) ||
                        html20_named(name, size, "hreflang", 8u) ||
                        html20_named(name, size, "accesskey", 9u) ||
                        html20_named(name, size, "tabindex", 8u) ||
                        html20_named(name, size, "target", 6u) ||
                        html20_named(name, size, "shape", 5u) ||
                        html20_named(name, size, "coords", 6u)) continue;
                    return 2u;
                }
                if (html20_named(tag_name, tag.size, "select", 6u) ||
                    html20_named(tag_name, tag.size, "textarea", 8u))
                {
                    if (html20_named(name, size, "name", 4u) ||
                        (html20_named(tag_name, tag.size, "select", 6u) &&
                            (html20_named(name, size, "size", 4u) ||
                                html20_named(name, size, "multiple", 8u))) ||
                        (html20_named(tag_name, tag.size, "textarea", 8u) &&
                            (html20_named(name, size, "rows", 4u) ||
                                html20_named(name, size, "cols", 4u))) ||
                        html20_named(name, size, "disabled", 8u) ||
                        html20_named(name, size, "readonly", 8u) ||
                        html20_named(name, size, "tabindex", 8u) ||
                        html20_named(name, size, "accesskey", 9u)) continue;
                    return 2u;
                }
                if (html20_named(tag_name, tag.size, "option", 6u))
                {
                    if (html20_named(name, size, "selected", 8u) ||
                        html20_named(name, size, "value", 5u) ||
                        html20_named(name, size, "label", 5u) ||
                        html20_named(name, size, "disabled", 8u)) continue;
                    return 2u;
                }
                if (html20_named(tag_name, tag.size, "img", 3u))
                {
                    if (html20_named(name, size, "src", 3u) ||
                        html20_named(name, size, "alt", 3u) ||
                        html20_named(name, size, "align", 5u) ||
                        html20_named(name, size, "ismap", 5u) ||
                        html20_named(name, size, "width", 5u) ||
                        html20_named(name, size, "height", 6u) ||
                        html20_named(name, size, "border", 6u) ||
                        html20_named(name, size, "hspace", 6u) ||
                        html20_named(name, size, "vspace", 6u) ||
                        html20_named(name, size, "usemap", 6u) ||
                        html20_named(name, size, "longdesc", 8u) ||
                        html20_named(name, size, "name", 4u)) continue;
                    return 2u;
                }
                if (html20_named(tag_name, tag.size, "link", 4u))
                {
                    if (html20_named(name, size, "href", 4u) ||
                        html20_named(name, size, "rel", 3u) ||
                        html20_named(name, size, "rev", 3u) ||
                        html20_named(name, size, "type", 4u) ||
                        html20_named(name, size, "media", 5u) ||
                        html20_named(name, size, "charset", 7u) ||
                        html20_named(name, size, "hreflang", 8u)) continue;
                    return 2u;
                }
                if (html20_named(tag_name, tag.size, "meta", 4u) &&
                    html20_named(name, size, "scheme", 6u)) continue;
                if (html20_named(tag_name, tag.size, "frameset", 8u) &&
                    (html20_named(name, size, "cols", 4u) ||
                        html20_named(name, size, "rows", 4u))) continue;
                if (html20_named(tag_name, tag.size, "frame", 5u) ||
                    html20_named(tag_name, tag.size, "iframe", 6u))
                {
                    if (html20_named(name, size, "src", 3u) ||
                        html20_named(name, size, "name", 4u) ||
                        html20_named(name, size, "longdesc", 8u) ||
                        html20_named(name, size, "frameborder", 11u) ||
                        html20_named(name, size, "marginwidth", 11u) ||
                        html20_named(name, size, "marginheight", 12u) ||
                        html20_named(name, size, "noresize", 8u) ||
                        html20_named(name, size, "scrolling", 9u) ||
                        html20_named(name, size, "width", 5u) ||
                        html20_named(name, size, "height", 6u) ||
                        html20_named(name, size, "align", 5u)) continue;
                    return 2u;
                }
                return 0u;
            }
            if (!xhtml_profile() && html20_named(tag_name, tag.size, "param", 5u) &&
                html20_attribute(node, "name", 4u) == ATHENA_INVALID_ID16) return 2u;
            if (html20_named(tag_name, tag.size, "optgroup", 8u) &&
                html20_attribute(node, "label", 5u) == ATHENA_INVALID_ID16) return 2u;
            if (html20_named(tag_name, tag.size, "bdo", 3u) &&
                html20_attribute(node, "dir", 3u) == ATHENA_INVALID_ID16) return 2u;
            if (html20_named(tag_name, tag.size, "script", 6u) &&
                html20_attribute(node, "type", 4u) == ATHENA_INVALID_ID16) return 2u;
            if (html20_named(tag_name, tag.size, "style", 5u) &&
                html20_attribute(node, "type", 4u) == ATHENA_INVALID_ID16) return 2u;
            if (html20_named(tag_name, tag.size, "button", 6u))
            {
                const uint16_t type = html20_attribute(node, "type", 4u);
                if (type != ATHENA_INVALID_ID16 &&
                    !html20_named(bytes(strings_[type]), strings_[type].size, "submit", 6u) &&
                    !html20_named(bytes(strings_[type]), strings_[type].size, "reset", 5u) &&
                    !html20_named(bytes(strings_[type]), strings_[type].size, "button", 6u)) return 2u;
            }
            for (uint16_t index = node.first_attribute;
                index < node.first_attribute + node.attribute_count; ++index)
            {
                const athena_dom_attribute_t& attribute = attributes_[index];
                const athena_interned_string_t& name_record = strings_[attribute.name_id];
                const uint8_t* name = bytes(name_record);
                const uint16_t size = name_record.size;
                const uint16_t value = attribute.value_id;
                if (html20_named(tag_name, tag.size, "button", 6u) &&
                    html20_named(name, size, "type", 4u) &&
                    !html20_named(bytes(strings_[value]), strings_[value].size, "submit", 6u) &&
                    !html20_named(bytes(strings_[value]), strings_[value].size, "reset", 5u) &&
                    !html20_named(bytes(strings_[value]), strings_[value].size, "button", 6u)) return 2u;
                if (html20_named(tag_name, tag.size, "table", 5u))
                {
                    if (html20_named(name, size, "frame", 5u) &&
                        !html20_named(bytes(strings_[value]), strings_[value].size, "void", 4u) &&
                        !html20_named(bytes(strings_[value]), strings_[value].size, "above", 5u) &&
                        !html20_named(bytes(strings_[value]), strings_[value].size, "below", 5u) &&
                        !html20_named(bytes(strings_[value]), strings_[value].size, "hsides", 6u) &&
                        !html20_named(bytes(strings_[value]), strings_[value].size, "vsides", 6u) &&
                        !html20_named(bytes(strings_[value]), strings_[value].size, "lhs", 3u) &&
                        !html20_named(bytes(strings_[value]), strings_[value].size, "rhs", 3u) &&
                        !html20_named(bytes(strings_[value]), strings_[value].size, "box", 3u) &&
                        !html20_named(bytes(strings_[value]), strings_[value].size, "border", 6u)) return 2u;
                    if (html20_named(name, size, "rules", 5u) &&
                        !html20_named(bytes(strings_[value]), strings_[value].size, "none", 4u) &&
                        !html20_named(bytes(strings_[value]), strings_[value].size, "groups", 6u) &&
                        !html20_named(bytes(strings_[value]), strings_[value].size, "rows", 4u) &&
                        !html20_named(bytes(strings_[value]), strings_[value].size, "cols", 4u) &&
                        !html20_named(bytes(strings_[value]), strings_[value].size, "all", 3u)) return 2u;
                }
                if ((html20_named(tag_name, tag.size, "th", 2u) ||
                    html20_named(tag_name, tag.size, "td", 2u)) &&
                    (html20_named(name, size, "rowspan", 7u) ||
                        html20_named(name, size, "colspan", 7u)))
                {
                    float span = 0.0f;
                    if (html32_length(value, &span) != 1u || span < 1.0f || span > 255.0f)
                        return 2u;
                }
                if ((html20_named(tag_name, tag.size, "th", 2u) ||
                    html20_named(tag_name, tag.size, "td", 2u)) &&
                    html20_named(name, size, "scope", 5u) &&
                    !html20_named(bytes(strings_[value]), strings_[value].size, "row", 3u) &&
                    !html20_named(bytes(strings_[value]), strings_[value].size, "col", 3u) &&
                    !html20_named(bytes(strings_[value]), strings_[value].size, "rowgroup", 8u) &&
                    !html20_named(bytes(strings_[value]), strings_[value].size, "colgroup", 8u)) return 2u;
                if (html20_named(tag_name, tag.size, "col", 3u) ||
                    html20_named(tag_name, tag.size, "colgroup", 8u))
                {
                    if (html20_named(name, size, "span", 4u) &&
                        (!html20_number(value) || bytes(strings_[value])[0] == (uint8_t)'0')) return 2u;
                }
                if (html20_named(name, size, "charoff", 7u) && !html20_number(value)) return 2u;
                if (html20_named(name, size, "char", 4u) && strings_[value].size == 0u) return 2u;
            }
            return 1u;
        }

        bool html20_required_attributes(const athena_dom_node_t& node) const ATHENA_NOEXCEPT
        {
            const athena_interned_string_t& tag = strings_[node.name_id];
            const uint8_t* tag_name = bytes(tag);
            if (html20_named(tag_name, tag.size, "img", 3u))
                return html20_attribute(node, "src", 3u) != ATHENA_INVALID_ID16 &&
                    (!html401_profile() ||
                        html20_attribute(node, "alt", 3u) != ATHENA_INVALID_ID16);
            if (html401_profile() &&
                html20_named(tag_name, tag.size, "area", 4u))
                return html20_attribute(node, "alt", 3u) != ATHENA_INVALID_ID16;
            if (html401_profile() &&
                html20_named(tag_name, tag.size, "map", 3u))
                return html20_attribute(node, xhtml_profile() ? "id" : "name",
                    xhtml_profile() ? 2u : 4u) != ATHENA_INVALID_ID16;
            if (html20_named(tag_name, tag.size, "base", 4u) ||
                (!xhtml_profile() && html20_named(tag_name, tag.size, "link", 4u)))
                return html20_attribute(node, "href", 4u) != ATHENA_INVALID_ID16;
            if (html20_named(tag_name, tag.size, "nextid", 6u))
                return html20_attribute(node, "n", 1u) != ATHENA_INVALID_ID16;
            if (html20_named(tag_name, tag.size, "meta", 4u))
                return html20_attribute(node, "content", 7u) != ATHENA_INVALID_ID16;
            if (html20_named(tag_name, tag.size, "select", 6u))
                return xhtml_profile() || html20_attribute(node, "name", 4u) != ATHENA_INVALID_ID16;
            if (html20_named(tag_name, tag.size, "textarea", 8u))
                return (xhtml_profile() || html20_attribute(node, "name", 4u) != ATHENA_INVALID_ID16) &&
                    html20_attribute(node, "rows", 4u) != ATHENA_INVALID_ID16 &&
                    html20_attribute(node, "cols", 4u) != ATHENA_INVALID_ID16;
            if (html20_named(tag_name, tag.size, "form", 4u))
            {
                if (html401_profile() &&
                    html20_attribute(node, "action", 6u) == ATHENA_INVALID_ID16) return false;
                const uint16_t method = html20_attribute(node, "method", 6u);
                if (method != ATHENA_INVALID_ID16 &&
                    !html20_named(bytes(strings_[method]), strings_[method].size, "get", 3u) &&
                    !html20_named(bytes(strings_[method]), strings_[method].size, "post", 4u))
                    return false;
                const uint16_t enctype = html20_attribute(node, "enctype", 7u);
                if (enctype != ATHENA_INVALID_ID16 &&
                    !html20_named(bytes(strings_[enctype]), strings_[enctype].size,
                        "application/x-www-form-urlencoded",
                        sizeof("application/x-www-form-urlencoded") - 1u)) return false;
                return true;
            }
            if (!html20_named(tag_name, tag.size, "input", 5u)) return true;
            const uint16_t type = html20_attribute(node, "type", 4u);
            const athena_interned_string_t empty = {0u, 0u, 0u};
            const athena_interned_string_t& value = type == ATHENA_INVALID_ID16 ? empty : strings_[type];
            const bool text = type == ATHENA_INVALID_ID16 ||
                html20_named(bytes(value), value.size, "text", 4u);
            const bool password = html20_named(bytes(value), value.size, "password", 8u);
            const bool checkbox = html20_named(bytes(value), value.size, "checkbox", 8u);
            const bool radio = html20_named(bytes(value), value.size, "radio", 5u);
            const bool submit = html20_named(bytes(value), value.size, "submit", 6u);
            const bool reset = html20_named(bytes(value), value.size, "reset", 5u);
            const bool image = html20_named(bytes(value), value.size, "image", 5u);
            const bool hidden = html20_named(bytes(value), value.size, "hidden", 6u);
            const bool file = html401_profile() &&
                html20_named(bytes(value), value.size, "file", 4u);
            const bool button = html401_profile() &&
                html20_named(bytes(value), value.size, "button", 6u);
            if (!text && !password && !checkbox && !radio && !submit && !reset && !image && !hidden &&
                !file && !button) return false;
            const uint16_t name = html20_attribute(node, "name", 4u);
            const uint16_t initial = html20_attribute(node, "value", 5u);
            if ((text || password || checkbox || radio || image || hidden || file) &&
                name == ATHENA_INVALID_ID16)
                return false;
            if ((checkbox || radio || hidden) && initial == ATHENA_INVALID_ID16) return false;
            if (image && html20_attribute(node, "src", 3u) == ATHENA_INVALID_ID16) return false;
            return true;
        }

        bool html20_attributes(const athena_dom_node_t& node) const ATHENA_NOEXCEPT
        {
            if (html401_profile())
            {
                const uint8_t result = html401_attributes(node);
                if (result == 2u) return false;
                if (result == 1u) return html20_required_attributes(node);
            }
            if (html_profile_ == ATHENA_HTML_PROFILE_HTML_3_2 ||
                html401_profile())
            {
                const uint8_t result = html32_attributes(node);
                if (result == 2u) return false;
                if (result == 1u) return html20_required_attributes(node);
            }
            const athena_interned_string_t& tag = strings_[node.name_id];
            const uint8_t* tag_name = bytes(tag);
            for (uint16_t index = node.first_attribute;
                index < node.first_attribute + node.attribute_count; ++index)
            {
                const athena_dom_attribute_t& attribute = attributes_[index];
                const athena_interned_string_t& name_record = strings_[attribute.name_id];
                const uint8_t* name = bytes(name_record);
                const uint16_t size = name_record.size;
                bool allowed = false;
                if (html20_named(tag_name, tag.size, "a", 1u) ||
                    html20_named(tag_name, tag.size, "link", 4u))
                    allowed = html20_named(name, size, "name", 4u) ||
                        html20_named(name, size, "href", 4u) ||
                        html20_named(name, size, "rel", 3u) ||
                        html20_named(name, size, "rev", 3u) ||
                        html20_named(name, size, "urn", 3u) ||
                        html20_named(name, size, "title", 5u) ||
                        html20_named(name, size, "methods", 7u);
                else if (html20_named(tag_name, tag.size, "img", 3u))
                    allowed = html20_named(name, size, "src", 3u) ||
                        html20_named(name, size, "alt", 3u) ||
                        html20_named(name, size, "align", 5u) ||
                        html20_named(name, size, "ismap", 5u);
                else if (html20_named(tag_name, tag.size, "input", 5u))
                    allowed = html20_named(name, size, "type", 4u) ||
                        html20_named(name, size, "name", 4u) ||
                        html20_named(name, size, "value", 5u) ||
                        html20_named(name, size, "src", 3u) ||
                        html20_named(name, size, "checked", 7u) ||
                        html20_named(name, size, "size", 4u) ||
                        html20_named(name, size, "maxlength", 9u) ||
                        html20_named(name, size, "align", 5u);
                else if (html20_named(tag_name, tag.size, "form", 4u))
                    allowed = html20_named(name, size, "action", 6u) ||
                        html20_named(name, size, "method", 6u) ||
                        html20_named(name, size, "enctype", 7u);
                else if (html20_named(tag_name, tag.size, "select", 6u))
                    allowed = html20_named(name, size, "name", 4u) ||
                        html20_named(name, size, "size", 4u) ||
                        html20_named(name, size, "multiple", 8u);
                else if (html20_named(tag_name, tag.size, "option", 6u))
                    allowed = html20_named(name, size, "selected", 8u) ||
                        html20_named(name, size, "value", 5u);
                else if (html20_named(tag_name, tag.size, "textarea", 8u))
                    allowed = html20_named(name, size, "name", 4u) ||
                        html20_named(name, size, "rows", 4u) ||
                        html20_named(name, size, "cols", 4u);
                else if (html20_named(tag_name, tag.size, "base", 4u))
                    allowed = html20_named(name, size, "href", 4u);
                else if (html20_named(tag_name, tag.size, "nextid", 6u))
                    allowed = html20_named(name, size, "n", 1u);
                else if (html20_named(tag_name, tag.size, "meta", 4u))
                    allowed = html20_named(name, size, "http-equiv", 10u) ||
                        html20_named(name, size, "name", 4u) ||
                        html20_named(name, size, "content", 7u);
                else if (html20_named(tag_name, tag.size, "pre", 3u))
                    allowed = html20_named(name, size, "width", 5u);
                else if (html20_named(tag_name, tag.size, "ul", 2u) ||
                    html20_named(tag_name, tag.size, "ol", 2u) ||
                    html20_named(tag_name, tag.size, "dir", 3u) ||
                    html20_named(tag_name, tag.size, "menu", 4u) ||
                    html20_named(tag_name, tag.size, "dl", 2u))
                    allowed = html20_named(name, size, "compact", 7u);
                if (!allowed) return false;
                if (html20_named(name, size, "align", 5u) &&
                    !html20_named(bytes(strings_[attribute.value_id]),
                        strings_[attribute.value_id].size, "top", 3u) &&
                    !html20_named(bytes(strings_[attribute.value_id]),
                        strings_[attribute.value_id].size, "middle", 6u) &&
                    !html20_named(bytes(strings_[attribute.value_id]),
                        strings_[attribute.value_id].size, "bottom", 6u) &&
                    !(html_profile_ == ATHENA_HTML_PROFILE_HTML_3_2 &&
                        (html20_named(bytes(strings_[attribute.value_id]),
                            strings_[attribute.value_id].size, "left", 4u) ||
                            html20_named(bytes(strings_[attribute.value_id]),
                                strings_[attribute.value_id].size, "right", 5u)))) return false;
                if ((html20_named(name, size, "maxlength", 9u) ||
                    html20_named(name, size, "rows", 4u) ||
                    html20_named(name, size, "cols", 4u) ||
                    html20_named(name, size, "width", 5u) ||
                    html20_named(name, size, "size", 4u)) &&
                    !html20_number(attribute.value_id)) return false;
                if (html20_named(name, size, "n", 1u) &&
                    !html1_ascii_name(strings_[attribute.value_id], false)) return false;
                if ((html20_named(name, size, "http-equiv", 10u) ||
                    (html20_named(name, size, "name", 4u) &&
                        html20_named(tag_name, tag.size, "meta", 4u))) &&
                    !html1_ascii_name(strings_[attribute.value_id], true)) return false;
                if ((html20_named(name, size, "checked", 7u) ||
                    html20_named(name, size, "selected", 8u) ||
                    html20_named(name, size, "multiple", 8u) ||
                    html20_named(name, size, "ismap", 5u) ||
                    html20_named(name, size, "compact", 7u)) &&
                    strings_[attribute.value_id].size != 0u &&
                    !html20_named(bytes(strings_[attribute.value_id]),
                        strings_[attribute.value_id].size,
                        reinterpret_cast<const char*>(name), size)) return false;
            }
            return html20_required_attributes(node);
        }

        uint16_t html20_form_ancestor(uint16_t index) const ATHENA_NOEXCEPT
        {
            while (index != ATHENA_INVALID_ID16)
            {
                const athena_dom_node_t& node = nodes_[index];
                if ((node.flags & ATHENA_DOM_NODE_KIND_MASK) == ATHENA_DOM_NODE_DOCUMENT)
                    return ATHENA_INVALID_ID16;
                if (html20_named(bytes(strings_[node.name_id]), strings_[node.name_id].size,
                    "form", 4u)) return index;
                index = node.parent;
            }
            return ATHENA_INVALID_ID16;
        }

        bool html32_table_valid(const athena_dom_node_t& table) const ATHENA_NOEXCEPT
        {
            bool caption = false;
            uint16_t rows = 0u;
            for (uint16_t child = table.first_child; child != ATHENA_INVALID_ID16;
                child = nodes_[child].next_sibling)
            {
                const athena_dom_node_t& node = nodes_[child];
                if ((node.flags & ATHENA_DOM_NODE_KIND_MASK) == ATHENA_DOM_NODE_TEXT)
                {
                    const athena_interned_string_t& text = strings_[node.text_id];
                    for (uint16_t index = 0u; index < text.size; ++index)
                        if (!space(bytes(text)[index])) return false;
                    continue;
                }
                if (html20_named(bytes(strings_[node.name_id]), strings_[node.name_id].size,
                    "caption", 7u))
                {
                    if (caption || rows != 0u ||
                        (html401_profile() &&
                            !html20_named(bytes(strings_[table.name_id]),
                                strings_[table.name_id].size, "table", 5u))) return false;
                    caption = true;
                    continue;
                }
                if (!html20_named(bytes(strings_[node.name_id]), strings_[node.name_id].size,
                    "tr", 2u)) return false;
                ++rows;
                for (uint16_t cell = node.first_child; cell != ATHENA_INVALID_ID16;
                    cell = nodes_[cell].next_sibling)
                {
                    const athena_dom_node_t& entry = nodes_[cell];
                    if ((entry.flags & ATHENA_DOM_NODE_KIND_MASK) == ATHENA_DOM_NODE_TEXT)
                    {
                        const athena_interned_string_t& text = strings_[entry.text_id];
                        for (uint16_t index = 0u; index < text.size; ++index)
                            if (!space(bytes(text)[index])) return false;
                    }
                    else if (!html20_named(bytes(strings_[entry.name_id]),
                        strings_[entry.name_id].size, "th", 2u) &&
                        !html20_named(bytes(strings_[entry.name_id]),
                            strings_[entry.name_id].size, "td", 2u)) return false;
                }
            }
            return rows != 0u;
        }

        bool html401_table_valid(const athena_dom_node_t& table) const ATHENA_NOEXCEPT
        {
            bool caption = false;
            bool head = false;
            bool foot = false;
            uint16_t bodies = 0u;
            uint16_t direct_rows = 0u;
            for (uint16_t child = table.first_child; child != ATHENA_INVALID_ID16;
                child = nodes_[child].next_sibling)
            {
                const athena_dom_node_t& node = nodes_[child];
                if ((node.flags & ATHENA_DOM_NODE_KIND_MASK) == ATHENA_DOM_NODE_TEXT)
                {
                    const athena_interned_string_t& text = strings_[node.text_id];
                    for (uint16_t index = 0u; index < text.size; ++index)
                        if (!space(bytes(text)[index])) return false;
                    continue;
                }
                if (html20_named(bytes(strings_[node.name_id]), strings_[node.name_id].size,
                    "caption", 7u))
                {
                    if (caption || bodies != 0u || direct_rows != 0u || head || foot) return false;
                    caption = true;
                }
                else if (html20_named(bytes(strings_[node.name_id]), strings_[node.name_id].size,
                    "col", 3u) || html20_named(bytes(strings_[node.name_id]),
                        strings_[node.name_id].size, "colgroup", 8u))
                {
                    if (head || foot || bodies != 0u || direct_rows != 0u) return false;
                }
                else if (html20_named(bytes(strings_[node.name_id]), strings_[node.name_id].size,
                    "thead", 5u))
                {
                    if (head || foot || bodies != 0u || direct_rows != 0u ||
                        !html32_table_valid(node)) return false;
                    head = true;
                }
                else if (html20_named(bytes(strings_[node.name_id]), strings_[node.name_id].size,
                    "tfoot", 5u))
                {
                    if (foot || bodies != 0u || direct_rows != 0u ||
                        !html32_table_valid(node)) return false;
                    foot = true;
                }
                else if (html20_named(bytes(strings_[node.name_id]), strings_[node.name_id].size,
                    "tbody", 5u))
                {
                    if (direct_rows != 0u || !html32_table_valid(node)) return false;
                    ++bodies;
                }
                else if (xhtml_profile() && html20_named(bytes(strings_[node.name_id]),
                    strings_[node.name_id].size, "tr", 2u))
                {
                    if (bodies != 0u) return false;
                    uint16_t cells = 0u;
                    for (uint16_t cell = node.first_child; cell != ATHENA_INVALID_ID16;
                        cell = nodes_[cell].next_sibling)
                    {
                        const athena_dom_node_t& entry = nodes_[cell];
                        if ((entry.flags & ATHENA_DOM_NODE_KIND_MASK) == ATHENA_DOM_NODE_TEXT)
                        {
                            const athena_interned_string_t& text = strings_[entry.text_id];
                            for (uint16_t part = 0u; part < text.size; ++part)
                                if (!xhtml_space(bytes(text)[part])) return false;
                        }
                        else if (html20_named(bytes(strings_[entry.name_id]),
                            strings_[entry.name_id].size, "th", 2u) ||
                            html20_named(bytes(strings_[entry.name_id]),
                                strings_[entry.name_id].size, "td", 2u)) ++cells;
                        else return false;
                    }
                    if (cells == 0u) return false;
                    ++direct_rows;
                }
                else return false;
            }
            return (bodies != 0u) != (direct_rows != 0u);
        }

        bool html401_frameset_valid(const athena_dom_node_t& frameset) const ATHENA_NOEXCEPT
        {
            uint16_t frames = 0u;
            bool noframes = false;
            for (uint16_t child = frameset.first_child; child != ATHENA_INVALID_ID16;
                child = nodes_[child].next_sibling)
            {
                const athena_dom_node_t& node = nodes_[child];
                if ((node.flags & ATHENA_DOM_NODE_KIND_MASK) == ATHENA_DOM_NODE_TEXT)
                {
                    const athena_interned_string_t& text = strings_[node.text_id];
                    for (uint16_t index = 0u; index < text.size; ++index)
                        if (!space(bytes(text)[index])) return false;
                    continue;
                }
                if (html20_named(bytes(strings_[node.name_id]), strings_[node.name_id].size,
                    "frame", 5u) || html20_named(bytes(strings_[node.name_id]),
                        strings_[node.name_id].size, "frameset", 8u))
                {
                    if (noframes) return false;
                    ++frames;
                }
                else if (html20_named(bytes(strings_[node.name_id]), strings_[node.name_id].size,
                    "noframes", 8u))
                {
                    if (noframes) return false;
                    noframes = true;
                }
                else return false;
            }
            return frames != 0u;
        }

        bool xhtml_ruby_valid(const athena_dom_node_t& ruby) const ATHENA_NOEXCEPT
        {
            const uint8_t* names[4];
            uint16_t nodes[4];
            uint16_t count = 0u;
            for (uint16_t child = ruby.first_child; child != ATHENA_INVALID_ID16;
                child = nodes_[child].next_sibling)
            {
                const athena_dom_node_t& node = nodes_[child];
                if ((node.flags & ATHENA_DOM_NODE_KIND_MASK) == ATHENA_DOM_NODE_TEXT)
                {
                    const athena_interned_string_t& text = strings_[node.text_id];
                    for (uint16_t part = 0u; part < text.size; ++part)
                        if (!xhtml_space(bytes(text)[part])) return false;
                    continue;
                }
                if (count == 4u || (node.flags & ATHENA_DOM_NODE_KIND_MASK) != ATHENA_DOM_NODE_ELEMENT)
                    return false;
                nodes[count] = child;
                names[count++] = bytes(strings_[node.name_id]);
            }
            if (count == 0u) return false;
            const uint8_t* first = names[0];
            if (html20_named(first, strings_[nodes_[nodes[0]].name_id].size, "rbc", 3u))
            {
                if (count < 2u || count > 3u || !xhtml_named(nodes_[nodes[1]], "rtc", 3u) ||
                    (count == 3u && !xhtml_named(nodes_[nodes[2]], "rtc", 3u))) return false;
                uint16_t bases = 0u;
                for (uint16_t child = nodes_[nodes[0]].first_child; child != ATHENA_INVALID_ID16;
                    child = nodes_[child].next_sibling)
                    if (xhtml_named(nodes_[child], "rb", 2u)) ++bases;
                    else if ((nodes_[child].flags & ATHENA_DOM_NODE_KIND_MASK) == ATHENA_DOM_NODE_TEXT)
                    {
                        const athena_interned_string_t& text = strings_[nodes_[child].text_id];
                        for (uint16_t part = 0u; part < text.size; ++part)
                            if (!xhtml_space(bytes(text)[part])) return false;
                    }
                    else return false;
                if (bases == 0u) return false;
                for (uint16_t index = 1u; index < count; ++index)
                {
                    uint16_t annotations = 0u;
                    for (uint16_t child = nodes_[nodes[index]].first_child;
                        child != ATHENA_INVALID_ID16; child = nodes_[child].next_sibling)
                        if (xhtml_named(nodes_[child], "rt", 2u)) ++annotations;
                        else if ((nodes_[child].flags & ATHENA_DOM_NODE_KIND_MASK) == ATHENA_DOM_NODE_TEXT)
                        {
                            const athena_interned_string_t& text = strings_[nodes_[child].text_id];
                            for (uint16_t part = 0u; part < text.size; ++part)
                                if (!xhtml_space(bytes(text)[part])) return false;
                        }
                        else return false;
                    if (annotations == 0u) return false;
                }
                return true;
            }
            if (!xhtml_named(nodes_[nodes[0]], "rb", 2u)) return false;
            if (count == 2u) return xhtml_named(nodes_[nodes[1]], "rt", 2u);
            return count == 4u && xhtml_named(nodes_[nodes[1]], "rp", 2u) &&
                xhtml_named(nodes_[nodes[2]], "rt", 2u) && xhtml_named(nodes_[nodes[3]], "rp", 2u);
        }

        athena_status_t xhtml_validate_document() ATHENA_NOEXCEPT
        {
            uint16_t root = ATHENA_INVALID_ID16;
            for (uint16_t index = 0u; index < nodes_.size(); ++index)
            {
                const athena_dom_node_t& node = nodes_[index];
                if (xhtml_named(node, "html", 4u))
                {
                    if (root != ATHENA_INVALID_ID16) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    root = index;
                    const uint16_t name_space = html20_attribute(node, "xmlns", 5u);
                    if (name_space == ATHENA_INVALID_ID16 ||
                        !equal_literal(bytes(strings_[name_space]), strings_[name_space].size,
                            "http://www.w3.org/1999/xhtml",
                            sizeof("http://www.w3.org/1999/xhtml") - 1u))
                        return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                }
                if (html_profile_ == ATHENA_HTML_PROFILE_XHTML_1_1 && xhtml_named(node, "ruby", 4u) &&
                    !xhtml_ruby_valid(node)) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                if ((node.flags & ATHENA_DOM_NODE_KIND_MASK) != ATHENA_DOM_NODE_ELEMENT) continue;
                for (uint16_t attribute = node.first_attribute;
                    attribute < node.first_attribute + node.attribute_count; ++attribute)
                {
                    const athena_dom_attribute_t& entry = attributes_[attribute];
                    const athena_interned_string_t& name = strings_[entry.name_id];
                    if (html20_named(bytes(name), name.size, "id", 2u))
                    {
                        if (!html1_ascii_name(strings_[entry.value_id], false))
                            return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                        for (uint16_t previous = 0u; previous < attribute; ++previous)
                        {
                            const athena_dom_attribute_t& other = attributes_[previous];
                            if (other.value_id == entry.value_id &&
                                html20_named(bytes(strings_[other.name_id]),
                                    strings_[other.name_id].size, "id", 2u) &&
                                nodes_[other.node_index].document_id == node.document_id)
                                return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                        }
                    }
                    static const char* const booleans[] = {
                        "checked", "compact", "declare", "defer", "disabled", "ismap",
                        "multiple", "nohref", "noresize", "noshade", "nowrap", "readonly", "selected"
                    };
                    for (uint16_t boolean = 0u; boolean < sizeof(booleans) / sizeof(booleans[0]); ++boolean)
                        if (html20_named(bytes(name), name.size, booleans[boolean],
                            (uint32_t)strlen(booleans[boolean])) &&
                            !equal_literal(bytes(strings_[entry.value_id]),
                                strings_[entry.value_id].size, booleans[boolean],
                                (uint32_t)strlen(booleans[boolean]))) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                }
            }
            return root == ATHENA_INVALID_ID16 ? (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT :
                (athena_status_t)ATHENA_STATUS_SUCCESS;
        }

        athena_status_t html20_validate() ATHENA_NOEXCEPT
        {
            if (html401_profile())
                for (uint16_t first = 0u; first < attributes_.size(); ++first)
                {
                    if (!html20_named(bytes(strings_[attributes_[first].name_id]),
                        strings_[attributes_[first].name_id].size, "id", 2u)) continue;
                    for (uint16_t second = 0u; second < first; ++second)
                        if (html20_named(bytes(strings_[attributes_[second].name_id]),
                            strings_[attributes_[second].name_id].size, "id", 2u) &&
                            attributes_[first].value_id == attributes_[second].value_id &&
                            attributes_[first].node_index != attributes_[second].node_index)
                            return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                }
            uint16_t html = ATHENA_INVALID_ID16;
            for (uint16_t index = 0u; index < nodes_.size(); ++index)
            {
                const athena_dom_node_t& node = nodes_[index];
                if ((node.flags & ATHENA_DOM_NODE_KIND_MASK) != ATHENA_DOM_NODE_ELEMENT)
                    continue;
                if (html20_named(bytes(strings_[node.name_id]), strings_[node.name_id].size,
                    "html", 4u))
                {
                    if (html != ATHENA_INVALID_ID16) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    html = index;
                }
                if (!html20_attributes(node))
                    return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                if (html_profile_ == ATHENA_HTML_PROFILE_HTML_3_2 &&
                    html20_named(bytes(strings_[node.name_id]), strings_[node.name_id].size,
                        "table", 5u) && !html32_table_valid(node))
                    return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                if (html401_profile() &&
                    html20_named(bytes(strings_[node.name_id]), strings_[node.name_id].size,
                        "table", 5u) && !html401_table_valid(node))
                    return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                if (html401_profile() &&
                    html20_named(bytes(strings_[node.name_id]), strings_[node.name_id].size,
                        "fieldset", 8u))
                {
                    uint16_t child = node.first_child;
                    while (child != ATHENA_INVALID_ID16 &&
                        (nodes_[child].flags & ATHENA_DOM_NODE_KIND_MASK) == ATHENA_DOM_NODE_TEXT)
                        child = nodes_[child].next_sibling;
                    if (child == ATHENA_INVALID_ID16 && !xhtml_profile())
                        return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    if (child != ATHENA_INVALID_ID16 &&
                        !xhtml_profile() && !html20_named(bytes(strings_[nodes_[child].name_id]),
                            strings_[nodes_[child].name_id].size, "legend", 6u))
                        return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    if (child != ATHENA_INVALID_ID16 && xhtml_profile() &&
                        !html20_named(bytes(strings_[nodes_[child].name_id]),
                            strings_[nodes_[child].name_id].size, "legend", 6u))
                        child = ATHENA_INVALID_ID16;
                    for (child = child == ATHENA_INVALID_ID16 ? ATHENA_INVALID_ID16 :
                        nodes_[child].next_sibling; child != ATHENA_INVALID_ID16;
                        child = nodes_[child].next_sibling)
                        if ((nodes_[child].flags & ATHENA_DOM_NODE_KIND_MASK) == ATHENA_DOM_NODE_ELEMENT &&
                            html20_named(bytes(strings_[nodes_[child].name_id]),
                                strings_[nodes_[child].name_id].size, "legend", 6u))
                            return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                }
                if (html401_profile() && html20_mode_ == 2u &&
                    html20_named(bytes(strings_[node.name_id]), strings_[node.name_id].size,
                        "frameset", 8u) && !html401_frameset_valid(node))
                    return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                if (html20_named(bytes(strings_[node.name_id]), strings_[node.name_id].size,
                    "form", 4u) && html20_form_ancestor(node.parent) != ATHENA_INVALID_ID16)
                    return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                if (html20_void(bytes(strings_[node.name_id]), strings_[node.name_id].size) &&
                    node.first_child != ATHENA_INVALID_ID16) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                if (html20_named(bytes(strings_[node.name_id]), strings_[node.name_id].size,
                    "a", 1u))
                {
                    uint16_t parent = node.parent;
                    while (parent != ATHENA_INVALID_ID16)
                    {
                        if ((nodes_[parent].flags & ATHENA_DOM_NODE_KIND_MASK) == ATHENA_DOM_NODE_DOCUMENT)
                            break;
                        if (html20_named(bytes(strings_[nodes_[parent].name_id]),
                            strings_[nodes_[parent].name_id].size, "a", 1u))
                            return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                        parent = nodes_[parent].parent;
                    }
                }
                if (html20_named(bytes(strings_[node.name_id]), strings_[node.name_id].size,
                    "a", 1u))
                {
                    const uint16_t anchor_name = html20_attribute(node, "name", 4u);
                    if (anchor_name != ATHENA_INVALID_ID16)
                    {
                        if (strings_[anchor_name].size == 0u) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                        for (uint16_t other = 0u; other < index; ++other)
                        {
                            const athena_dom_node_t& candidate = nodes_[other];
                            if ((candidate.flags & ATHENA_DOM_NODE_KIND_MASK) == ATHENA_DOM_NODE_ELEMENT &&
                                candidate.document_id == node.document_id &&
                                html20_named(bytes(strings_[candidate.name_id]),
                                    strings_[candidate.name_id].size, "a", 1u) &&
                                html20_attribute(candidate, "name", 4u) == anchor_name)
                                return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                        }
                    }
                }
                if (html20_named(bytes(strings_[node.name_id]), strings_[node.name_id].size,
                    "img", 3u) && html20_attribute(node, "ismap", 5u) != ATHENA_INVALID_ID16)
                {
                    bool linked = false;
                    uint16_t parent = node.parent;
                    while (parent != ATHENA_INVALID_ID16)
                    {
                        if ((nodes_[parent].flags & ATHENA_DOM_NODE_KIND_MASK) == ATHENA_DOM_NODE_DOCUMENT)
                            break;
                        if (html20_named(bytes(strings_[nodes_[parent].name_id]),
                            strings_[nodes_[parent].name_id].size, "a", 1u) &&
                            html20_attribute(nodes_[parent], "href", 4u) != ATHENA_INVALID_ID16)
                        {
                            linked = true;
                            break;
                        }
                        parent = nodes_[parent].parent;
                    }
                    if (!linked) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                }
                if (html20_named(bytes(strings_[node.name_id]), strings_[node.name_id].size,
                    "select", 6u))
                {
                    uint16_t child = node.first_child;
                    if (child == ATHENA_INVALID_ID16) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    while (child != ATHENA_INVALID_ID16)
                    {
                        const athena_dom_node_t& option = nodes_[child];
                        if ((option.flags & ATHENA_DOM_NODE_KIND_MASK) == ATHENA_DOM_NODE_TEXT)
                        {
                            const athena_interned_string_t& text = strings_[option.text_id];
                            for (uint16_t text_index = 0u; text_index < text.size; ++text_index)
                                if (!space(bytes(text)[text_index])) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                        }
                        else if (!html20_named(bytes(strings_[option.name_id]),
                            strings_[option.name_id].size, "option", 6u))
                        {
                            if (!html401_profile() ||
                                !html20_named(bytes(strings_[option.name_id]),
                                    strings_[option.name_id].size, "optgroup", 8u))
                                return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                            uint16_t option_count = 0u;
                            for (uint16_t nested = option.first_child; nested != ATHENA_INVALID_ID16;
                                nested = nodes_[nested].next_sibling)
                            {
                                const athena_dom_node_t& entry = nodes_[nested];
                                if ((entry.flags & ATHENA_DOM_NODE_KIND_MASK) == ATHENA_DOM_NODE_TEXT)
                                {
                                    const athena_interned_string_t& text = strings_[entry.text_id];
                                    for (uint16_t part = 0u; part < text.size; ++part)
                                        if (!space(bytes(text)[part])) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                                }
                                else if (html20_named(bytes(strings_[entry.name_id]),
                                    strings_[entry.name_id].size, "option", 6u)) ++option_count;
                                else return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                            }
                            if (option_count == 0u) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                        }
                        child = nodes_[child].next_sibling;
                    }
                }
                if (html20_named(bytes(strings_[node.name_id]), strings_[node.name_id].size,
                    "input", 5u))
                {
                    const uint16_t type = html20_attribute(node, "type", 4u);
                    if (type != ATHENA_INVALID_ID16 &&
                        html20_named(bytes(strings_[type]), strings_[type].size, "radio", 5u) &&
                        html20_attribute(node, "checked", 7u) != ATHENA_INVALID_ID16)
                    {
                        const uint16_t name = html20_attribute(node, "name", 4u);
                        for (uint16_t other = 0u; other < index; ++other)
                        {
                            const athena_dom_node_t& candidate = nodes_[other];
                            if ((candidate.flags & ATHENA_DOM_NODE_KIND_MASK) != ATHENA_DOM_NODE_ELEMENT ||
                                candidate.document_id != node.document_id ||
                                !html20_named(bytes(strings_[candidate.name_id]),
                                    strings_[candidate.name_id].size, "input", 5u))
                                continue;
                            const uint16_t other_type = html20_attribute(candidate, "type", 4u);
                            if (other_type == ATHENA_INVALID_ID16 ||
                                !html20_named(bytes(strings_[other_type]),
                                    strings_[other_type].size, "radio", 5u) ||
                                html20_attribute(candidate, "name", 4u) != name ||
                                html20_attribute(candidate, "checked", 7u) == ATHENA_INVALID_ID16)
                                continue;
                            const uint16_t left = html20_form_ancestor(node.parent);
                            const uint16_t right = html20_form_ancestor(candidate.parent);
                            if (left == right) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                        }
                    }
                }
            }
            if (html == ATHENA_INVALID_ID16) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            uint16_t head = ATHENA_INVALID_ID16;
            uint16_t body = ATHENA_INVALID_ID16;
            for (uint16_t child = nodes_[html].first_child; child != ATHENA_INVALID_ID16;
                child = nodes_[child].next_sibling)
            {
                const athena_dom_node_t& node = nodes_[child];
                if ((node.flags & ATHENA_DOM_NODE_KIND_MASK) == ATHENA_DOM_NODE_TEXT)
                {
                    const athena_interned_string_t& text = strings_[node.text_id];
                    for (uint16_t index = 0u; index < text.size; ++index)
                        if (!space(bytes(text)[index])) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    continue;
                }
                if (html20_named(bytes(strings_[node.name_id]), strings_[node.name_id].size,
                    "head", 4u))
                {
                    if (head != ATHENA_INVALID_ID16 || body != ATHENA_INVALID_ID16)
                        return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    head = child;
                }
                else if ((html20_named(bytes(strings_[node.name_id]), strings_[node.name_id].size,
                        "body", 4u) && !(html401_profile() &&
                            html20_mode_ == 2u)) ||
                    (html401_profile() && html20_mode_ == 2u &&
                        html20_named(bytes(strings_[node.name_id]), strings_[node.name_id].size,
                            "frameset", 8u)))
                {
                    if (body != ATHENA_INVALID_ID16) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    body = child;
                }
                else return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
            if (head == ATHENA_INVALID_ID16 || body == ATHENA_INVALID_ID16)
                return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            uint16_t titles = 0u;
            uint16_t isindex = 0u;
            uint16_t base = 0u;
            uint16_t nextid = 0u;
            for (uint16_t child = nodes_[head].first_child; child != ATHENA_INVALID_ID16;
                child = nodes_[child].next_sibling)
            {
                const athena_dom_node_t& node = nodes_[child];
                if ((node.flags & ATHENA_DOM_NODE_KIND_MASK) == ATHENA_DOM_NODE_TEXT)
                {
                    const athena_interned_string_t& text = strings_[node.text_id];
                    for (uint16_t index = 0u; index < text.size; ++index)
                        if (!space(bytes(text)[index])) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    continue;
                }
                if (html20_named(bytes(strings_[node.name_id]), strings_[node.name_id].size,
                    "title", 5u)) ++titles;
                else if (html20_named(bytes(strings_[node.name_id]), strings_[node.name_id].size,
                    "isindex", 7u)) ++isindex;
                else if (html20_named(bytes(strings_[node.name_id]), strings_[node.name_id].size,
                    "base", 4u)) ++base;
                else if (html20_named(bytes(strings_[node.name_id]), strings_[node.name_id].size,
                    "nextid", 6u)) ++nextid;
                else if (!html20_named(bytes(strings_[node.name_id]), strings_[node.name_id].size,
                    "meta", 4u) && !html20_named(bytes(strings_[node.name_id]),
                        strings_[node.name_id].size, "link", 4u) &&
                    !((html_profile_ == ATHENA_HTML_PROFILE_HTML_3_2 ||
                        html401_profile()) &&
                        (html20_named(bytes(strings_[node.name_id]),
                            strings_[node.name_id].size, "style", 5u) ||
                            html20_named(bytes(strings_[node.name_id]),
                                strings_[node.name_id].size, "script", 6u))))
                    return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
            if (titles != 1u || isindex > 1u || base > 1u || nextid > 1u)
                return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            return xhtml_profile() ? xhtml_validate_document() :
                (athena_status_t)ATHENA_STATUS_SUCCESS;
        }

        static bool xhtml_space(uint8_t value) ATHENA_NOEXCEPT
        {
            return value == (uint8_t)' ' || value == (uint8_t)'\t' ||
                value == (uint8_t)'\r' || value == (uint8_t)'\n';
        }

        static bool xhtml_character(uint32_t value) ATHENA_NOEXCEPT
        {
            return value == 9u || value == 10u || value == 13u ||
                (value >= 32u && value <= 0xD7FFu) ||
                (value >= 0xE000u && value <= 0xFFFDu) ||
                (value >= 0x10000u && value <= 0x10FFFFu);
        }

        static bool xhtml_characters(const uint8_t* data, uint32_t size) ATHENA_NOEXCEPT
        {
            if (!athena_text_view_is_valid_utf8(athena_text_view_make(
                (const char*)data, size))) return false;
            uint32_t cursor = 0u;
            while (cursor < size)
            {
                const uint8_t first = data[cursor++];
                uint32_t codepoint = first;
                uint16_t continuation = 0u;
                if (first >= 0xC2u && first <= 0xDFu)
                {
                    codepoint = first & 0x1Fu;
                    continuation = 1u;
                }
                else if (first >= 0xE0u && first <= 0xEFu)
                {
                    codepoint = first & 0x0Fu;
                    continuation = 2u;
                }
                else if (first >= 0xF0u && first <= 0xF4u)
                {
                    codepoint = first & 0x07u;
                    continuation = 3u;
                }
                else if (first >= 0x80u) return false;
                for (uint16_t index = 0u; index < continuation; ++index)
                    codepoint = (codepoint << 6u) | (uint32_t)(data[cursor++] & 0x3Fu);
                if (!xhtml_character(codepoint)) return false;
            }
            return true;
        }

        bool xhtml_named(const athena_dom_node_t& node, const char* name,
            uint32_t size) const ATHENA_NOEXCEPT
        {
            return (node.flags & ATHENA_DOM_NODE_KIND_MASK) == ATHENA_DOM_NODE_ELEMENT &&
                equal_literal(bytes(strings_[node.name_id]), strings_[node.name_id].size,
                    name, size);
        }

        athena_status_t xhtml_intern(const uint8_t* data, uint32_t size,
            bool attribute, bool token, uint16_t* id) ATHENA_NOEXCEPT
        {
            (void)scratch_.resize(0u);
            uint32_t cursor = 0u;
            while (cursor < size)
            {
                const uint8_t value = data[cursor];
                if (value != (uint8_t)'&')
                {
                    const athena_status_t status = scratch_.push_back(
                        attribute && xhtml_space(value) ? (uint8_t)' ' : value);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                    ++cursor;
                    continue;
                }
                const uint32_t begin = ++cursor;
                while (cursor < size && data[cursor] != (uint8_t)';' &&
                    cursor - begin <= 32u) ++cursor;
                if (cursor == size || data[cursor] != (uint8_t)';')
                    return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                const uint8_t* name = data + begin;
                const uint32_t name_size = cursor - begin;
                ++cursor;
                uint32_t codepoint = 0u;
                bool known = true;
                if (equal_literal(name, name_size, "amp", 3u)) codepoint = 38u;
                else if (equal_literal(name, name_size, "lt", 2u)) codepoint = 60u;
                else if (equal_literal(name, name_size, "gt", 2u)) codepoint = 62u;
                else if (equal_literal(name, name_size, "quot", 4u)) codepoint = 34u;
                else if (equal_literal(name, name_size, "apos", 4u)) codepoint = 39u;
                else if (name_size > 1u && name[0] == (uint8_t)'#')
                {
                    uint32_t digit = 1u;
                    uint32_t base = 10u;
                    if (digit < name_size && name[digit] == (uint8_t)'x')
                    {
                        base = 16u;
                        ++digit;
                    }
                    if (digit == name_size) known = false;
                    for (; known && digit < name_size; ++digit)
                    {
                        const uint8_t part = name[digit];
                        uint32_t number = 0u;
                        if (part >= (uint8_t)'0' && part <= (uint8_t)'9') number = part - (uint8_t)'0';
                        else if (base == 16u && part >= (uint8_t)'a' && part <= (uint8_t)'f')
                            number = part - (uint8_t)'a' + 10u;
                        else
                        {
                            known = false;
                            break;
                        }
                        if (codepoint > (0x10FFFFu - number) / base) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                        codepoint = codepoint * base + number;
                    }
                }
                else if (!xhtml_entity(name, name_size, &codepoint)) known = false;
                if (!known || !xhtml_character(codepoint)) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                const athena_status_t status = append_codepoint(codepoint);
                if (status != ATHENA_STATUS_SUCCESS) return status;
            }
            uint32_t begin = 0u;
            uint32_t end = scratch_.size();
            if (attribute && token)
            {
                while (begin < end && xhtml_space(scratch_[(uint16_t)begin])) ++begin;
                while (end > begin && xhtml_space(scratch_[(uint16_t)(end - 1u)])) --end;
                uint32_t output = begin;
                bool pending = false;
                for (uint32_t index = begin; index < end; ++index)
                {
                    if (xhtml_space(scratch_[(uint16_t)index])) pending = true;
                    else
                    {
                        if (pending && output != begin) scratch_[(uint16_t)output++] = (uint8_t)' ';
                        pending = false;
                        scratch_[(uint16_t)output++] = scratch_[(uint16_t)index];
                    }
                }
                end = output;
            }
            return intern(scratch_.data() == 0 ? 0 : scratch_.data() + begin,
                end - begin, false, id);
        }

        static bool xhtml_quoted_literal(const uint8_t* data, uint32_t size, uint32_t& cursor,
            const char** text, uint32_t* text_size) ATHENA_NOEXCEPT
        {
            while (cursor < size && xhtml_space(data[cursor])) ++cursor;
            if (cursor == size || (data[cursor] != (uint8_t)'\"' &&
                data[cursor] != (uint8_t)'\'')) return false;
            const uint8_t quote = data[cursor++];
            const uint32_t begin = cursor;
            while (cursor < size && data[cursor] != quote)
            {
                if (data[cursor] == (uint8_t)'<' || data[cursor] == (uint8_t)'&') return false;
                ++cursor;
            }
            if (cursor == size) return false;
            *text = (const char*)data + begin;
            *text_size = cursor - begin;
            ++cursor;
            return true;
        }

        bool xhtml_doctype(const uint8_t* data, uint32_t size, uint32_t& cursor)
            ATHENA_NOEXCEPT
        {
            if (cursor + 9u > size || memcmp(data + cursor, "<!DOCTYPE", 9u) != 0)
                return false;
            cursor += 9u;
            if (cursor == size || !xhtml_space(data[cursor])) return false;
            while (cursor < size && xhtml_space(data[cursor])) ++cursor;
            if (cursor + 4u > size || memcmp(data + cursor, "html", 4u) != 0) return false;
            cursor += 4u;
            if (cursor == size || !xhtml_space(data[cursor])) return false;
            while (cursor < size && xhtml_space(data[cursor])) ++cursor;
            if (cursor + 6u > size || memcmp(data + cursor, "PUBLIC", 6u) != 0) return false;
            cursor += 6u;
            if (cursor == size || !xhtml_space(data[cursor])) return false;
            const char* public_id = 0;
            const char* system_id = 0;
            uint32_t public_size = 0u;
            uint32_t system_size = 0u;
            if (!xhtml_quoted_literal(data, size, cursor, &public_id, &public_size) ||
                cursor == size || !xhtml_space(data[cursor]) ||
                !xhtml_quoted_literal(data, size, cursor, &system_id, &system_size)) return false;
            while (cursor < size && xhtml_space(data[cursor])) ++cursor;
            if (cursor == size || data[cursor] != (uint8_t)'>') return false;
            ++cursor;
            struct declaration
            {
                const char* public_id;
                const char* system_id;
                uint8_t mode;
                uint16_t profile;
            };
            static const declaration declarations[] = {
                {"-//W3C//DTD XHTML 1.0 Strict//EN", "http://www.w3.org/TR/xhtml1/DTD/xhtml1-strict.dtd", 0u, ATHENA_HTML_PROFILE_XHTML_1_0},
                {"-//W3C//DTD XHTML 1.0 Transitional//EN", "http://www.w3.org/TR/xhtml1/DTD/xhtml1-transitional.dtd", 1u, ATHENA_HTML_PROFILE_XHTML_1_0},
                {"-//W3C//DTD XHTML 1.0 Frameset//EN", "http://www.w3.org/TR/xhtml1/DTD/xhtml1-frameset.dtd", 2u, ATHENA_HTML_PROFILE_XHTML_1_0},
                {"-//W3C//DTD XHTML 1.1//EN", "http://www.w3.org/MarkUp/DTD/xhtml11.dtd", 0u, ATHENA_HTML_PROFILE_XHTML_1_1}
            };
            for (uint16_t index = 0u; index < sizeof(declarations) / sizeof(declarations[0]); ++index)
            {
                if ((uint16_t)declarations[index].profile != html_profile_) continue;
                if (equal_literal((const uint8_t*)public_id, public_size,
                    declarations[index].public_id, (uint32_t)strlen(declarations[index].public_id)) &&
                    equal_literal((const uint8_t*)system_id, system_size,
                        declarations[index].system_id, (uint32_t)strlen(declarations[index].system_id)))
                {
                    html20_mode_ = declarations[index].mode;
                    return true;
                }
            }
            return false;
        }

        bool xhtml_comment(const uint8_t* data, uint32_t size, uint32_t& cursor) const
            ATHENA_NOEXCEPT
        {
            if (cursor + 4u > size || memcmp(data + cursor, "<!--", 4u) != 0) return false;
            cursor += 4u;
            while (cursor + 3u <= size)
            {
                if (memcmp(data + cursor, "-->", 3u) == 0)
                {
                    cursor += 3u;
                    return true;
                }
                if (cursor + 1u < size && data[cursor] == (uint8_t)'-' &&
                    data[cursor + 1u] == (uint8_t)'-') return false;
                ++cursor;
            }
            return false;
        }

        bool xhtml_pi(const uint8_t* data, uint32_t size, uint32_t& cursor) const
            ATHENA_NOEXCEPT
        {
            cursor += 2u;
            const uint32_t begin = cursor;
            while (cursor < size && name_byte(data[cursor])) ++cursor;
            if (cursor == begin || equal_literal(data + begin, cursor - begin, "xml", 3u, true))
                return false;
            while (cursor + 1u < size)
            {
                if (data[cursor] == (uint8_t)'?' && data[cursor + 1u] == (uint8_t)'>')
                {
                    cursor += 2u;
                    return true;
                }
                ++cursor;
            }
            return false;
        }

        bool xhtml_declaration(const uint8_t* data, uint32_t size, uint32_t& cursor) const
            ATHENA_NOEXCEPT
        {
            if (cursor + 6u > size || memcmp(data + cursor, "<?xml", 5u) != 0 ||
                !xhtml_space(data[cursor + 5u])) return false;
            cursor += 5u;
            while (cursor < size && xhtml_space(data[cursor])) ++cursor;
            if (cursor + 7u > size || memcmp(data + cursor, "version", 7u) != 0) return false;
            cursor += 7u;
            while (cursor < size && xhtml_space(data[cursor])) ++cursor;
            if (cursor == size || data[cursor++] != (uint8_t)'=') return false;
            const char* value = 0;
            uint32_t value_size = 0u;
            if (!xhtml_quoted_literal(data, size, cursor, &value, &value_size) ||
                !equal_literal((const uint8_t*)value, value_size, "1.0", 3u)) return false;
            while (cursor < size && xhtml_space(data[cursor])) ++cursor;
            if (cursor + 8u <= size && memcmp(data + cursor, "encoding", 8u) == 0)
            {
                cursor += 8u;
                while (cursor < size && xhtml_space(data[cursor])) ++cursor;
                if (cursor == size || data[cursor++] != (uint8_t)'=') return false;
                if (!xhtml_quoted_literal(data, size, cursor, &value, &value_size) ||
                    !html1_named((const uint8_t*)value, value_size, "utf-8", 5u)) return false;
                while (cursor < size && xhtml_space(data[cursor])) ++cursor;
            }
            if (cursor + 10u <= size && memcmp(data + cursor, "standalone", 10u) == 0)
            {
                cursor += 10u;
                while (cursor < size && xhtml_space(data[cursor])) ++cursor;
                if (cursor == size || data[cursor++] != (uint8_t)'=') return false;
                if (!xhtml_quoted_literal(data, size, cursor, &value, &value_size) ||
                    (!equal_literal((const uint8_t*)value, value_size, "yes", 3u) &&
                        !equal_literal((const uint8_t*)value, value_size, "no", 2u))) return false;
                while (cursor < size && xhtml_space(data[cursor])) ++cursor;
            }
            if (cursor + 2u > size || memcmp(data + cursor, "?>", 2u) != 0) return false;
            cursor += 2u;
            return true;
        }

        bool xhtml_excluded(const uint8_t* data, uint32_t size,
            const uint16_t* open, uint16_t depth) const ATHENA_NOEXCEPT
        {
            for (uint16_t level = 1u; level < depth; ++level)
            {
                const athena_dom_node_t& parent = nodes_[open[level]];
                if (xhtml_named(parent, "a", 1u) && equal_literal(data, size, "a", 1u)) return true;
                if (xhtml_named(parent, "label", 5u) && equal_literal(data, size, "label", 5u)) return true;
                if (xhtml_named(parent, "form", 4u) && equal_literal(data, size, "form", 4u)) return true;
                if (xhtml_named(parent, "pre", 3u) &&
                    (equal_literal(data, size, "img", 3u) || equal_literal(data, size, "object", 6u) ||
                        equal_literal(data, size, "big", 3u) || equal_literal(data, size, "small", 5u) ||
                        equal_literal(data, size, "sub", 3u) || equal_literal(data, size, "sup", 3u))) return true;
                if (xhtml_named(parent, "button", 6u) &&
                    (equal_literal(data, size, "a", 1u) || equal_literal(data, size, "form", 4u) ||
                        equal_literal(data, size, "input", 5u) || equal_literal(data, size, "select", 6u) ||
                        equal_literal(data, size, "textarea", 8u) || equal_literal(data, size, "label", 5u) ||
                        equal_literal(data, size, "button", 6u) || equal_literal(data, size, "fieldset", 8u))) return true;
            }
            return false;
        }

        bool xhtml_ruby(const uint8_t* name, uint32_t size) const ATHENA_NOEXCEPT
        {
            static const char* const names[] = {"ruby", "rbc", "rtc", "rb", "rt", "rp"};
            if (html_profile_ != ATHENA_HTML_PROFILE_XHTML_1_1) return false;
            for (uint16_t index = 0u; index < sizeof(names) / sizeof(names[0]); ++index)
                if (equal_literal(name, size, names[index], (uint32_t)strlen(names[index]))) return true;
            return false;
        }

        bool xhtml_child(const athena_dom_node_t& parent, const uint8_t* name,
            uint32_t size) const ATHENA_NOEXCEPT
        {
            if (xhtml_named(parent, "ruby", 4u))
                return xhtml_ruby(name, size) && !equal_literal(name, size, "ruby", 4u);
            if (xhtml_named(parent, "rbc", 3u)) return equal_literal(name, size, "rb", 2u);
            if (xhtml_named(parent, "rtc", 3u)) return equal_literal(name, size, "rt", 2u);
            if (xhtml_named(parent, "rb", 2u) || xhtml_named(parent, "rt", 2u) ||
                xhtml_named(parent, "rp", 2u)) return false;
            if (xhtml_ruby(name, size) && !equal_literal(name, size, "ruby", 4u)) return false;
            if (xhtml_named(parent, "button", 6u))
                return html20_body_child(name, size) && !equal_literal(name, size, "a", 1u) &&
                    !equal_literal(name, size, "form", 4u) && !equal_literal(name, size, "input", 5u) &&
                    !equal_literal(name, size, "select", 6u) && !equal_literal(name, size, "textarea", 8u) &&
                    !equal_literal(name, size, "label", 5u) && !equal_literal(name, size, "button", 6u) &&
                    !equal_literal(name, size, "fieldset", 8u);
            if (xhtml_named(parent, "pre", 3u))
                return html20_inline(name, size) && !equal_literal(name, size, "img", 3u) &&
                    !equal_literal(name, size, "object", 6u) && !equal_literal(name, size, "big", 3u) &&
                    !equal_literal(name, size, "small", 5u) && !equal_literal(name, size, "sub", 3u) &&
                    !equal_literal(name, size, "sup", 3u);
            return html20_child_allowed(parent, name, size);
        }

        athena_status_t xhtml_text(const uint8_t* data, uint32_t size,
            uint16_t parent, uint16_t document_id, uint16_t source_index,
            uint16_t* last_child) ATHENA_NOEXCEPT
        {
            if (size == 0u) return ATHENA_STATUS_SUCCESS;
            for (uint32_t index = 0u; index + 2u < size; ++index)
                if (memcmp(data + index, "]]>", 3u) == 0) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            uint16_t text = 0u;
            athena_status_t status = push_child(parent, ATHENA_DOM_NODE_TEXT,
                document_id, source_index, last_child, &text);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            return xhtml_intern(data, size, false, false, &nodes_[text].text_id);
        }

        athena_status_t parse_xhtml(const source_file& source, uint16_t document_id,
            uint16_t source_index) ATHENA_NOEXCEPT
        {
#if !ATHENA_XHTML_ENABLED
            (void)source;
            (void)document_id;
            (void)source_index;
            return ATHENA_STATUS_NOT_COMPILED;
#else
            if ((source.bytes == 0 && source.byte_size != 0u) ||
                !xhtml_characters(source.bytes, source.byte_size)) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            uint16_t root = 0u;
            athena_status_t status = push_node(ATHENA_DOM_NODE_DOCUMENT,
                document_id, source_index, &root);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            uint16_t open[256];
            uint16_t last_child[256];
            uint16_t depth = 1u;
            open[0] = root;
            last_child[0] = ATHENA_INVALID_ID16;
            bool root_seen = false;
            bool root_closed = false;
            bool doctype_seen = false;
            bool declaration_seen = false;
            uint32_t cursor = 0u;
            if (source.byte_size >= 3u && source.bytes[0] == 0xEFu &&
                source.bytes[1] == 0xBBu && source.bytes[2] == 0xBFu) cursor = 3u;
            const uint32_t declaration_offset = cursor;
            xhtml_case_sensitive_ = true;
            while (cursor < source.byte_size)
            {
                if (source.bytes[cursor] != (uint8_t)'<')
                {
                    const uint32_t begin = cursor;
                    while (cursor < source.byte_size && source.bytes[cursor] != (uint8_t)'<') ++cursor;
                    if (depth == 1u)
                    {
                        for (uint32_t index = begin; index < cursor; ++index)
                            if (!xhtml_space(source.bytes[index])) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                        continue;
                    }
                    status = xhtml_text(source.bytes + begin, cursor - begin,
                        open[depth - 1u], document_id, source_index, &last_child[depth - 1u]);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                    continue;
                }
                if (cursor + 4u <= source.byte_size && memcmp(source.bytes + cursor, "<!--", 4u) == 0)
                {
                    if (!xhtml_comment(source.bytes, source.byte_size, cursor))
                        return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    continue;
                }
                if (cursor + 9u <= source.byte_size && memcmp(source.bytes + cursor, "<![CDATA[", 9u) == 0)
                {
                    if (depth == 1u) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    cursor += 9u;
                    const uint32_t begin = cursor;
                    while (cursor + 3u <= source.byte_size &&
                        memcmp(source.bytes + cursor, "]]>", 3u) != 0) ++cursor;
                    if (cursor + 3u > source.byte_size) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    const uint32_t end = cursor;
                    cursor += 3u;
                    if (end != begin)
                    {
                        uint16_t text = 0u;
                        status = push_child(open[depth - 1u], ATHENA_DOM_NODE_TEXT,
                            document_id, source_index, &last_child[depth - 1u], &text);
                        if (status == ATHENA_STATUS_SUCCESS)
                            status = intern(source.bytes + begin, end - begin, false, &nodes_[text].text_id);
                        if (status != ATHENA_STATUS_SUCCESS) return status;
                    }
                    continue;
                }
                if (cursor + 2u < source.byte_size && source.bytes[cursor + 1u] == (uint8_t)'?')
                {
                    if (!declaration_seen && !doctype_seen && !root_seen && cursor == declaration_offset &&
                        xhtml_declaration(source.bytes, source.byte_size, cursor)) declaration_seen = true;
                    else if (!xhtml_pi(source.bytes, source.byte_size, cursor))
                        return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    continue;
                }
                if (cursor + 9u <= source.byte_size && memcmp(source.bytes + cursor, "<!DOCTYPE", 9u) == 0)
                {
                    if (doctype_seen || root_seen || !xhtml_doctype(source.bytes, source.byte_size, cursor))
                        return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    doctype_seen = true;
                    continue;
                }
                if (cursor + 2u < source.byte_size && source.bytes[cursor + 1u] == (uint8_t)'/')
                {
                    cursor += 2u;
                    const uint32_t begin = cursor;
                    while (cursor < source.byte_size && name_byte(source.bytes[cursor])) ++cursor;
                    if (cursor == begin || depth <= 1u ||
                        !equal_literal(bytes(strings_[nodes_[open[depth - 1u]].name_id]),
                            strings_[nodes_[open[depth - 1u]].name_id].size,
                            (const char*)source.bytes + begin, cursor - begin)) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    while (cursor < source.byte_size && xhtml_space(source.bytes[cursor])) ++cursor;
                    if (cursor == source.byte_size || source.bytes[cursor++] != (uint8_t)'>')
                        return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    nodes_[open[depth - 1u]].subtree_end = nodes_.size();
                    --depth;
                    if (depth == 1u) root_closed = true;
                    continue;
                }
                if (cursor + 2u >= source.byte_size || source.bytes[cursor + 1u] == (uint8_t)'!' ||
                    root_closed) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                ++cursor;
                const uint32_t name_begin = cursor;
                while (cursor < source.byte_size && name_byte(source.bytes[cursor])) ++cursor;
                if (cursor == name_begin || !name_start(source.bytes[name_begin]))
                    return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                const uint32_t name_size = cursor - name_begin;
                const uint8_t* name = source.bytes + name_begin;
                for (uint32_t index = 0u; index < name_size; ++index)
                    if ((name[index] >= (uint8_t)'A' && name[index] <= (uint8_t)'Z') ||
                        name[index] == (uint8_t)':') return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                if (depth == 1u)
                {
                    if (root_seen || !doctype_seen || !equal_literal(name, name_size, "html", 4u))
                        return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    root_seen = true;
                }
                if ((!html20_known(name, name_size) && !xhtml_ruby(name, name_size)) ||
                    xhtml_excluded(name, name_size, open, depth) ||
                    !xhtml_child(nodes_[open[depth - 1u]], name, name_size))
                    return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                uint16_t node_index = 0u;
                status = push_child(open[depth - 1u], ATHENA_DOM_NODE_ELEMENT,
                    document_id, source_index, &last_child[depth - 1u], &node_index);
                if (status != ATHENA_STATUS_SUCCESS) return status;
                status = intern(name, name_size, false, &nodes_[node_index].name_id);
                if (status != ATHENA_STATUS_SUCCESS) return status;
                const uint16_t first_attribute = attributes_.size();
                bool closed = false;
                bool empty = false;
                while (cursor < source.byte_size)
                {
                    while (cursor < source.byte_size && xhtml_space(source.bytes[cursor])) ++cursor;
                    if (cursor == source.byte_size) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    if (source.bytes[cursor] == (uint8_t)'>')
                    {
                        ++cursor;
                        closed = true;
                        break;
                    }
                    if (source.bytes[cursor] == (uint8_t)'/' && cursor + 1u < source.byte_size &&
                        source.bytes[cursor + 1u] == (uint8_t)'>')
                    {
                        cursor += 2u;
                        closed = true;
                        empty = true;
                        break;
                    }
                    const uint32_t attribute_begin = cursor;
                    while (cursor < source.byte_size && name_byte(source.bytes[cursor])) ++cursor;
                    if (cursor == attribute_begin || !name_start(source.bytes[attribute_begin]))
                        return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    const uint32_t attribute_size = cursor - attribute_begin;
                    for (uint32_t index = 0u; index < attribute_size; ++index)
                        if (source.bytes[attribute_begin + index] >= (uint8_t)'A' &&
                            source.bytes[attribute_begin + index] <= (uint8_t)'Z')
                            return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    athena_dom_attribute_t attribute;
                    memset(&attribute, 0, sizeof(attribute));
                    attribute.node_index = node_index;
                    status = intern(source.bytes + attribute_begin, attribute_size,
                        false, &attribute.name_id);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                    while (cursor < source.byte_size && xhtml_space(source.bytes[cursor])) ++cursor;
                    if (cursor == source.byte_size || source.bytes[cursor++] != (uint8_t)'=')
                        return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    while (cursor < source.byte_size && xhtml_space(source.bytes[cursor])) ++cursor;
                    if (cursor == source.byte_size || (source.bytes[cursor] != (uint8_t)'\"' &&
                        source.bytes[cursor] != (uint8_t)'\'')) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    const uint8_t quote = source.bytes[cursor++];
                    const uint32_t value_begin = cursor;
                    while (cursor < source.byte_size && source.bytes[cursor] != quote)
                    {
                        if (source.bytes[cursor] == (uint8_t)'<') return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                        ++cursor;
                    }
                    if (cursor == source.byte_size) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    const uint32_t value_size = cursor - value_begin;
                    ++cursor;
                    const bool token = equal_literal(source.bytes + attribute_begin,
                        attribute_size, "id", 2u) || equal_literal(source.bytes + attribute_begin,
                        attribute_size, "xml:lang", 8u) || equal_literal(source.bytes + attribute_begin,
                        attribute_size, "lang", 4u) || equal_literal(source.bytes + attribute_begin,
                        attribute_size, "dir", 3u);
                    status = xhtml_intern(source.bytes + value_begin, value_size,
                        true, token, &attribute.value_id);
                    if (status == ATHENA_STATUS_SUCCESS) status = attributes_.push_back(attribute);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
                if (!closed) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                status = sort_attributes(first_attribute,
                    (uint16_t)(attributes_.size() - first_attribute));
                if (status != ATHENA_STATUS_SUCCESS) return status;
                nodes_[node_index].attribute_count = (uint16_t)(attributes_.size() - first_attribute);
                if (empty)
                {
                    nodes_[node_index].flags = (uint16_t)(nodes_[node_index].flags |
                        ATHENA_DOM_NODE_SELF_CLOSING);
                    nodes_[node_index].subtree_end = nodes_.size();
                    if (depth == 1u) root_closed = true;
                }
                else
                {
                    if (depth == 256u) return ATHENA_STATUS_OUT_OF_MEMORY;
                    open[depth] = node_index;
                    last_child[depth] = ATHENA_INVALID_ID16;
                    ++depth;
                }
            }
            if (depth != 1u || !root_seen || !root_closed || !doctype_seen)
                return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            nodes_[root].subtree_end = nodes_.size();
            return ATHENA_STATUS_SUCCESS;
#endif
        }

        athena_status_t parse_html(const source_file& source, uint16_t document_id,
            uint16_t source_index) ATHENA_NOEXCEPT
        {
#if !ATHENA_HTML53_ENABLED
            if (html_profile_ == ATHENA_HTML_PROFILE_HTML_5_3)
                return ATHENA_STATUS_NOT_COMPILED;
#endif
#if !ATHENA_HTML52_ENABLED
            if (html_profile_ == ATHENA_HTML_PROFILE_HTML_5_2)
                return ATHENA_STATUS_NOT_COMPILED;
#endif
#if !ATHENA_HTML51_ENABLED
            if (html_profile_ == ATHENA_HTML_PROFILE_HTML_5_1)
                return ATHENA_STATUS_NOT_COMPILED;
#endif
            if (html_profile_ == ATHENA_HTML_PROFILE_HTML_5_0 ||
                html_profile_ == ATHENA_HTML_PROFILE_HTML_5_1 ||
                html_profile_ == ATHENA_HTML_PROFILE_HTML_5_2)
                return parse_html5(source, document_id, source_index,
                    html5_fragment_context_[0] != '\0' ? html5_fragment_context_ : 0);
            if (xhtml_profile())
            {
                const athena_status_t status = parse_xhtml(source, document_id, source_index);
                if (status != ATHENA_STATUS_SUCCESS) return status;
                const athena_status_t validation = html20_validate();
                xhtml_case_sensitive_ = false;
                return validation;
            }
            if (source.bytes == 0 && source.byte_size != 0u)
                return ATHENA_STATUS_UNSUPPORTED_FEATURE;
            if (html_profile_ != ATHENA_HTML_PROFILE_HTML_1_0 &&
                html_profile_ != ATHENA_HTML_PROFILE_HTML_2_0 &&
                html_profile_ != ATHENA_HTML_PROFILE_HTML_3_2 &&
                !html401_profile())
                return parse_html_bytes(source, document_id, source_index);
            (void)encoding_scratch_.resize(0u);
            for (uint32_t index = 0u; index < source.byte_size; ++index)
            {
                const uint8_t value = source.bytes[index];
                uint8_t encoded[2];
                uint16_t size = 1u;
                encoded[0] = value;
                if (value >= 0x80u)
                {
                    encoded[0] = (uint8_t)(0xC0u | (value >> 6u));
                    encoded[1] = (uint8_t)(0x80u | (value & 0x3Fu));
                    size = 2u;
                }
                for (uint16_t part = 0u; part < size; ++part)
                {
                    const athena_status_t status = encoding_scratch_.push_back(encoded[part]);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
            }
            source_file decoded = source;
            decoded.bytes = encoding_scratch_.data();
            decoded.byte_size = encoding_scratch_.size();
            if (html20_legacy())
            {
                source_file normalized;
                const athena_status_t prepare_status = html20_prepare(decoded, normalized);
                if (prepare_status != ATHENA_STATUS_SUCCESS) return prepare_status;
                const athena_status_t parse_status = parse_html_bytes(normalized,
                    document_id, source_index);
                const athena_status_t validation_status = parse_status == ATHENA_STATUS_SUCCESS ?
                    html20_validate() : parse_status;
                return validation_status;
            }
            return parse_html_bytes(decoded, document_id, source_index);
        }

        bool html_rawtext(const uint8_t* name, uint32_t size) const ATHENA_NOEXCEPT
        {
            return html20_legacy() ?
                html20_rawtext(name, size) : html1_rawtext(name, size);
        }

        bool html_preformatted(const uint8_t* name, uint32_t size) const ATHENA_NOEXCEPT
        {
            return html20_legacy() ?
                html20_preformatted(name, size) : html1_preformatted(name, size);
        }

        bool html_raw_entities(const uint8_t* name, uint32_t size) const ATHENA_NOEXCEPT
        {
            return html20_legacy() ?
                (html20_named(name, size, "title", 5u) ||
                    html20_named(name, size, "textarea", 8u)) :
                html1_named(name, size, "title", 5u);
        }

        bool html20_optional(const athena_interned_string_t& tag) const ATHENA_NOEXCEPT
        {
            const uint8_t* name = bytes(tag);
            if (html401_profile() &&
                (html20_named(name, tag.size, "thead", 5u) ||
                    html20_named(name, tag.size, "tbody", 5u) ||
                    html20_named(name, tag.size, "tfoot", 5u) ||
                    html20_named(name, tag.size, "colgroup", 8u) ||
                    html20_named(name, tag.size, "optgroup", 8u) ||
                    html20_named(name, tag.size, "tr", 2u) ||
                    html20_named(name, tag.size, "th", 2u) ||
                    html20_named(name, tag.size, "td", 2u))) return true;
            if (html_profile_ == ATHENA_HTML_PROFILE_HTML_3_2 &&
                (html20_named(name, tag.size, "tr", 2u) ||
                    html20_named(name, tag.size, "th", 2u) ||
                    html20_named(name, tag.size, "td", 2u))) return true;
            return html20_named(name, tag.size, "html", 4u) ||
                html20_named(name, tag.size, "head", 4u) ||
                html20_named(name, tag.size, "body", 4u) ||
                html20_named(name, tag.size, "p", 1u) ||
                html20_named(name, tag.size, "li", 2u) ||
                html20_named(name, tag.size, "dt", 2u) ||
                html20_named(name, tag.size, "dd", 2u) ||
                html20_named(name, tag.size, "option", 6u) ||
                html20_named(name, tag.size, "plaintext", 9u);
        }

        bool html20_implicit_end(const athena_interned_string_t& current,
            const uint8_t* next, uint32_t next_size) const ATHENA_NOEXCEPT
        {
            const uint8_t* name = bytes(current);
            if (html_profile_ == ATHENA_HTML_PROFILE_HTML_3_2 ||
                html401_profile())
            {
                if (html401_profile() &&
                    (html20_named(name, current.size, "thead", 5u) ||
                        html20_named(name, current.size, "tbody", 5u) ||
                        html20_named(name, current.size, "tfoot", 5u)))
                    return html20_named(next, next_size, "thead", 5u) ||
                        html20_named(next, next_size, "tbody", 5u) ||
                        html20_named(next, next_size, "tfoot", 5u);
                if (html401_profile() &&
                    html20_named(name, current.size, "colgroup", 8u))
                    return !html20_named(next, next_size, "col", 3u);
                if (html20_named(name, current.size, "tr", 2u))
                    return html20_named(next, next_size, "tr", 2u) ||
                        (html401_profile() &&
                            (html20_named(next, next_size, "thead", 5u) ||
                                html20_named(next, next_size, "tbody", 5u) ||
                                html20_named(next, next_size, "tfoot", 5u)));
                if (html20_named(name, current.size, "th", 2u) ||
                    html20_named(name, current.size, "td", 2u))
                    return html20_named(next, next_size, "th", 2u) ||
                        html20_named(next, next_size, "td", 2u) ||
                        html20_named(next, next_size, "tr", 2u) ||
                        (html401_profile() &&
                            (html20_named(next, next_size, "thead", 5u) ||
                                html20_named(next, next_size, "tbody", 5u) ||
                                html20_named(next, next_size, "tfoot", 5u)));
                if (html20_named(name, current.size, "p", 1u) &&
                    (html20_named(next, next_size, "table", 5u) ||
                        html20_named(next, next_size, "div", 3u) ||
                        html20_named(next, next_size, "center", 6u) ||
                        (html401_profile() &&
                            html20_named(next, next_size, "fieldset", 8u)))) return true;
            }
            if (html20_named(name, current.size, "p", 1u))
                return html20_named(next, next_size, "p", 1u) ||
                    html20_heading(next, next_size) ||
                    html20_named(next, next_size, "dl", 2u) ||
                    html20_named(next, next_size, "ul", 2u) ||
                    html20_named(next, next_size, "ol", 2u) ||
                    html20_named(next, next_size, "dir", 3u) ||
                    html20_named(next, next_size, "menu", 4u) ||
                    html20_named(next, next_size, "address", 7u) ||
                    html20_named(next, next_size, "pre", 3u) ||
                    html20_named(next, next_size, "blockquote", 10u) ||
                    html20_named(next, next_size, "form", 4u) ||
                    html20_named(next, next_size, "hr", 2u);
            if (html20_named(name, current.size, "li", 2u))
                return html20_named(next, next_size, "li", 2u);
            if (html20_named(name, current.size, "dt", 2u) ||
                html20_named(name, current.size, "dd", 2u))
                return html20_named(next, next_size, "dt", 2u) ||
                    html20_named(next, next_size, "dd", 2u);
            if (html20_named(name, current.size, "option", 6u))
                return html20_named(next, next_size, "option", 6u) ||
                    (html401_profile() &&
                        html20_named(next, next_size, "optgroup", 8u));
            if (html401_profile() &&
                html20_named(name, current.size, "optgroup", 8u))
                return html20_named(next, next_size, "optgroup", 8u);
            return false;
        }

        enum html5_token_kind : uint8_t
        {
            html5_token_text = 1,
            html5_token_start = 2,
            html5_token_end = 3,
            html5_token_comment = 4,
            html5_token_doctype = 5,
            html5_token_eof = 6,
            html5_token_processing = 7,
            html5_token_ignored = 8
        };

        struct html5_token
        {
            const uint8_t* data;
            uint32_t size;
            uint16_t first_attribute;
            uint16_t attribute_count;
            html5_token_kind kind;
            bool self_closing;
            bool closed;
        };

        static bool html5_name_start(uint8_t value) ATHENA_NOEXCEPT
        {
            return value != 0u && value != (uint8_t)' ' && value != (uint8_t)'\t' &&
                value != (uint8_t)'\n' && value != (uint8_t)'\r' && value != (uint8_t)'\f' &&
                value != (uint8_t)'/' && value != (uint8_t)'>' && value != (uint8_t)'=';
        }

        static bool html5_name_byte(uint8_t value) ATHENA_NOEXCEPT
        {
            return html5_name_start(value);
        }

        static bool html5_alpha(uint8_t value) ATHENA_NOEXCEPT
        {
            return (value >= (uint8_t)'A' && value <= (uint8_t)'Z') ||
                (value >= (uint8_t)'a' && value <= (uint8_t)'z');
        }

        static bool html5_space(uint8_t value) ATHENA_NOEXCEPT
        {
            return value == (uint8_t)' ' || value == (uint8_t)'\t' || value == (uint8_t)'\n' ||
                value == (uint8_t)'\r' || value == (uint8_t)'\f';
        }

        athena_status_t html5_attribute(html5_token& token, const uint8_t* name,
            uint32_t name_size, const uint8_t* value, uint32_t value_size) ATHENA_NOEXCEPT
        {
            uint16_t name_id = 0u;
            athena_status_t status = intern(name, name_size, true, &name_id);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            for (uint16_t index = token.first_attribute;
                index < attributes_.size(); ++index)
                if (attributes_[index].name_id == name_id) return ATHENA_STATUS_SUCCESS;
            athena_dom_attribute_t attribute;
            memset(&attribute, 0, sizeof(attribute));
            attribute.node_index = ATHENA_INVALID_ID16;
            attribute.name_id = name_id;
            status = html_profile_ >= ATHENA_HTML_PROFILE_HTML_5_0 ?
                intern_html5_attribute(value, value_size, &attribute.value_id) :
                intern_html_text(value, value_size, false, &attribute.value_id);
            if (status == ATHENA_STATUS_SUCCESS) status = attributes_.push_back(attribute);
            if (status == ATHENA_STATUS_SUCCESS) ++token.attribute_count;
            return status;
        }

        athena_status_t html5_next(const source_file& source, uint32_t& cursor,
            const uint8_t* raw_name, uint32_t raw_size, uint8_t raw_kind,
            html5_token& token) ATHENA_NOEXCEPT
        {
            memset(&token, 0, sizeof(token));
            token.first_attribute = attributes_.size();
            const uint8_t* data = source.bytes;
            const uint32_t size = source.byte_size;
            if (raw_kind != 0u && raw_name == 0 && cursor < size)
            {
                token.kind = html5_token_text;
                token.data = data + cursor;
                token.size = size - cursor;
                cursor = size;
                return ATHENA_STATUS_SUCCESS;
            }
            if (raw_kind == 1u && cursor + 11u <= size && raw_name != 0 &&
                equal_literal(raw_name, raw_size, "noscript", 8u, true) &&
                equal_literal(data + cursor, 11u, "<plaintext>", 11u, true))
            {
                token.kind = html5_token_start;
                token.data = data + cursor + 1u;
                token.size = 9u;
                cursor += 11u;
                return ATHENA_STATUS_SUCCESS;
            }
            if (raw_kind == 1u && cursor < size && raw_name != 0 &&
                equal_literal(raw_name, raw_size, "script", 6u, true) &&
                !html5_raw_end(data, size, cursor, raw_name, raw_size))
            {
                const uint32_t begin = cursor;
                uint8_t state = 0u;
                while (cursor < size)
                {
                    if (state == 2u && html5_raw_end(data, size, cursor, raw_name, raw_size))
                    {
                        state = 1u;
                        cursor += 2u + raw_size;
                        continue;
                    }
                    if (state != 2u && html5_raw_end(data, size, cursor, raw_name, raw_size)) break;
                    if (state == 0u && cursor + 4u <= size &&
                        memcmp(data + cursor, "<!--", 4u) == 0)
                    {
                        state = 1u;
                        cursor += 4u;
                        continue;
                    }
                    if (state == 1u && html5_script_start(data, size, cursor, raw_name, raw_size))
                    {
                        state = 2u;
                        cursor += 1u + raw_size;
                        continue;
                    }
                    if (state != 0u && cursor + 3u <= size &&
                        memcmp(data + cursor, "-->", 3u) == 0)
                    {
                        state = 0u;
                        cursor += 3u;
                        continue;
                    }
                    if (state == 1u && cursor + 4u <= size &&
                        memcmp(data + cursor, "--!>", 4u) == 0)
                    {
                        state = 0u;
                        cursor += 4u;
                        continue;
                    }
                    ++cursor;
                }
                token.kind = html5_token_text;
                token.data = data + begin;
                token.size = cursor - begin;
                return ATHENA_STATUS_SUCCESS;
            }
            if (raw_kind != 0u && cursor < size && raw_name != 0 && raw_kind != 3u &&
                !html5_raw_end(data, size, cursor, raw_name, raw_size))
            {
                const uint32_t begin = cursor;
                while (cursor < size && !html5_raw_end(data, size, cursor, raw_name, raw_size)) ++cursor;
                token.kind = html5_token_text;
                token.data = data + begin;
                token.size = cursor - begin;
                return ATHENA_STATUS_SUCCESS;
            }
            if (cursor >= size)
            {
                token.kind = html5_token_eof;
                return ATHENA_STATUS_SUCCESS;
            }
            if (data[cursor] != (uint8_t)'<' || raw_kind == 3u)
            {
                const uint32_t begin = cursor;
                while (cursor < size && (raw_kind == 3u || data[cursor] != (uint8_t)'<')) ++cursor;
                token.kind = html5_token_text;
                token.data = data + begin;
                token.size = cursor - begin;
                return ATHENA_STATUS_SUCCESS;
            }
            if (cursor + 4u <= size && memcmp(data + cursor, "<!--", 4u) == 0)
            {
                cursor += 4u;
                token.kind = html5_token_comment;
                const uint32_t begin = cursor;
                if (cursor < size && data[cursor] == (uint8_t)'>')
                {
                    token.data = data + begin;
                    token.closed = true;
                    ++cursor;
                    return ATHENA_STATUS_SUCCESS;
                }
                if (cursor + 1u < size && data[cursor] == (uint8_t)'-' &&
                    data[cursor + 1u] == (uint8_t)'>')
                {
                    token.data = data + begin;
                    token.closed = true;
                    cursor += 2u;
                    return ATHENA_STATUS_SUCCESS;
                }
                while (cursor < size)
                {
                    if ((cursor + 3u <= size && memcmp(data + cursor, "-->", 3u) == 0) ||
                        (cursor + 4u <= size && memcmp(data + cursor, "--!>", 4u) == 0))
                    {
                        token.data = data + begin;
                        token.size = cursor - begin;
                        token.closed = true;
                        cursor += data[cursor + 2u] == (uint8_t)'>' ? 3u : 4u;
                        return ATHENA_STATUS_SUCCESS;
                    }
                    ++cursor;
                }
                token.data = data + begin;
                token.size = cursor - begin;
                if (token.size >= 2u && data[cursor - 1u] == (uint8_t)'-' &&
                    data[cursor - 2u] == (uint8_t)'-') token.size -= 2u;
                return ATHENA_STATUS_SUCCESS;
            }
            if (cursor + 9u <= size && data[cursor + 1u] == (uint8_t)'!' &&
                equal_literal(data + cursor + 2u, 7u, "doctype", 7u, true))
            {
                cursor += 9u;
                token.kind = html5_token_doctype;
                const uint32_t begin = cursor;
                while (cursor < size && data[cursor] != (uint8_t)'>') ++cursor;
                token.data = data + begin;
                token.size = cursor - begin;
                if (cursor < size)
                {
                    token.closed = true;
                    ++cursor;
                }
                return ATHENA_STATUS_SUCCESS;
            }
            if (cursor + 2u <= size && data[cursor + 1u] == (uint8_t)'?')
            {
                cursor += 2u;
                token.kind = html5_token_processing;
                const uint32_t begin = cursor;
                while (cursor < size && data[cursor] != (uint8_t)'>') ++cursor;
                token.data = data + begin;
                token.size = cursor - begin;
                if (token.size != 0u && data[cursor - 1u] == (uint8_t)'?') --token.size;
                if (cursor < size) ++cursor;
                return ATHENA_STATUS_SUCCESS;
            }
            if (cursor + 3u <= size && memcmp(data + cursor, "</>", 3u) == 0)
            {
                cursor += 3u;
                token.kind = html5_token_ignored;
                return ATHENA_STATUS_SUCCESS;
            }
            if (cursor + 2u == size && data[cursor + 1u] == (uint8_t)'/')
            {
                cursor = size;
                token.kind = html5_token_text;
                token.data = data + cursor - 2u;
                token.size = 2u;
                return ATHENA_STATUS_SUCCESS;
            }
            if ((cursor + 2u <= size && data[cursor + 1u] == (uint8_t)'!') ||
                (cursor + 2u < size && data[cursor + 1u] == (uint8_t)'/' &&
                    !html5_alpha(data[cursor + 2u])))
            {
                token.kind = html5_token_comment;
                cursor += 2u;
                const uint32_t begin = cursor;
                while (cursor < size && data[cursor] != (uint8_t)'>') ++cursor;
                token.data = data + begin;
                token.size = cursor - begin;
                if (cursor < size) ++cursor;
                return ATHENA_STATUS_SUCCESS;
            }
            const bool closing = cursor + 1u < size && data[cursor + 1u] == (uint8_t)'/';
            if (cursor + 1u >= size || (!closing && !html5_alpha(data[cursor + 1u])))
            {
                token.kind = html5_token_text;
                token.data = data + cursor;
                token.size = 1u;
                ++cursor;
                return ATHENA_STATUS_SUCCESS;
            }
            cursor += closing ? 2u : 1u;
            const uint32_t name_begin = cursor;
            while (cursor < size && html5_name_byte(data[cursor])) ++cursor;
            if (cursor == name_begin)
            {
                token.kind = html5_token_text;
                token.data = data + name_begin - 1u;
                token.size = 1u;
                return ATHENA_STATUS_SUCCESS;
            }
            token.kind = closing ? html5_token_end : html5_token_start;
            token.data = data + name_begin;
            token.size = cursor - name_begin;
            while (cursor < size)
            {
                while (cursor < size && html5_space(data[cursor])) ++cursor;
                if (cursor == size) return ATHENA_STATUS_SUCCESS;
                if (data[cursor] == (uint8_t)'>')
                {
                    ++cursor;
                    return ATHENA_STATUS_SUCCESS;
                }
                if (data[cursor] == (uint8_t)'/' && cursor + 1u < size &&
                    data[cursor + 1u] == (uint8_t)'>')
                {
                    cursor += 2u;
                    token.self_closing = true;
                    return ATHENA_STATUS_SUCCESS;
                }
                const uint32_t attribute_begin = cursor;
                while (cursor < size && html5_name_byte(data[cursor])) ++cursor;
                if (cursor == attribute_begin)
                {
                    ++cursor;
                    continue;
                }
                const uint32_t attribute_size = cursor - attribute_begin;
                while (cursor < size && html5_space(data[cursor])) ++cursor;
                uint32_t value_begin = cursor;
                uint32_t value_size = 0u;
                if (cursor < size && data[cursor] == (uint8_t)'=')
                {
                    ++cursor;
                    while (cursor < size && html5_space(data[cursor])) ++cursor;
                    if (cursor < size && (data[cursor] == (uint8_t)'\"' ||
                        data[cursor] == (uint8_t)'\''))
                    {
                        const uint8_t quote = data[cursor++];
                        value_begin = cursor;
                        while (cursor < size && data[cursor] != quote) ++cursor;
                        value_size = cursor - value_begin;
                        if (cursor < size) ++cursor;
                    }
                    else
                    {
                        value_begin = cursor;
                        while (cursor < size && !html5_space(data[cursor]) &&
                            data[cursor] != (uint8_t)'>') ++cursor;
                        value_size = cursor - value_begin;
                    }
                }
                athena_status_t status = ATHENA_STATUS_SUCCESS;
                if (!closing)
                    status = html5_attribute(token, data + attribute_begin, attribute_size,
                        data + value_begin, value_size);
                if (status != ATHENA_STATUS_SUCCESS) return status;
            }
            return ATHENA_STATUS_SUCCESS;
        }

        athena_status_t html5_json_string(FILE* output, const uint8_t* data,
            uint32_t size) const ATHENA_NOEXCEPT
        {
            fputc('\"', output);
            for (uint32_t index = 0u; index < size; ++index)
            {
                const uint8_t value = data[index];
                if (value == (uint8_t)'\"' || value == (uint8_t)'\\')
                {
                    fputc('\\', output);
                    fputc((int)value, output);
                }
                else if (value == (uint8_t)'\b') fputs("\\b", output);
                else if (value == (uint8_t)'\f') fputs("\\f", output);
                else if (value == (uint8_t)'\n') fputs("\\n", output);
                else if (value == (uint8_t)'\r') fputs("\\r", output);
                else if (value == (uint8_t)'\t') fputs("\\t", output);
                else if (value < 0x20u) fprintf(output, "\\u%04x", (unsigned int)value);
                else fputc((int)value, output);
            }
            fputc('\"', output);
            return (athena_status_t)(ferror(output) ? ATHENA_STATUS_IO_ERROR : ATHENA_STATUS_SUCCESS);
        }

        athena_status_t html5_json_nullable(FILE* output, const uint8_t* data,
            uint32_t size) const ATHENA_NOEXCEPT
        {
            if (data == 0)
            {
                fputs("null", output);
                return (athena_status_t)(ferror(output) ? ATHENA_STATUS_IO_ERROR : ATHENA_STATUS_SUCCESS);
            }
            return html5_json_string(output, data, size);
        }

        athena_status_t html5_flush_characters(FILE* output, athena::vector<uint8_t>& pending,
            uint8_t raw_kind, bool& first) ATHENA_NOEXCEPT
        {
            if (pending.size() == 0u) return ATHENA_STATUS_SUCCESS;
            if (!first) fputc(',', output);
            fputs("[\"Character\",", output);
            athena_status_t status = ATHENA_STATUS_SUCCESS;
            if (raw_kind == 1u || raw_kind >= 3u)
            {
                status = html5_json_string(output, pending.data(), pending.size());
            }
            else
            {
                uint16_t text_id = 0u;
                status = intern_html_text(pending.data(), pending.size(), false, &text_id);
                if (status == ATHENA_STATUS_SUCCESS)
                    status = html5_json_string(output, bytes(strings_[text_id]),
                        strings_[text_id].size);
            }
            fputs("]", output);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            first = false;
            (void)pending.resize(0u);
            return (athena_status_t)(ferror(output) ? ATHENA_STATUS_IO_ERROR : ATHENA_STATUS_SUCCESS);
        }

        struct html5_doctype_info
        {
            const uint8_t* name;
            const uint8_t* public_id;
            const uint8_t* system_id;
            uint32_t name_size;
            uint32_t public_size;
            uint32_t system_size;
            bool correct;
        };

        void html5_doctype_read(const html5_token& token,
            html5_doctype_info& info) const ATHENA_NOEXCEPT
        {
            memset(&info, 0, sizeof(info));
            const uint8_t* data = token.data;
            const uint32_t size = token.size;
            uint32_t cursor = 0u;
            info.correct = token.closed;
            while (cursor < size && html5_space(data[cursor])) ++cursor;
            if (cursor == size) info.correct = false;
            else
            {
                const uint32_t begin = cursor;
                while (cursor < size && !html5_space(data[cursor])) ++cursor;
                info.name = data + begin;
                info.name_size = cursor - begin;
            }
            while (cursor < size && html5_space(data[cursor])) ++cursor;
            uint8_t mode = 0u;
            if (cursor < size)
            {
                if (cursor + 6u <= size && equal_literal(data + cursor, 6u, "public", 6u, true))
                {
                    mode = 1u;
                    cursor += 6u;
                }
                else if (cursor + 6u <= size && equal_literal(data + cursor, 6u, "system", 6u, true))
                {
                    mode = 2u;
                    cursor += 6u;
                }
                else info.correct = false;
            }
            while (cursor < size && html5_space(data[cursor])) ++cursor;
            if (mode == 1u && cursor < size)
            {
                const uint8_t quote = data[cursor];
                if (quote != (uint8_t)'\"' && quote != (uint8_t)'\'') info.correct = false;
                else
                {
                    ++cursor;
                    info.public_id = data + cursor;
                    const uint32_t begin = cursor;
                    while (cursor < size && data[cursor] != quote) ++cursor;
                    info.public_size = cursor - begin;
                    if (cursor == size) info.correct = false;
                    else ++cursor;
                }
            }
            else if (mode == 1u) info.correct = false;
            while (cursor < size && html5_space(data[cursor])) ++cursor;
            if (mode == 2u && cursor < size)
            {
                const uint8_t quote = data[cursor];
                if (quote != (uint8_t)'\"' && quote != (uint8_t)'\'') info.correct = false;
                else
                {
                    ++cursor;
                    info.system_id = data + cursor;
                    const uint32_t begin = cursor;
                    while (cursor < size && data[cursor] != quote) ++cursor;
                    info.system_size = cursor - begin;
                    if (cursor == size) info.correct = false;
                    else ++cursor;
                }
            }
            else if (mode == 2u) info.correct = false;
            if (mode == 1u && cursor < size)
            {
                const uint8_t quote = data[cursor];
                if (quote != (uint8_t)'\"' && quote != (uint8_t)'\'') info.correct = false;
                else
                {
                    ++cursor;
                    info.system_id = data + cursor;
                    const uint32_t begin = cursor;
                    while (cursor < size && data[cursor] != quote) ++cursor;
                    info.system_size = cursor - begin;
                    if (cursor == size) info.correct = false;
                    else ++cursor;
                }
            }
            while (cursor < size && html5_space(data[cursor])) ++cursor;
            if (cursor != size) info.correct = false;
        }

        athena_status_t html5_write_doctype(FILE* output, const html5_token& token,
            bool& first) ATHENA_NOEXCEPT
        {
            html5_doctype_info info;
            html5_doctype_read(token, info);
            uint16_t folded_name = ATHENA_INVALID_ID16;
            if (info.name != 0)
            {
                const athena_status_t status = intern(info.name, info.name_size, true, &folded_name);
                if (status != ATHENA_STATUS_SUCCESS) return status;
                info.name = bytes(strings_[folded_name]);
                info.name_size = strings_[folded_name].size;
            }
            if (!first) fputc(',', output);
            fputs("[\"DOCTYPE\",", output);
            html5_json_nullable(output, info.name, info.name_size);
            fputc(',', output);
            html5_json_nullable(output, info.public_id, info.public_size);
            fputc(',', output);
            html5_json_nullable(output, info.system_id, info.system_size);
            fprintf(output, ",%s]", info.correct ? "true" : "false");
            first = false;
            return (athena_status_t)(ferror(output) ? ATHENA_STATUS_IO_ERROR : ATHENA_STATUS_SUCCESS);
        }

        athena_status_t html5_write_tag(FILE* output, const html5_token& token,
            bool start, bool& first) ATHENA_NOEXCEPT
        {
            uint16_t name_id = 0u;
            athena_status_t status = intern(token.data, token.size, true, &name_id);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            if (!first) fputc(',', output);
            fputs(start ? "[\"StartTag\"," : "[\"EndTag\",", output);
            status = html5_json_string(output, bytes(strings_[name_id]), strings_[name_id].size);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            if (start)
            {
                fputc(',', output);
                fputc('{', output);
                for (uint16_t index = 0u; index < token.attribute_count; ++index)
                {
                    const athena_dom_attribute_t& attribute = attributes_[token.first_attribute + index];
                    if (index != 0u) fputc(',', output);
                    status = html5_json_string(output, bytes(strings_[attribute.name_id]),
                        strings_[attribute.name_id].size);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                    fputc(':', output);
                    status = html5_json_string(output, bytes(strings_[attribute.value_id]),
                        strings_[attribute.value_id].size);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
                fputc('}', output);
                if (token.self_closing) fputs(",true", output);
            }
            fputc(']', output);
            first = false;
            return (athena_status_t)(ferror(output) ? ATHENA_STATUS_IO_ERROR : ATHENA_STATUS_SUCCESS);
        }

        athena_status_t html5_tokenize_for_test(const source_file& source,
            uint8_t raw_kind, const uint8_t* raw_name, uint32_t raw_size,
            athena::memory_resource& memory, FILE* output) ATHENA_NOEXCEPT
        {
            athena::vector<uint8_t> pending(memory);
            if (pending.enable_growth(1u) != ATHENA_STATUS_SUCCESS ||
                pending.reserve(128u) != ATHENA_STATUS_SUCCESS) return ATHENA_STATUS_OUT_OF_MEMORY;
            uint32_t cursor = 0u;
            bool first = true;
            fputc('[', output);
            for (;;)
            {
                html5_token token;
                const athena_status_t next_status = html5_next(source, cursor,
                    raw_name, raw_size, raw_kind, token);
                if (next_status != ATHENA_STATUS_SUCCESS) return next_status;
                if (token.kind == html5_token_eof) break;
                if (token.kind == html5_token_ignored) continue;
                if (token.kind == html5_token_text)
                {
                    for (uint32_t index = 0u; index < token.size; ++index)
                    {
                        const athena_status_t status = pending.push_back(token.data[index]);
                        if (status != ATHENA_STATUS_SUCCESS) return status;
                    }
                    continue;
                }
                athena_status_t status = html5_flush_characters(output, pending, raw_kind, first);
                if (status != ATHENA_STATUS_SUCCESS) return status;
                if (token.kind == html5_token_comment)
                {
                    if (!first) fputc(',', output);
                    fputs("[\"Comment\",", output);
                    status = html5_json_string(output, token.data, token.size);
                    fputc(']', output);
                    first = false;
                }
                else if (token.kind == html5_token_doctype)
                {
                    status = html5_write_doctype(output, token, first);
                }
                else if (token.kind == html5_token_processing)
                {
                    uint32_t split = 0u;
                    while (split < token.size && !html5_space(token.data[split])) ++split;
                    const uint32_t name_size = split;
                    while (split < token.size && html5_space(token.data[split])) ++split;
                    if (!first) fputc(',', output);
                    fputs("[\"ProcessingInstruction\",", output);
                    status = html5_json_string(output, token.data, name_size);
                    fputc(',', output);
                    if (status == ATHENA_STATUS_SUCCESS)
                        status = html5_json_string(output, token.data + split, token.size - split);
                    fputc(']', output);
                    first = false;
                }
                else
                {
                    status = html5_write_tag(output, token, token.kind == html5_token_start, first);
                }
                if (status != ATHENA_STATUS_SUCCESS) return status;
                if (token.kind == html5_token_end && raw_name != 0 &&
                    equal_literal(token.data, token.size, (const char*)raw_name, raw_size, true))
                {
                    raw_name = 0;
                    raw_size = 0u;
                    raw_kind = 0u;
                }
            }
            const athena_status_t status = html5_flush_characters(output, pending, raw_kind, first);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            fputc(']', output);
            return (athena_status_t)(ferror(output) ? ATHENA_STATUS_IO_ERROR : ATHENA_STATUS_SUCCESS);
        }

        bool html5_named(const athena_dom_node_t& node, const char* name,
            uint32_t size) const ATHENA_NOEXCEPT
        {
            return (node.flags & ATHENA_DOM_NODE_KIND_MASK) == ATHENA_DOM_NODE_ELEMENT &&
                equal_literal(bytes(strings_[node.name_id]), strings_[node.name_id].size,
                    name, size, true);
        }

        bool html5_void(const uint8_t* name, uint32_t size) const ATHENA_NOEXCEPT
        {
            return void_element(name, size) || equal_literal(name, size, "basefont", 8u, true) ||
                equal_literal(name, size, "bgsound", 7u, true) ||
                equal_literal(name, size, "keygen", 6u, true) ||
                equal_literal(name, size, "frame", 5u, true);
        }

        bool html5_heading(const uint8_t* name, uint32_t size) const ATHENA_NOEXCEPT
        {
            return size == 2u && fold(name[0]) == (uint8_t)'h' &&
                name[1] >= (uint8_t)'1' && name[1] <= (uint8_t)'6';
        }

        uint8_t html5_raw(const uint8_t* name, uint32_t size) const ATHENA_NOEXCEPT
        {
            static const char* const raw[] = {
                "script", "style", "xmp", "iframe", "noembed", "noframes"
            };
            for (uint16_t index = 0u; index < sizeof(raw) / sizeof(raw[0]); ++index)
                if (equal_literal(name, size, raw[index], (uint32_t)strlen(raw[index]), true)) return 1u;
            if (equal_literal(name, size, "title", 5u, true) ||
                equal_literal(name, size, "textarea", 8u, true)) return 2u;
            return equal_literal(name, size, "plaintext", 9u, true) ? 3u : 0u;
        }

        bool html5_raw_end(const uint8_t* data, uint32_t size, uint32_t cursor,
            const uint8_t* name, uint32_t name_size) const ATHENA_NOEXCEPT
        {
            if (cursor + 2u + name_size >= size || data[cursor] != (uint8_t)'<' ||
                data[cursor + 1u] != (uint8_t)'/' ||
                !equal_literal(data + cursor + 2u, name_size, (const char*)name, name_size, true))
                return false;
            const uint8_t delimiter = data[cursor + 2u + name_size];
            return html5_space(delimiter) || delimiter == (uint8_t)'/' || delimiter == (uint8_t)'>';
        }

        bool html5_script_start(const uint8_t* data, uint32_t size, uint32_t cursor,
            const uint8_t* name, uint32_t name_size) const ATHENA_NOEXCEPT
        {
            if (cursor + 1u + name_size >= size || data[cursor] != (uint8_t)'<' ||
                !equal_literal(data + cursor + 1u, name_size, (const char*)name, name_size, true))
                return false;
            const uint8_t delimiter = data[cursor + 1u + name_size];
            return html5_space(delimiter) || delimiter == (uint8_t)'/' || delimiter == (uint8_t)'>';
        }

        bool html5_newline_reference(const uint8_t* data, uint32_t size,
            uint32_t* consumed) const ATHENA_NOEXCEPT
        {
            if (consumed == 0 || size < 4u || data[0] != (uint8_t)'&' ||
                data[1] != (uint8_t)'#') return false;
            uint32_t cursor = 2u;
            uint32_t base = 10u;
            if (cursor < size && (data[cursor] == (uint8_t)'x' ||
                data[cursor] == (uint8_t)'X'))
            {
                base = 16u;
                ++cursor;
            }
            const uint32_t digits = cursor;
            uint32_t value = 0u;
            while (cursor < size)
            {
                const uint8_t byte = data[cursor];
                uint32_t number = 0u;
                if (byte >= (uint8_t)'0' && byte <= (uint8_t)'9') number = byte - (uint8_t)'0';
                else if (base == 16u && byte >= (uint8_t)'a' && byte <= (uint8_t)'f')
                    number = byte - (uint8_t)'a' + 10u;
                else if (base == 16u && byte >= (uint8_t)'A' && byte <= (uint8_t)'F')
                    number = byte - (uint8_t)'A' + 10u;
                else break;
                if (value > 10u / base || value * base + number > 10u) return false;
                value = value * base + number;
                ++cursor;
            }
            if (cursor == digits || value != 10u) return false;
            if (cursor < size && data[cursor] == (uint8_t)';') ++cursor;
            *consumed = cursor;
            return true;
        }

        athena_status_t html5_push_literal(const char* name, uint16_t document_id,
            uint16_t source_index, uint16_t* open, uint16_t* last, uint16_t& depth,
            bool self_closing = false) ATHENA_NOEXCEPT
        {
            uint16_t node = 0u;
            athena_status_t status = push_child(open[depth - 1u], ATHENA_DOM_NODE_ELEMENT,
                document_id, source_index, &last[depth - 1u], &node);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            status = intern((const uint8_t*)name, (uint32_t)strlen(name), true,
                &nodes_[node].name_id);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            if (self_closing)
            {
                nodes_[node].flags = (uint16_t)(nodes_[node].flags | ATHENA_DOM_NODE_SELF_CLOSING);
                nodes_[node].subtree_end = nodes_.size();
            }
            else
            {
                if (depth == 256u) return ATHENA_STATUS_OUT_OF_MEMORY;
                open[depth] = node;
                last[depth] = ATHENA_INVALID_ID16;
                ++depth;
            }
            return ATHENA_STATUS_SUCCESS;
        }

        athena_status_t html5_push_token(const html5_token& token, uint16_t document_id,
            uint16_t source_index, uint16_t* open, uint16_t* last, uint16_t& depth)
            ATHENA_NOEXCEPT
        {
            uint16_t node = 0u;
            athena_status_t status = push_child(open[depth - 1u], ATHENA_DOM_NODE_ELEMENT,
                document_id, source_index, &last[depth - 1u], &node);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            status = intern(token.data, token.size, true, &nodes_[node].name_id);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            nodes_[node].first_attribute = token.first_attribute;
            status = sort_attributes(token.first_attribute, token.attribute_count);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            for (uint16_t index = token.first_attribute;
                index < token.first_attribute + token.attribute_count; ++index)
                attributes_[index].node_index = node;
            nodes_[node].attribute_count = token.attribute_count;
            if (html5_void(token.data, token.size))
            {
                nodes_[node].flags = (uint16_t)(nodes_[node].flags | ATHENA_DOM_NODE_SELF_CLOSING);
                nodes_[node].subtree_end = nodes_.size();
            }
            else
            {
                if (depth == 256u) return ATHENA_STATUS_OUT_OF_MEMORY;
                open[depth] = node;
                last[depth] = ATHENA_INVALID_ID16;
                ++depth;
            }
            return ATHENA_STATUS_SUCCESS;
        }

        void html5_close(uint16_t* open, uint16_t& depth) ATHENA_NOEXCEPT
        {
            if (depth <= 1u) return;
            nodes_[open[depth - 1u]].subtree_end = nodes_.size();
            --depth;
        }

        bool html5_close_to(const char* name, uint16_t* open, uint16_t& depth) ATHENA_NOEXCEPT
        {
            uint16_t level = depth;
            while (level > 1u)
            {
                --level;
                if (html5_named(nodes_[open[level]], name, (uint32_t)strlen(name)))
                {
                    while (depth > level) html5_close(open, depth);
                    return true;
                }
            }
            return false;
        }

        bool html5_close_inline(const char* name, uint16_t* open, uint16_t& depth) ATHENA_NOEXCEPT
        {
            for (uint16_t level = depth; level > 1u; --level)
            {
                const uint16_t node = open[level - 1u];
                if (html5_named(nodes_[node], name, (uint32_t)strlen(name)))
                {
                    while (depth >= level) html5_close(open, depth);
                    return true;
                }
                if (html5_special_node(nodes_[node])) return false;
            }
            return false;
        }

        bool html5_close_list_item_start(uint16_t* open, uint16_t& depth) ATHENA_NOEXCEPT
        {
            for (uint16_t level = depth; level > 1u; --level)
            {
                const uint16_t node = open[level - 1u];
                if (html5_named(nodes_[node], "li", 2u))
                {
                    while (depth >= level) html5_close(open, depth);
                    return true;
                }
                if (html5_special_node(nodes_[node]) &&
                    !html5_named(nodes_[node], "address", 7u) &&
                    !html5_named(nodes_[node], "div", 3u) &&
                    !html5_named(nodes_[node], "p", 1u)) return false;
            }
            return false;
        }

        bool html5_close_table_scoped(const char* name, uint16_t* open, uint16_t& depth,
            uint16_t table, uint16_t fragment) ATHENA_NOEXCEPT
        {
            if (fragment == ATHENA_INVALID_ID16) return html5_close_to(name, open, depth);
            for (uint16_t level = depth; level > 1u; --level)
            {
                const uint16_t index = (uint16_t)(level - 1u);
                if (index <= table) return false;
                if (html5_named(nodes_[open[index]], name, (uint32_t)strlen(name)))
                {
                    while (depth > index) html5_close(open, depth);
                    return true;
                }
            }
            return false;
        }

        bool html5_close_raw(const uint8_t* name, uint32_t size,
            uint16_t* open, uint16_t& depth) ATHENA_NOEXCEPT
        {
            uint16_t level = depth;
            while (level > 1u)
            {
                --level;
                const athena_interned_string_t& current = strings_[nodes_[open[level]].name_id];
                if (equal_literal(bytes(current), current.size, (const char*)name, size, true))
                {
                    while (depth > level) html5_close(open, depth);
                    return true;
                }
            }
            return false;
        }

        athena_status_t html5_merge_attributes(uint16_t node, const html5_token& token)
            ATHENA_NOEXCEPT
        {
            if (token.attribute_count > 64u) return ATHENA_STATUS_OUT_OF_MEMORY;
            if (nodes_[node].attribute_count == 0u)
                nodes_[node].first_attribute = token.first_attribute;
            athena_dom_attribute_t saved[64];
            for (uint16_t index = 0u; index < token.attribute_count; ++index)
                saved[index] = attributes_[token.first_attribute + index];
            (void)attributes_.resize(token.first_attribute);
            for (uint16_t index = 0u; index < token.attribute_count; ++index)
            {
                bool duplicate = false;
                for (uint16_t existing = nodes_[node].first_attribute;
                    existing < nodes_[node].first_attribute + nodes_[node].attribute_count; ++existing)
                    if (attributes_[existing].name_id == saved[index].name_id)
                    {
                        duplicate = true;
                        break;
                    }
                if (duplicate) continue;
                saved[index].node_index = node;
                const athena_status_t status = attributes_.push_back(saved[index]);
                if (status != ATHENA_STATUS_SUCCESS) return status;
                ++nodes_[node].attribute_count;
            }
            return sort_attributes(nodes_[node].first_attribute, nodes_[node].attribute_count);
        }

        bool html5_document_has_html(uint16_t root) const ATHENA_NOEXCEPT
        {
            uint16_t child = nodes_[root].first_child;
            for (uint16_t count = 0u; child != ATHENA_INVALID_ID16 && count < nodes_.size(); ++count)
            {
                if (html5_named(nodes_[child], "html", 4u)) return true;
                child = nodes_[child].next_sibling;
            }
            return false;
        }

        athena_status_t html5_ensure_html(uint16_t document_id, uint16_t source_index,
            uint16_t* open, uint16_t* last, uint16_t& depth) ATHENA_NOEXCEPT
        {
            if (depth != 1u) return ATHENA_STATUS_SUCCESS;
            uint16_t html = nodes_[open[0]].first_child;
            for (uint16_t count = 0u; html != ATHENA_INVALID_ID16 && count < nodes_.size(); ++count)
            {
                if (html5_named(nodes_[html], "html", 4u))
                {
                    open[1] = html;
                    last[1] = ATHENA_INVALID_ID16;
                    depth = 2u;
                    uint16_t child = nodes_[html].first_child;
                    for (uint16_t nested = 0u; child != ATHENA_INVALID_ID16 && nested < nodes_.size(); ++nested)
                    {
                        last[1] = child;
                        child = nodes_[child].next_sibling;
                    }
                    return ATHENA_STATUS_SUCCESS;
                }
                html = nodes_[html].next_sibling;
            }
            return html5_push_literal("html", document_id, source_index, open, last, depth);
        }

        athena_status_t html5_ensure_head(uint16_t document_id, uint16_t source_index,
            uint16_t* open, uint16_t* last, uint16_t& depth) ATHENA_NOEXCEPT
        {
            athena_status_t status = html5_ensure_html(document_id, source_index, open, last, depth);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            if (depth == 2u)
            {
                uint16_t child = nodes_[open[1]].first_child;
                for (uint16_t count = 0u; child != ATHENA_INVALID_ID16 && count < nodes_.size(); ++count)
                {
                    if (html5_named(nodes_[child], "head", 4u)) return ATHENA_STATUS_SUCCESS;
                    child = nodes_[child].next_sibling;
                }
                status = html5_push_literal("head", document_id, source_index, open, last, depth);
            }
            return status;
        }

        bool html5_restore_head(uint16_t* open, uint16_t* last, uint16_t& depth) ATHENA_NOEXCEPT
        {
            if (depth != 2u || !html5_named(nodes_[open[1]], "html", 4u)) return false;
            uint16_t head = nodes_[open[1]].first_child;
            for (uint16_t count = 0u; head != ATHENA_INVALID_ID16 && count < nodes_.size(); ++count)
            {
                if (html5_named(nodes_[head], "head", 4u)) break;
                head = nodes_[head].next_sibling;
            }
            if (head == ATHENA_INVALID_ID16) return false;
            open[2] = head;
            last[2] = ATHENA_INVALID_ID16;
            depth = 3u;
            uint16_t child = nodes_[head].first_child;
            for (uint16_t count = 0u; child != ATHENA_INVALID_ID16 && count < nodes_.size(); ++count)
            {
                last[2] = child;
                child = nodes_[child].next_sibling;
            }
            return true;
        }

        athena_status_t html5_restore_body(uint16_t document_id, uint16_t source_index,
            uint16_t* open, uint16_t* last, uint16_t& depth) ATHENA_NOEXCEPT
        {
            if (depth == 1u)
            {
                uint16_t html = nodes_[open[0]].first_child;
                for (uint16_t count = 0u; html != ATHENA_INVALID_ID16 && count < nodes_.size(); ++count)
                {
                    if (html5_named(nodes_[html], "html", 4u))
                    {
                        open[1] = html;
                        last[1] = ATHENA_INVALID_ID16;
                        depth = 2u;
                        uint16_t body = ATHENA_INVALID_ID16;
                        uint16_t child = nodes_[html].first_child;
                        for (uint16_t nested = 0u; child != ATHENA_INVALID_ID16 && nested < nodes_.size(); ++nested)
                        {
                            last[1] = child;
                            if (body == ATHENA_INVALID_ID16 && html5_named(nodes_[child], "body", 4u))
                                body = child;
                            child = nodes_[child].next_sibling;
                        }
                        if (body != ATHENA_INVALID_ID16)
                        {
                            open[2] = body;
                            last[2] = ATHENA_INVALID_ID16;
                            depth = 3u;
                            child = nodes_[body].first_child;
                            for (uint16_t nested = 0u; child != ATHENA_INVALID_ID16 && nested < nodes_.size(); ++nested)
                            {
                                last[2] = child;
                                child = nodes_[child].next_sibling;
                            }
                            return ATHENA_STATUS_SUCCESS;
                        }
                        break;
                    }
                    html = nodes_[html].next_sibling;
                }
            }
            return html5_ensure_body(document_id, source_index, open, last, depth);
        }

        athena_status_t html5_ensure_body(uint16_t document_id, uint16_t source_index,
            uint16_t* open, uint16_t* last, uint16_t& depth) ATHENA_NOEXCEPT
        {
            athena_status_t status = html5_ensure_html(document_id, source_index, open, last, depth);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            if (depth == 2u && html5_named(nodes_[open[1]], "html", 4u))
            {
                uint16_t child = nodes_[open[1]].first_child;
                for (uint16_t count = 0u; child != ATHENA_INVALID_ID16 && count < nodes_.size(); ++count)
                {
                    if (html5_named(nodes_[child], "frameset", 8u)) return ATHENA_STATUS_SUCCESS;
                    child = nodes_[child].next_sibling;
                }
            }
            if (depth == 2u && html5_named(nodes_[open[1]], "html", 4u))
            {
                status = html5_ensure_head(document_id, source_index, open, last, depth);
                if (status != ATHENA_STATUS_SUCCESS) return status;
            }
            if (depth > 2u && html5_named(nodes_[open[2]], "head", 4u))
            {
                while (depth > 2u) html5_close(open, depth);
            }
            if (depth == 2u)
                status = html5_push_literal("body", document_id, source_index, open, last, depth);
            return status;
        }

        athena_status_t html5_merge_text(uint16_t node, uint16_t other) ATHENA_NOEXCEPT
        {
            const athena_interned_string_t& left_record = strings_[nodes_[node].text_id];
            const athena_interned_string_t& right_record = strings_[other];
            if ((uint32_t)left_record.size + right_record.size > 65535u)
                return ATHENA_STATUS_OUT_OF_MEMORY;
            (void)encoding_scratch_.resize(0u);
            athena_status_t status = ATHENA_STATUS_SUCCESS;
            for (uint16_t index = 0u; index < left_record.size; ++index)
            {
                status = encoding_scratch_.push_back(bytes(left_record)[index]);
                if (status != ATHENA_STATUS_SUCCESS) return status;
            }
            for (uint16_t index = 0u; index < right_record.size; ++index)
            {
                status = encoding_scratch_.push_back(bytes(right_record)[index]);
                if (status != ATHENA_STATUS_SUCCESS) return status;
            }
            return intern(encoding_scratch_.data(), encoding_scratch_.size(), false,
                &nodes_[node].text_id);
        }

        athena_status_t html5_text(const uint8_t* data, uint32_t size, bool raw,
            uint16_t* open, uint16_t* last, uint16_t depth,
            uint16_t document_id, uint16_t source_index) ATHENA_NOEXCEPT
        {
            if (size == 0u || depth <= 1u) return ATHENA_STATUS_SUCCESS;
            uint16_t text_id = 0u;
            athena_status_t status = raw ? intern(data, size, false, &text_id) :
                intern_html_text(data, size, false, &text_id);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            const uint16_t previous = last[depth - 1u];
            if (previous != ATHENA_INVALID_ID16 &&
                (nodes_[previous].flags & (ATHENA_DOM_NODE_KIND_MASK | ATHENA_DOM_NODE_COMMENT |
                    ATHENA_DOM_NODE_PI | ATHENA_DOM_NODE_DOCTYPE)) == ATHENA_DOM_NODE_TEXT)
                return html5_merge_text(previous, text_id);
            uint16_t node = 0u;
            status = push_child(open[depth - 1u], ATHENA_DOM_NODE_TEXT,
                document_id, source_index, &last[depth - 1u], &node);
            if (status == ATHENA_STATUS_SUCCESS) nodes_[node].text_id = text_id;
            return status;
        }

        static void html5_shift(uint16_t& index, uint16_t position) ATHENA_NOEXCEPT
        {
            if (index != ATHENA_INVALID_ID16 && index >= position) ++index;
        }

        athena_status_t html5_foster_insert(uint16_t kind, uint16_t string_id,
            uint16_t first_attribute, uint16_t attribute_count, uint16_t parent,
            uint16_t previous, uint16_t table, uint16_t following, uint16_t* open, uint16_t* last,
            uint16_t depth, uint16_t* formatting, uint16_t format_depth,
            uint16_t document_id, uint16_t source_index, uint16_t& inserted) ATHENA_NOEXCEPT
        {
            athena_status_t status = push_node(kind, document_id, source_index, &inserted);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            if (kind == ATHENA_DOM_NODE_TEXT) nodes_[inserted].text_id = string_id;
            else nodes_[inserted].name_id = string_id;
            const uint16_t position = table;
            athena_dom_node_t value = std::move(nodes_[inserted]);
            for (uint16_t index = inserted; index > position; --index)
                nodes_[index] = std::move(nodes_[index - 1u]);
            nodes_[position] = std::move(value);
            inserted = position;
            for (uint16_t index = 0u; index < nodes_.size(); ++index)
            {
                athena_dom_node_t& node = nodes_[index];
                html5_shift(node.parent, position);
                html5_shift(node.first_child, position);
                html5_shift(node.next_sibling, position);
                html5_shift(node.previous_sibling, position);
                html5_shift(node.subtree_end, position);
            }
            for (uint16_t index = 0u; index < attributes_.size(); ++index)
                if (attributes_[index].node_index != ATHENA_INVALID_ID16 &&
                    attributes_[index].node_index >= position) ++attributes_[index].node_index;
            for (uint16_t level = 0u; level < depth; ++level)
            {
                html5_shift(open[level], position);
                html5_shift(last[level], position);
            }
            for (uint16_t index = 0u; index < format_depth; ++index)
                html5_shift(formatting[index], position);
            html5_shift(parent, position);
            html5_shift(previous, position);
            html5_shift(following, position);
            if (cell_marker_table_ != 0u && cell_marker_table_ >= position) ++cell_marker_table_;
            athena_dom_node_t& node = nodes_[inserted];
            node.first_attribute = first_attribute;
            node.parent = parent;
            node.previous_sibling = previous;
            node.next_sibling = following;
            node.subtree_end = (uint16_t)(inserted + 1u);
            if (previous == ATHENA_INVALID_ID16) nodes_[parent].first_child = inserted;
            else nodes_[previous].next_sibling = inserted;
            if (following != ATHENA_INVALID_ID16) nodes_[following].previous_sibling = inserted;
            for (uint16_t index = first_attribute;
                index < first_attribute + attribute_count; ++index)
                attributes_[index].node_index = inserted;
            return sort_attributes(first_attribute, attribute_count);
        }

        athena_status_t html5_foster_text(const uint8_t* data, uint32_t size, bool raw,
            uint16_t parent, uint16_t previous, uint16_t position, uint16_t following,
            uint16_t* open, uint16_t* last, uint16_t depth,
            uint16_t* formatting, uint16_t format_depth,
            uint16_t document_id, uint16_t source_index) ATHENA_NOEXCEPT
        {
            uint16_t text_id = 0u;
            athena_status_t status = raw ? intern(data, size, false, &text_id) :
                intern_html_text(data, size, false, &text_id);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            if (previous != ATHENA_INVALID_ID16 &&
                (nodes_[previous].flags & (ATHENA_DOM_NODE_KIND_MASK | ATHENA_DOM_NODE_COMMENT |
                    ATHENA_DOM_NODE_PI | ATHENA_DOM_NODE_DOCTYPE)) == ATHENA_DOM_NODE_TEXT)
                return html5_merge_text(previous, text_id);
            uint16_t inserted = 0u;
            status = html5_foster_insert(ATHENA_DOM_NODE_TEXT, text_id, 0u, 0u,
                parent, previous, position, following, open, last, depth, formatting,
                format_depth, document_id, source_index, inserted);
            if (status == ATHENA_STATUS_SUCCESS && following == ATHENA_INVALID_ID16 &&
                parent == open[depth - 1u]) last[depth - 1u] = inserted;
            return status;
        }

        bool html5_foster_target(const uint16_t* open, uint16_t depth) const ATHENA_NOEXCEPT
        {
            static const char* const names[] = { "table", "tbody", "tfoot", "thead", "tr", "colgroup" };
            if (depth <= 1u) return false;
            const athena_dom_node_t& current = nodes_[open[depth - 1u]];
            for (uint16_t index = 0u; index < sizeof(names) / sizeof(names[0]); ++index)
                if (html5_named(current, names[index], (uint32_t)strlen(names[index]))) return true;
            return false;
        }

        uint16_t html5_append_position(uint16_t node) const ATHENA_NOEXCEPT
        {
            for (uint16_t level = 0u; level < 256u; ++level)
            {
                if (nodes_[node].next_sibling != ATHENA_INVALID_ID16)
                    return nodes_[node].next_sibling;
                if (nodes_[node].parent == ATHENA_INVALID_ID16) break;
                node = nodes_[node].parent;
            }
            return ATHENA_INVALID_ID16;
        }

        athena_status_t html5_push_body_token(const html5_token& token, uint16_t document_id,
            uint16_t source_index, uint16_t* open, uint16_t* last, uint16_t& depth,
            uint16_t table, uint16_t* formatting, uint16_t format_depth) ATHENA_NOEXCEPT
        {
            if (table == 0u && html5_append_position(open[depth - 1u]) == ATHENA_INVALID_ID16)
                return html5_push_token(token, document_id, source_index, open, last, depth);
            const bool foster = html5_foster_target(open, depth);
            if (foster && token.kind == html5_token_start && equal_literal(token.data, token.size, "a", 1u, true))
                fostered_anchor_ = true;
            const uint16_t parent = foster ? nodes_[table].parent : open[depth - 1u];
            const uint16_t previous = foster ? nodes_[table].previous_sibling : last[depth - 1u];
            const uint16_t position = foster ? table : html5_append_position(parent);
            if (!foster && position == ATHENA_INVALID_ID16)
                return html5_push_token(token, document_id, source_index, open, last, depth);
            const uint16_t following = foster ? table : ATHENA_INVALID_ID16;
            uint16_t name_id = 0u;
            athena_status_t status = intern(token.data, token.size, true, &name_id);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            uint16_t inserted = 0u;
            status = html5_foster_insert(ATHENA_DOM_NODE_ELEMENT, name_id,
                token.first_attribute, token.attribute_count, parent, previous, position,
                following, open, last, depth, formatting, format_depth,
                document_id, source_index, inserted);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            nodes_[inserted].attribute_count = token.attribute_count;
            if (!foster) last[depth - 1u] = inserted;
            if (html5_void(token.data, token.size))
                nodes_[inserted].flags = (uint16_t)(nodes_[inserted].flags |
                    ATHENA_DOM_NODE_SELF_CLOSING);
            else
            {
                if (depth == 256u) return ATHENA_STATUS_OUT_OF_MEMORY;
                open[depth] = inserted;
                last[depth] = ATHENA_INVALID_ID16;
                ++depth;
            }
            return ATHENA_STATUS_SUCCESS;
        }

        bool html5_formatting(const html5_token& token) const ATHENA_NOEXCEPT
        {
            static const char* const names[] = {
                "a", "b", "big", "code", "em", "font", "i", "nobr", "s", "small",
                "strike", "strong", "tt", "u"
            };
            for (uint16_t index = 0u; index < sizeof(names) / sizeof(names[0]); ++index)
                if (equal_literal(token.data, token.size, names[index],
                    (uint32_t)strlen(names[index]), true)) return true;
            return false;
        }

        bool html5_formatting_marker(const html5_token& token) const ATHENA_NOEXCEPT
        {
            static const char* const names[] = {
                "applet", "caption", "marquee", "object", "td", "th", "template"
            };
            for (uint16_t index = 0u; index < sizeof(names) / sizeof(names[0]); ++index)
                if (equal_literal(token.data, token.size, names[index],
                    (uint32_t)strlen(names[index]), true)) return true;
            return false;
        }

        bool html5_has_identity(const uint16_t* open, uint16_t depth, uint16_t node) const
            ATHENA_NOEXCEPT
        {
            for (uint16_t level = 1u; level < depth; ++level)
                if (open[level] == node) return true;
            return false;
        }

        bool html5_special_node(const athena_dom_node_t& node) const ATHENA_NOEXCEPT
        {
            static const char* const names[] = {
                "address", "applet", "area", "article", "aside", "base", "basefont",
                "bgsound", "blockquote", "body", "br", "button", "caption", "center",
                "col", "colgroup", "dd", "details", "dir", "div", "dl", "dt", "embed",
                "fieldset", "figcaption", "figure", "footer", "form", "frame", "frameset",
                "h1", "h2", "h3", "h4", "h5", "h6", "head", "header", "hgroup",
                "hr", "html", "iframe", "img", "input", "keygen", "li", "link",
                "listing", "main", "marquee", "menu", "meta", "nav", "noembed", "noframes",
                "noscript", "object", "ol", "p", "param", "plaintext",
                "pre", "script", "section", "select", "source", "style", "summary", "table",
                "tbody", "td", "template", "textarea", "tfoot", "th", "thead", "title",
                "tr", "track", "ul", "wbr", "xmp"
            };
            if ((node.flags & ATHENA_DOM_NODE_KIND_MASK) != ATHENA_DOM_NODE_ELEMENT) return false;
            const athena_interned_string_t& name = strings_[node.name_id];
            for (uint16_t index = 0u; index < sizeof(names) / sizeof(names[0]); ++index)
                if (equal_literal(bytes(name), name.size, names[index],
                    (uint32_t)strlen(names[index]), true)) return true;
            return false;
        }

        athena_status_t html5_clone_detached(const athena_dom_node_t& original,
            uint16_t document_id, uint16_t source_index, uint16_t& clone) ATHENA_NOEXCEPT
        {
            athena_status_t status = push_node(ATHENA_DOM_NODE_ELEMENT,
                document_id, source_index, &clone);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            nodes_[clone].name_id = original.name_id;
            const uint16_t first = attributes_.size();
            nodes_[clone].first_attribute = first;
            for (uint16_t index = original.first_attribute;
                index < original.first_attribute + original.attribute_count; ++index)
            {
                athena_dom_attribute_t copy = attributes_[index];
                copy.node_index = clone;
                status = attributes_.push_back(copy);
                if (status != ATHENA_STATUS_SUCCESS) return status;
            }
            nodes_[clone].attribute_count = original.attribute_count;
            return sort_attributes(first, original.attribute_count);
        }

        static uint16_t html5_reorder_index(uint16_t index, uint16_t first,
            uint16_t count, uint16_t destination) ATHENA_NOEXCEPT
        {
            if (index == ATHENA_INVALID_ID16) return index;
            if (first < destination)
            {
                if (index >= first && index < first + count)
                    return (uint16_t)(destination - count + index - first);
                if (index >= first + count && index < destination)
                    return (uint16_t)(index - count);
            }
            else if (destination < first)
            {
                if (index >= first && index < first + count)
                    return (uint16_t)(destination + index - first);
                if (index >= destination && index < first)
                    return (uint16_t)(index + count);
            }
            return index;
        }

        void html5_reindex_subtrees() ATHENA_NOEXCEPT
        {
            for (uint16_t index = 0u; index < nodes_.size(); ++index)
            {
                if (nodes_[index].next_sibling != ATHENA_INVALID_ID16)
                {
                    nodes_[index].subtree_end = nodes_[index].next_sibling;
                    continue;
                }
                uint16_t parent = nodes_[index].parent;
                while (parent != ATHENA_INVALID_ID16 &&
                    nodes_[parent].next_sibling == ATHENA_INVALID_ID16)
                    parent = nodes_[parent].parent;
                nodes_[index].subtree_end = parent == ATHENA_INVALID_ID16 ? nodes_.size() :
                    nodes_[parent].next_sibling;
            }
        }

        athena_status_t html5_finish_fragment(uint16_t root, uint16_t context) ATHENA_NOEXCEPT
        {
            if (root >= nodes_.size() || context >= nodes_.size() ||
                nodes_[context].parent != root) return ATHENA_STATUS_INVALID_ARGUMENT;
            uint16_t first = nodes_[context].first_child;
            uint16_t last = first;
            if (last != ATHENA_INVALID_ID16)
                while (nodes_[last].next_sibling != ATHENA_INVALID_ID16)
                    last = nodes_[last].next_sibling;
            const uint16_t previous = nodes_[context].previous_sibling;
            const uint16_t following = nodes_[context].next_sibling;
            for (uint16_t child = first; child != ATHENA_INVALID_ID16;
                child = nodes_[child].next_sibling) nodes_[child].parent = root;
            if (previous != ATHENA_INVALID_ID16)
                nodes_[previous].next_sibling = first != ATHENA_INVALID_ID16 ? first : following;
            else nodes_[root].first_child = first != ATHENA_INVALID_ID16 ? first : following;
            if (first != ATHENA_INVALID_ID16)
            {
                nodes_[first].previous_sibling = previous;
                nodes_[last].next_sibling = following;
            }
            if (following != ATHENA_INVALID_ID16)
                nodes_[following].previous_sibling = first != ATHENA_INVALID_ID16 ? last : previous;
            for (uint16_t index = context; index + 1u < nodes_.size(); ++index)
                nodes_[index] = std::move(nodes_[index + 1u]);
            athena_status_t status = nodes_.resize(nodes_.size() - 1u);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            for (uint16_t index = 0u; index < nodes_.size(); ++index)
            {
                athena_dom_node_t& node = nodes_[index];
                if (node.parent != ATHENA_INVALID_ID16 && node.parent > context) --node.parent;
                if (node.first_child != ATHENA_INVALID_ID16 && node.first_child > context)
                    --node.first_child;
                if (node.next_sibling != ATHENA_INVALID_ID16 && node.next_sibling > context)
                    --node.next_sibling;
                if (node.previous_sibling != ATHENA_INVALID_ID16 &&
                    node.previous_sibling > context) --node.previous_sibling;
                if (node.subtree_end != ATHENA_INVALID_ID16 && node.subtree_end > context)
                    --node.subtree_end;
            }
            for (uint16_t index = 0u; index < attributes_.size(); ++index)
            {
                if (attributes_[index].node_index == context)
                    attributes_[index].node_index = ATHENA_INVALID_ID16;
                else if (attributes_[index].node_index != ATHENA_INVALID_ID16 &&
                    attributes_[index].node_index > context) --attributes_[index].node_index;
            }
            html5_reindex_subtrees();
            nodes_[root].subtree_end = nodes_.size();
            return ATHENA_STATUS_SUCCESS;
        }

        uint16_t html5_subtree_end(uint16_t node) const ATHENA_NOEXCEPT
        {
            uint16_t current = node;
            for (uint32_t steps = 0u; steps < nodes_.size(); ++steps)
            {
                if (current >= nodes_.size()) return ATHENA_INVALID_ID16;
                if (nodes_[current].next_sibling != ATHENA_INVALID_ID16)
                    return nodes_[current].next_sibling;
                uint16_t child = nodes_[current].first_child;
                if (child == ATHENA_INVALID_ID16) return (uint16_t)(current + 1u);
                while (nodes_[child].next_sibling != ATHENA_INVALID_ID16)
                    child = nodes_[child].next_sibling;
                current = child;
            }
            return ATHENA_INVALID_ID16;
        }

        athena_status_t html5_move_subtree(uint16_t& node, uint16_t& parent,
            uint16_t previous, uint16_t* open, uint16_t depth, uint16_t* last,
            uint16_t* formatting, uint16_t format_depth) ATHENA_NOEXCEPT
        {
            if (node >= nodes_.size() || parent >= nodes_.size() || node == parent)
            {
                return ATHENA_STATUS_INVALID_ARGUMENT;
            }
            const uint16_t end = html5_subtree_end(node);
            if (end <= node || end > nodes_.size()) return ATHENA_STATUS_INVALID_ARGUMENT;
            const uint16_t count = (uint16_t)(end - node);
            if ((parent >= node && parent < node + count) ||
                (previous >= node && previous < node + count))
            {
                return ATHENA_STATUS_INVALID_ARGUMENT;
            }
            const uint16_t old_parent = nodes_[node].parent;
            const uint16_t old_previous = nodes_[node].previous_sibling;
            const uint16_t old_next = nodes_[node].next_sibling;
            if (old_parent == parent && old_previous == previous) return ATHENA_STATUS_SUCCESS;
            uint16_t old_destination = previous == ATHENA_INVALID_ID16 ?
                nodes_[parent].first_child : nodes_[previous].next_sibling;
            if (old_destination >= node && old_destination < node + count)
                old_destination = (uint16_t)(node + count);
            uint16_t destination = old_destination;
            if (destination == ATHENA_INVALID_ID16)
            {
                destination = html5_append_position(parent);
                if (destination == ATHENA_INVALID_ID16) destination = nodes_.size();
            }
            if (destination == node && old_parent == parent) return ATHENA_STATUS_SUCCESS;
            const uint16_t first = node;
            if (first < destination && destination != first + count)
            {
                for (uint16_t part = 0u; part < count; ++part)
                {
                    athena_dom_node_t value = std::move(nodes_[first]);
                    for (uint16_t index = first; index < destination - 1u; ++index)
                        nodes_[index] = std::move(nodes_[index + 1u]);
                    nodes_[destination - 1u] = std::move(value);
                }
            }
            else if (destination < first)
            {
                for (uint16_t part = 0u; part < count; ++part)
                {
                    athena_dom_node_t value = std::move(nodes_[first + count - 1u]);
                    for (uint16_t index = first + count - 1u; index > destination; --index)
                        nodes_[index] = std::move(nodes_[index - 1u]);
                    nodes_[destination] = std::move(value);
                }
            }
            node = html5_reorder_index(node, first, count, destination);
            const uint16_t new_parent = html5_reorder_index(parent, first, count, destination);
            const uint16_t new_previous = html5_reorder_index(previous, first, count, destination);
            const uint16_t new_next = old_destination == ATHENA_INVALID_ID16 ||
                old_destination == nodes_.size() ? ATHENA_INVALID_ID16 :
                html5_reorder_index(old_destination, first, count, destination);
            const uint16_t new_old_parent = html5_reorder_index(old_parent, first, count, destination);
            const uint16_t new_old_previous = html5_reorder_index(old_previous, first, count, destination);
            const uint16_t new_old_next = html5_reorder_index(old_next, first, count, destination);
            for (uint16_t index = 0u; index < nodes_.size(); ++index)
            {
                athena_dom_node_t& current = nodes_[index];
                current.parent = html5_reorder_index(current.parent, first, count, destination);
                current.first_child = html5_reorder_index(current.first_child, first, count, destination);
                current.next_sibling = html5_reorder_index(current.next_sibling, first, count, destination);
                current.previous_sibling = html5_reorder_index(current.previous_sibling, first, count, destination);
            }
            for (uint16_t index = 0u; index < attributes_.size(); ++index)
                if (attributes_[index].node_index != ATHENA_INVALID_ID16)
                    attributes_[index].node_index = html5_reorder_index(
                        attributes_[index].node_index, first, count, destination);
            for (uint16_t level = 0u; level < depth; ++level)
            {
                open[level] = html5_reorder_index(open[level], first, count, destination);
                last[level] = html5_reorder_index(last[level], first, count, destination);
            }
            for (uint16_t index = 0u; index < format_depth; ++index)
                formatting[index] = html5_reorder_index(formatting[index], first, count, destination);
            cell_marker_table_ = html5_reorder_index(cell_marker_table_, first, count, destination);
            if (new_old_parent != ATHENA_INVALID_ID16)
            {
                if (new_old_previous != ATHENA_INVALID_ID16)
                    nodes_[new_old_previous].next_sibling = new_old_next;
                else nodes_[new_old_parent].first_child = new_old_next;
            }
            if (new_old_next != ATHENA_INVALID_ID16)
                nodes_[new_old_next].previous_sibling = new_old_previous;
            nodes_[node].parent = new_parent;
            nodes_[node].previous_sibling = new_previous;
            nodes_[node].next_sibling = new_next;
            if (new_previous != ATHENA_INVALID_ID16) nodes_[new_previous].next_sibling = node;
            else nodes_[new_parent].first_child = node;
            if (new_next != ATHENA_INVALID_ID16) nodes_[new_next].previous_sibling = node;
            for (uint16_t level = 0u; level < depth; ++level)
            {
                if (open[level] == new_old_parent && last[level] == node)
                    last[level] = new_old_next;
                if (open[level] == new_parent && new_next == ATHENA_INVALID_ID16)
                    last[level] = node;
            }
            html5_reindex_subtrees();
            parent = new_parent;
            return ATHENA_STATUS_SUCCESS;
        }

        uint16_t html5_active_find(const uint16_t* formatting, uint16_t format_depth,
            uint16_t node) const ATHENA_NOEXCEPT
        {
            for (uint16_t index = format_depth; index != 0u; --index)
            {
                if (formatting[index - 1u] == ATHENA_INVALID_ID16) break;
                if (formatting[index - 1u] == node) return (uint16_t)(index - 1u);
            }
            return ATHENA_INVALID_ID16;
        }

        static void html5_active_remove(uint16_t* formatting, uint16_t& format_depth,
            uint16_t index) ATHENA_NOEXCEPT
        {
            for (uint16_t part = index; part + 1u < format_depth; ++part)
                formatting[part] = formatting[part + 1u];
            if (format_depth != 0u) --format_depth;
        }

        athena_status_t html5_active_push(uint16_t* formatting, uint16_t& format_depth,
            uint16_t node) ATHENA_NOEXCEPT
        {
            uint16_t matches = 0u;
            uint16_t earliest = ATHENA_INVALID_ID16;
            uint16_t first = 0u;
            for (uint16_t index = 0u; index < format_depth; ++index)
                if (formatting[index] == ATHENA_INVALID_ID16) first = (uint16_t)(index + 1u);
            for (uint16_t index = first; index < format_depth; ++index)
            {
                const athena_dom_node_t& candidate = nodes_[formatting[index]];
                if (candidate.name_id != nodes_[node].name_id ||
                    candidate.attribute_count != nodes_[node].attribute_count) continue;
                bool equal = true;
                for (uint16_t attribute = 0u; attribute < candidate.attribute_count; ++attribute)
                {
                    const athena_dom_attribute_t& left = attributes_[candidate.first_attribute + attribute];
                    const athena_dom_attribute_t& right = attributes_[nodes_[node].first_attribute + attribute];
                    if (left.name_id != right.name_id || left.value_id != right.value_id)
                    {
                        equal = false;
                        break;
                    }
                }
                if (!equal) continue;
                if (earliest == ATHENA_INVALID_ID16) earliest = index;
                ++matches;
            }
            if (matches >= 3u) html5_active_remove(formatting, format_depth, earliest);
            if (format_depth == 32u) return ATHENA_STATUS_OUT_OF_MEMORY;
            formatting[format_depth++] = node;
            return ATHENA_STATUS_SUCCESS;
        }

        static void html5_active_clear_marker(uint16_t* formatting, uint16_t& format_depth)
            ATHENA_NOEXCEPT
        {
            for (uint16_t index = format_depth; index != 0u; --index)
                if (formatting[index - 1u] == ATHENA_INVALID_ID16)
                {
                    format_depth = (uint16_t)(index - 1u);
                    return;
                }
        }

        static void html5_open_remove(uint16_t* open, uint16_t* last,
            uint16_t& depth, uint16_t index) ATHENA_NOEXCEPT
        {
            for (uint16_t level = index; level + 1u < depth; ++level)
            {
                open[level] = open[level + 1u];
                last[level] = last[level + 1u];
            }
            if (depth != 0u) --depth;
        }

        void html5_open_insert(uint16_t* open, uint16_t* last,
            uint16_t& depth, uint16_t index, uint16_t node) ATHENA_NOEXCEPT
        {
            for (uint16_t level = depth; level > index; --level)
            {
                open[level] = open[level - 1u];
                last[level] = last[level - 1u];
            }
            open[index] = node;
            last[index] = nodes_[node].first_child;
            if (last[index] != ATHENA_INVALID_ID16)
                while (nodes_[last[index]].next_sibling != ATHENA_INVALID_ID16)
                    last[index] = nodes_[last[index]].next_sibling;
            ++depth;
        }

        bool html5_scope_boundary(const athena_dom_node_t& node, uint8_t mode) const
            ATHENA_NOEXCEPT
        {
            static const char* const names[] = {
                "applet", "caption", "html", "table", "td", "th", "marquee", "object",
                "template", "button", "ol", "ul"
            };
            for (uint16_t index = 0u; index < sizeof(names) / sizeof(names[0]); ++index)
            {
                if (index == 9u && mode != 1u) continue;
                if (index >= 10u && mode != 2u) continue;
                if (html5_named(node, names[index], (uint32_t)strlen(names[index]))) return true;
            }
            return false;
        }

        bool html5_in_scope(const uint16_t* open, uint16_t depth, uint16_t node,
            uint8_t mode = 0u) const ATHENA_NOEXCEPT
        {
            for (uint16_t level = depth; level > 1u; --level)
            {
                const uint16_t current = open[level - 1u];
                if (current == node) return true;
                if (html5_scope_boundary(nodes_[current], mode)) return false;
            }
            return false;
        }

        bool html5_close_scoped(const char* name, uint16_t* open, uint16_t& depth,
            uint8_t mode = 0u) ATHENA_NOEXCEPT
        {
            for (uint16_t level = depth; level > 1u; --level)
            {
                const uint16_t node = open[level - 1u];
                if (html5_named(nodes_[node], name, (uint32_t)strlen(name)))
                {
                    while (depth >= level) html5_close(open, depth);
                    return true;
                }
                if (html5_scope_boundary(nodes_[node], mode)) return false;
            }
            return false;
        }

        athena_status_t html5_adopt(const html5_token& token, uint16_t* formatting,
            uint16_t& format_depth, uint16_t* open, uint16_t* last, uint16_t& depth,
            uint16_t document_id, uint16_t source_index) ATHENA_NOEXCEPT
        {
            for (uint8_t outer = 0u; outer < 8u; ++outer)
            {
                uint16_t found = format_depth;
                while (found != 0u && formatting[found - 1u] != ATHENA_INVALID_ID16 &&
                    !html5_named(nodes_[formatting[found - 1u]],
                        (const char*)token.data, token.size)) --found;
                if (found == 0u || formatting[found - 1u] == ATHENA_INVALID_ID16)
                {
                    for (uint16_t level = depth; level > 1u; --level)
                    {
                        const uint16_t node = open[level - 1u];
                        if (html5_named(nodes_[node], (const char*)token.data, token.size))
                        {
                            while (depth >= level) html5_close(open, depth);
                            break;
                        }
                        if (html5_special_node(nodes_[node])) break;
                    }
                    return ATHENA_STATUS_SUCCESS;
                }
                --found;
                uint16_t format_node = formatting[found];
                uint16_t format_level = depth;
                while (format_level > 1u && open[format_level - 1u] != format_node)
                    --format_level;
                if (open[format_level - 1u] != format_node)
                {
                    html5_active_remove(formatting, format_depth, found);
                    return ATHENA_STATUS_SUCCESS;
                }
                if (!html5_in_scope(open, depth, format_node)) return ATHENA_STATUS_SUCCESS;
                if (open[depth - 1u] == format_node)
                {
                    html5_close(open, depth);
                    html5_active_remove(formatting, format_depth, found);
                    return ATHENA_STATUS_SUCCESS;
                }
                uint16_t furthest_level = format_level;
                while (furthest_level < depth &&
                    !html5_special_node(nodes_[open[furthest_level]])) ++furthest_level;
                if (furthest_level == depth)
                {
                    while (depth >= format_level) html5_close(open, depth);
                    html5_active_remove(formatting, format_depth, found);
                    return ATHENA_STATUS_SUCCESS;
                }
                uint16_t common = open[format_level - 2u];
                uint16_t bookmark = found;
                uint16_t furthest_block = open[furthest_level];
                uint16_t last_node = furthest_block;
                uint16_t node_level = furthest_level;
                uint16_t inner = 0u;
                bool bookmark_moved = false;
                while (node_level > format_level)
                {
                    --node_level;
                    uint16_t node = open[node_level];
                    if (node == format_node) break;
                    ++inner;
                    uint16_t active = html5_active_find(formatting, format_depth, node);
                    if (inner > 3u && active != ATHENA_INVALID_ID16)
                    {
                        html5_active_remove(formatting, format_depth, active);
                        active = ATHENA_INVALID_ID16;
                    }
                    if (active == ATHENA_INVALID_ID16)
                    {
                        html5_open_remove(open, last, depth, node_level);
                        if (node_level < furthest_level) --furthest_level;
                        continue;
                    }
                    uint16_t clone = 0u;
                    athena_status_t status = html5_clone_detached(nodes_[node],
                        document_id, source_index, clone);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                    open[node_level] = clone;
                    formatting[active] = clone;
                    if (!bookmark_moved)
                    {
                        bookmark = (uint16_t)(active + 1u);
                        bookmark_moved = true;
                    }
                    status = html5_move_subtree(last_node, clone, ATHENA_INVALID_ID16,
                        open, depth, last, formatting, format_depth);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                    furthest_block = open[furthest_level];
                    last_node = clone;
                }
                common = open[format_level - 2u];
                uint16_t common_previous = nodes_[common].first_child;
                while (common_previous != ATHENA_INVALID_ID16 &&
                    nodes_[common_previous].next_sibling != ATHENA_INVALID_ID16)
                    common_previous = nodes_[common_previous].next_sibling;
                uint16_t destination_parent = common;
                uint16_t destination_previous = common_previous;
                if (html5_named(nodes_[common], "table", 5u) ||
                    html5_named(nodes_[common], "tbody", 5u) ||
                    html5_named(nodes_[common], "tfoot", 5u) ||
                    html5_named(nodes_[common], "thead", 5u) ||
                    html5_named(nodes_[common], "tr", 2u))
                {
                    destination_parent = nodes_[common].parent;
                    destination_previous = nodes_[common].previous_sibling;
                }
                athena_status_t status = ATHENA_STATUS_SUCCESS;
                if (destination_previous != last_node)
                {
                    status = html5_move_subtree(last_node, destination_parent, destination_previous,
                        open, depth, last, formatting, format_depth);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
                furthest_block = open[furthest_level];
                format_node = open[format_level - 1u];
                uint16_t new_element = 0u;
                status = html5_clone_detached(nodes_[format_node], document_id,
                    source_index, new_element);
                if (status != ATHENA_STATUS_SUCCESS) return status;
                uint16_t previous = ATHENA_INVALID_ID16;
                for (;;)
                {
                    furthest_block = open[furthest_level];
                    const uint16_t child = nodes_[furthest_block].first_child;
                    if (child == ATHENA_INVALID_ID16) break;
                    uint16_t moved = child;
                    status = html5_move_subtree(moved, new_element, previous,
                        open, depth, last, formatting, format_depth);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                    previous = moved;
                }
                furthest_block = open[furthest_level];
                status = html5_move_subtree(new_element, furthest_block, ATHENA_INVALID_ID16,
                    open, depth, last, formatting, format_depth);
                if (status != ATHENA_STATUS_SUCCESS) return status;
                furthest_block = open[furthest_level];
                format_node = open[format_level - 1u];
                uint16_t level = depth;
                while (level > 1u && open[level - 1u] != format_node) --level;
                if (open[level - 1u] == format_node)
                    html5_open_remove(open, last, depth, (uint16_t)(level - 1u));
                level = depth;
                while (level > 1u && open[level - 1u] != furthest_block) --level;
                if (depth == 256u) return ATHENA_STATUS_OUT_OF_MEMORY;
                if (open[level - 1u] == furthest_block)
                    html5_open_insert(open, last, depth, level, new_element);
                const uint16_t active = html5_active_find(formatting, format_depth, format_node);
                if (active != ATHENA_INVALID_ID16)
                    html5_active_remove(formatting, format_depth, active);
                if (format_depth == 32u) return ATHENA_STATUS_OUT_OF_MEMORY;
                if (bookmark > format_depth) bookmark = format_depth;
                for (uint16_t index = format_depth; index > bookmark; --index)
                    formatting[index] = formatting[index - 1u];
                formatting[bookmark] = new_element;
                ++format_depth;
            }
            return ATHENA_STATUS_SUCCESS;
        }

        athena_status_t html5_reconstruct(uint16_t* formatting, uint16_t format_depth,
            uint16_t* open, uint16_t* last, uint16_t& depth,
            uint16_t document_id, uint16_t source_index, uint16_t table = 0u) ATHENA_NOEXCEPT
        {
            if (format_depth == 0u || formatting[format_depth - 1u] == ATHENA_INVALID_ID16 ||
                html5_has_identity(open, depth, formatting[format_depth - 1u]))
                return ATHENA_STATUS_SUCCESS;
            uint16_t first = (uint16_t)(format_depth - 1u);
            while (first != 0u && formatting[first - 1u] != ATHENA_INVALID_ID16 &&
                !html5_has_identity(open, depth, formatting[first - 1u])) --first;
            for (uint16_t index = first; index < format_depth; ++index)
            {
                if (formatting[index] == ATHENA_INVALID_ID16 ||
                    html5_has_identity(open, depth, formatting[index])) continue;
                const athena_dom_node_t original = nodes_[formatting[index]];
                const uint16_t first_attribute = attributes_.size();
                athena_status_t status = ATHENA_STATUS_SUCCESS;
                for (uint16_t attribute = original.first_attribute;
                    attribute < original.first_attribute + original.attribute_count; ++attribute)
                {
                    athena_dom_attribute_t copy = attributes_[attribute];
                    status = attributes_.push_back(copy);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
                html5_token clone_token;
                clone_token.kind = html5_token_start;
                clone_token.data = bytes(strings_[original.name_id]);
                clone_token.size = strings_[original.name_id].size;
                clone_token.first_attribute = first_attribute;
                clone_token.attribute_count = original.attribute_count;
                status = html5_push_body_token(clone_token, document_id, source_index,
                    open, last, depth, table, formatting, format_depth);
                if (status != ATHENA_STATUS_SUCCESS) return status;
                formatting[index] = open[depth - 1u];
            }
            return ATHENA_STATUS_SUCCESS;
        }

        static uint16_t html5_erased_index(uint16_t index, uint16_t first,
            uint16_t count) ATHENA_NOEXCEPT
        {
            if (index == ATHENA_INVALID_ID16 || count == 0u || index < first) return index;
            if (index < first + count) return ATHENA_INVALID_ID16;
            return (uint16_t)(index - count);
        }

        athena_status_t html5_replace_body_frameset(const html5_token& token,
            uint16_t* open, uint16_t* last, uint16_t& depth,
            uint16_t* formatting, uint16_t& format_depth) ATHENA_NOEXCEPT
        {
            if (depth < 3u || !html5_named(nodes_[open[2]], "body", 4u))
                return ATHENA_STATUS_INVALID_ARGUMENT;
            const uint16_t body = open[2];
            const uint16_t end = html5_subtree_end(body);
            if (end <= body || end > nodes_.size()) return ATHENA_STATUS_INVALID_ARGUMENT;
            uint16_t name_id = 0u;
            athena_status_t status = intern((const uint8_t*)"frameset", 8u, true, &name_id);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            const uint16_t first = (uint16_t)(body + 1u);
            const uint16_t count = (uint16_t)(end - first);
            const uint16_t old_size = nodes_.size();
            for (uint16_t index = first; index + count < old_size; ++index)
                nodes_[index] = std::move(nodes_[index + count]);
            status = nodes_.resize((uint16_t)(old_size - count));
            if (status != ATHENA_STATUS_SUCCESS) return status;
            for (uint16_t index = 0u; index < nodes_.size(); ++index)
            {
                athena_dom_node_t& node = nodes_[index];
                node.parent = html5_erased_index(node.parent, first, count);
                node.first_child = html5_erased_index(node.first_child, first, count);
                node.next_sibling = html5_erased_index(node.next_sibling, first, count);
                node.previous_sibling = html5_erased_index(node.previous_sibling, first, count);
            }
            for (uint16_t index = 0u; index < attributes_.size(); ++index)
                attributes_[index].node_index = html5_erased_index(
                    attributes_[index].node_index, first, count);
            uint16_t output = 0u;
            for (uint16_t index = 0u; index < format_depth; ++index)
            {
                const uint16_t mapped = html5_erased_index(formatting[index], first, count);
                if (formatting[index] != ATHENA_INVALID_ID16 && mapped == ATHENA_INVALID_ID16) continue;
                formatting[output++] = mapped;
            }
            format_depth = output;
            cell_marker_table_ = html5_erased_index(cell_marker_table_, first, count);
            if (cell_marker_table_ == ATHENA_INVALID_ID16) cell_marker_table_ = 0u;
            fostered_anchor_ = false;
            athena_dom_node_t& frameset = nodes_[body];
            frameset.name_id = name_id;
            frameset.first_attribute = token.first_attribute;
            frameset.attribute_count = token.attribute_count;
            frameset.first_child = ATHENA_INVALID_ID16;
            frameset.flags = (uint16_t)(frameset.flags & ~ATHENA_DOM_NODE_SELF_CLOSING);
            for (uint16_t index = token.first_attribute;
                index < token.first_attribute + token.attribute_count; ++index)
                attributes_[index].node_index = body;
            depth = 3u;
            open[2] = body;
            last[2] = ATHENA_INVALID_ID16;
            html5_reindex_subtrees();
            return sort_attributes(frameset.first_attribute, frameset.attribute_count);
        }

        void html5_close_open_formatting(uint16_t* formatting, uint16_t format_depth,
            uint16_t* open, uint16_t& depth) ATHENA_NOEXCEPT
        {
            for (uint16_t index = format_depth; index != 0u; --index)
            {
                const athena_dom_node_t& node = nodes_[formatting[index - 1u]];
                if (!html5_has_identity(open, depth, formatting[index - 1u])) continue;
                const athena_interned_string_t& name = strings_[node.name_id];
                char buffer[16];
                if (name.size >= sizeof(buffer)) continue;
                for (uint16_t part = 0u; part < name.size; ++part)
                    buffer[part] = (char)bytes(name)[part];
                buffer[name.size] = '\0';
                (void)html5_close_to(buffer, open, depth);
            }
        }

        uint16_t html5_table_context(uint16_t* open, uint16_t depth) const ATHENA_NOEXCEPT
        {
            if (depth > 1u && html5_named(nodes_[open[depth - 1u]], "caption", 7u)) return 0u;
            uint16_t level = depth;
            while (level > 1u)
            {
                --level;
                if (html5_named(nodes_[open[level]], "td", 2u) ||
                    html5_named(nodes_[open[level]], "th", 2u)) return 0u;
                if (html5_named(nodes_[open[level]], "table", 5u)) return open[level];
            }
            return 0u;
        }

        void html5_clear_table(uint16_t* open, uint16_t& depth) ATHENA_NOEXCEPT
        {
            while (depth > 1u)
            {
                const athena_dom_node_t& current = nodes_[open[depth - 1u]];
                if (html5_named(current, "table", 5u) ||
                    html5_named(current, "tbody", 5u) ||
                    html5_named(current, "thead", 5u) ||
                    html5_named(current, "tfoot", 5u) ||
                    html5_named(current, "tr", 2u)) break;
                html5_close(open, depth);
            }
        }

        bool html5_table_related(const html5_token& token) const ATHENA_NOEXCEPT
        {
            static const char* const names[] = {
                "table", "caption", "col", "colgroup", "tbody", "thead", "tfoot",
                "tr", "td", "th", "script", "style", "template", "form"
            };
            for (uint16_t index = 0u; index < sizeof(names) / sizeof(names[0]); ++index)
                if (equal_literal(token.data, token.size, names[index],
                    (uint32_t)strlen(names[index]), true)) return true;
            return false;
        }

        bool html5_head_element(const html5_token& token) const ATHENA_NOEXCEPT
        {
            static const char* const names[] = {
                "base", "basefont", "bgsound", "link", "meta", "title", "style",
                "script", "noscript", "template", "noframes"
            };
            for (uint16_t index = 0u; index < sizeof(names) / sizeof(names[0]); ++index)
                if (equal_literal(token.data, token.size, names[index],
                    (uint32_t)strlen(names[index]), true)) return true;
            return false;
        }

        bool html5_hidden_input(const html5_token& token) const ATHENA_NOEXCEPT
        {
            if (token.kind != html5_token_start ||
                !equal_literal(token.data, token.size, "input", 5u, true)) return false;
            for (uint16_t index = token.first_attribute;
                index < token.first_attribute + token.attribute_count; ++index)
            {
                const athena_dom_attribute_t& attribute = attributes_[index];
                const athena_interned_string_t& name = strings_[attribute.name_id];
                const athena_interned_string_t& value = strings_[attribute.value_id];
                if (equal_literal(bytes(name), name.size, "type", 4u, true) &&
                    equal_literal(bytes(value), value.size, "hidden", 6u, true)) return true;
            }
            return false;
        }

        bool html5_frameset_not_ok_start(const html5_token& token) const ATHENA_NOEXCEPT
        {
            static const char* const names[] = {
                "pre", "listing", "li", "dd", "dt", "button", "applet", "marquee",
                "object", "table", "area", "br", "embed", "img", "input", "keygen",
                "wbr", "hr", "textarea", "xmp", "iframe", "select"
            };
            if (html5_hidden_input(token)) return false;
            for (uint16_t index = 0u; index < sizeof(names) / sizeof(names[0]); ++index)
                if (equal_literal(token.data, token.size, names[index],
                    (uint32_t)strlen(names[index]), true)) return true;
            return false;
        }

        bool html5_implied_end_node(const athena_dom_node_t& node) const ATHENA_NOEXCEPT
        {
            static const char* const names[] = {
                "dd", "dt", "li", "optgroup", "option", "p", "rb", "rp", "rt", "rtc"
            };
            for (uint16_t index = 0u; index < sizeof(names) / sizeof(names[0]); ++index)
                if (html5_named(node, names[index], (uint32_t)strlen(names[index]))) return true;
            return false;
        }

        bool html5_block(const html5_token& token) const ATHENA_NOEXCEPT
        {
            static const char* const names[] = {
                "address", "article", "aside", "blockquote", "center", "details", "dialog",
                "dir", "div", "dl", "fieldset", "figcaption", "figure", "footer", "header",
                "hgroup", "main", "menu", "nav", "ol", "p", "section", "summary", "ul",
                "pre", "listing", "xmp", "plaintext", "form", "table", "hr",
                "h1", "h2", "h3", "h4", "h5", "h6"
            };
            for (uint16_t index = 0u; index < sizeof(names) / sizeof(names[0]); ++index)
                if (equal_literal(token.data, token.size, names[index],
                    (uint32_t)strlen(names[index]), true)) return true;
            return false;
        }

        void html5_document_parent(bool after_body, bool after_html, bool fragment_html,
            uint16_t fragment_node, uint16_t root, uint16_t* open, uint16_t* last,
            uint16_t depth, uint16_t& parent, uint16_t*& sibling) ATHENA_NOEXCEPT
        {
            parent = open[depth - 1u];
            sibling = &last[depth - 1u];
            if (after_html && fragment_node == ATHENA_INVALID_ID16)
            {
                parent = root;
                sibling = &last[0];
            }
            else if (after_body && fragment_node == ATHENA_INVALID_ID16)
            {
                parent = open[1];
                sibling = &last[1];
            }
            else if (after_body && fragment_html)
            {
                parent = root;
                sibling = &last[0];
            }
        }

        athena_status_t parse_html5(const source_file& source, uint16_t document_id,
            uint16_t source_index, const char* fragment_context = 0) ATHENA_NOEXCEPT
        {
#if !ATHENA_HTML50_ENABLED
            (void)source;
            (void)document_id;
            (void)source_index;
            (void)fragment_context;
            return ATHENA_STATUS_NOT_COMPILED;
#else
            if ((source.bytes == 0 && source.byte_size != 0u) ||
                !athena_text_view_is_valid_utf8(athena_text_view_make(
                    (const char*)source.bytes, source.byte_size))) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            for (uint32_t index = 0u; index < source.byte_size; ++index)
                if (source.bytes[index] == 0u) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            uint16_t root = 0u;
            athena_status_t status = push_node(ATHENA_DOM_NODE_DOCUMENT,
                document_id, source_index, &root);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            uint16_t open[256];
            uint16_t last[256];
            uint16_t formatting[32];
            uint16_t format_depth = 0u;
            cell_marker_table_ = 0u;
            fostered_anchor_ = false;
            uint16_t depth = 1u;
            open[0] = root;
            last[0] = ATHENA_INVALID_ID16;
            uint16_t fragment_node = ATHENA_INVALID_ID16;
            bool fragment_html = false;
            bool fragment_frameset = false;
            bool fragment_select = false;
            bool fragment_caption = false;
            bool fragment_colgroup = false;
            bool fragment_tbody = false;
            bool fragment_row = false;
            bool fragment_cell = false;
            if (fragment_context != 0 && *fragment_context != '\0')
            {
                status = push_child(root, ATHENA_DOM_NODE_ELEMENT, document_id,
                    source_index, &last[0], &fragment_node);
                if (status != ATHENA_STATUS_SUCCESS) return status;
                status = intern((const uint8_t*)fragment_context,
                    (uint32_t)strlen(fragment_context), true, &nodes_[fragment_node].name_id);
                if (status != ATHENA_STATUS_SUCCESS) return status;
                open[1] = fragment_node;
                last[1] = ATHENA_INVALID_ID16;
                depth = 2u;
                fragment_html = strcmp(fragment_context, "html") == 0;
                fragment_select = strcmp(fragment_context, "select") == 0;
                fragment_caption = strcmp(fragment_context, "caption") == 0;
                fragment_colgroup = strcmp(fragment_context, "colgroup") == 0;
                fragment_tbody = strcmp(fragment_context, "tbody") == 0 ||
                    strcmp(fragment_context, "thead") == 0 || strcmp(fragment_context, "tfoot") == 0;
                fragment_row = strcmp(fragment_context, "tr") == 0;
                fragment_cell = strcmp(fragment_context, "td") == 0 ||
                    strcmp(fragment_context, "th") == 0;
            }
            uint32_t cursor = 0u;
            const uint8_t* raw_name = 0;
            uint8_t raw_storage[16];
            uint32_t raw_size = 0u;
            uint8_t raw_kind = 0u;
            if (fragment_node != ATHENA_INVALID_ID16)
                raw_kind = html5_raw((const uint8_t*)fragment_context,
                    (uint32_t)strlen(fragment_context));
            bool body_started = fragment_node != ATHENA_INVALID_ID16 && !fragment_html;
            bool form_active = false;
            bool frameset_ok = true;
            bool body_required = false;
            bool after_body = false;
            bool after_html = false;
            bool document_frameset = false;
            bool doctype_seen = false;
            bool after_head_metadata = false;
            html5_token deferred;
            bool deferred_void = false;
            for (;;)
            {
                html5_token token;
                status = html5_next(source, cursor, raw_name, raw_size, raw_kind, token);
                if (status != ATHENA_STATUS_SUCCESS) return status;
                if (deferred_void)
                {
                    if (token.kind == html5_token_start &&
                        equal_literal(token.data, token.size, "frameset", 8u, true))
                    {
                        (void)attributes_.resize(token.first_attribute);
                        deferred_void = false;
                    }
                    else
                    {
                        status = html5_ensure_body(document_id, source_index, open, last, depth);
                        if (status == ATHENA_STATUS_SUCCESS)
                            status = html5_push_body_token(deferred, document_id, source_index,
                                open, last, depth, 0u, formatting, format_depth);
                        if (status != ATHENA_STATUS_SUCCESS) return status;
                        body_started = true;
                        body_required = false;
                        deferred_void = false;
                    }
                }
                if (token.kind == html5_token_eof) break;
                if (token.kind == html5_token_comment)
                {
                    if (!html5_comments_) continue;
                    if (fragment_node == ATHENA_INVALID_ID16 && after_html && !body_started)
                    {
                        status = html5_ensure_head(document_id, source_index, open, last, depth);
                        if (status == ATHENA_STATUS_SUCCESS)
                            status = html5_ensure_body(document_id, source_index, open, last, depth);
                        if (status != ATHENA_STATUS_SUCCESS) return status;
                        body_started = true;
                        body_required = false;
                    }
                    if (fragment_html && nodes_[fragment_node].first_child == ATHENA_INVALID_ID16)
                    {
                        if (after_body)
                        {
                            open[1] = fragment_node;
                            last[1] = ATHENA_INVALID_ID16;
                            depth = 2u;
                        }
                        status = html5_ensure_head(document_id, source_index, open, last, depth);
                        if (status == ATHENA_STATUS_SUCCESS)
                            status = html5_ensure_body(document_id, source_index, open, last, depth);
                        if (status != ATHENA_STATUS_SUCCESS) return status;
                        if (after_body) html5_close(open, depth);
                    }
                    uint16_t text_id = ATHENA_INVALID_ID16;
                    status = intern(token.data, token.size, false, &text_id);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                    uint16_t node = 0u;
                    uint16_t parent = ATHENA_INVALID_ID16;
                    uint16_t* sibling = 0;
                    html5_document_parent(after_body, after_html, fragment_html, fragment_node,
                        root, open, last, depth, parent, sibling);
                    status = push_child(parent, ATHENA_DOM_NODE_TEXT, document_id,
                        source_index, sibling, &node);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                    nodes_[node].name_id = ATHENA_INVALID_ID16;
                    nodes_[node].text_id = text_id;
                    nodes_[node].flags = (uint16_t)(nodes_[node].flags | ATHENA_DOM_NODE_COMMENT);
                    nodes_[node].subtree_end = (uint16_t)(node + 1u);
                    continue;
                }
                if (token.kind == html5_token_doctype)
                {
                    if (body_started || doctype_seen) continue;
                    doctype_seen = true;
                    if (!html5_document_nodes_) continue;
                    uint32_t begin = 0u;
                    while (begin < token.size && html5_space(token.data[begin])) ++begin;
                    uint32_t end = begin;
                    while (end < token.size && !html5_space(token.data[end])) ++end;
                    uint32_t trailing = end;
                    while (trailing < token.size && html5_space(token.data[trailing])) ++trailing;
                    html5_doctype_info info;
                    html5_doctype_read(token, info);
                    if (end != begin && trailing != token.size && !info.correct &&
                        token.data[begin] != (uint8_t)'<') return ATHENA_STATUS_UNSUPPORTED_FEATURE;
                    uint16_t parent = ATHENA_INVALID_ID16;
                    uint16_t* sibling = 0;
                    html5_document_parent(after_body, after_html, fragment_html, fragment_node,
                        root, open, last, depth, parent, sibling);
                    uint16_t node = 0u;
                    status = push_child(parent, ATHENA_DOM_NODE_TEXT, document_id,
                        source_index, sibling, &node);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                    status = intern(token.data + begin, end - begin, true, &nodes_[node].name_id);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                    nodes_[node].text_id = ATHENA_INVALID_ID16;
                    nodes_[node].flags = (uint16_t)(nodes_[node].flags | ATHENA_DOM_NODE_DOCTYPE);
                    nodes_[node].subtree_end = (uint16_t)(node + 1u);
                    if (info.correct && (info.public_id != 0 || info.system_id != 0))
                    {
                        athena_dom_doctype_t record;
                        record.node_index = node;
                        record.reserved = 0u;
                        status = intern(info.public_id != 0 ? info.public_id : (const uint8_t*)"",
                            info.public_size, false, &record.public_id);
                        if (status == ATHENA_STATUS_SUCCESS)
                            status = intern(info.system_id != 0 ? info.system_id : (const uint8_t*)"",
                                info.system_size, false, &record.system_id);
                        if (status == ATHENA_STATUS_SUCCESS) status = doctypes_.push_back(record);
                        if (status != ATHENA_STATUS_SUCCESS) return status;
                    }
                    continue;
                }
                if (token.kind == html5_token_processing)
                {
                    if (!html5_document_nodes_ || token.size == 0u) continue;
                    uint32_t target_size = 0u;
                    while (target_size < token.size && !html5_space(token.data[target_size]))
                        ++target_size;
                    if (target_size == 0u) continue;
                    uint16_t parent = ATHENA_INVALID_ID16;
                    uint16_t* sibling = 0;
                    html5_document_parent(after_body, after_html, fragment_html, fragment_node,
                        root, open, last, depth, parent, sibling);
                    uint16_t node = 0u;
                    status = push_child(parent, ATHENA_DOM_NODE_TEXT, document_id,
                        source_index, sibling, &node);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                    if (html5_alpha(token.data[0]))
                    {
                        status = intern(token.data, target_size, false, &nodes_[node].name_id);
                        if (status != ATHENA_STATUS_SUCCESS) return status;
                        uint32_t begin = target_size;
                        while (begin < token.size && html5_space(token.data[begin])) ++begin;
                        status = intern(token.data + begin, token.size - begin, false,
                            &nodes_[node].text_id);
                        if (status != ATHENA_STATUS_SUCCESS) return status;
                        nodes_[node].flags = (uint16_t)(nodes_[node].flags | ATHENA_DOM_NODE_PI);
                    }
                    else
                    {
                        if (!html5_comments_) return ATHENA_STATUS_UNSUPPORTED_FEATURE;
                        (void)encoding_scratch_.resize(0u);
                        status = encoding_scratch_.push_back((uint8_t)'?');
                        for (uint32_t index = 0u; status == ATHENA_STATUS_SUCCESS && index < token.size;
                            ++index) status = encoding_scratch_.push_back(token.data[index]);
                        if (status != ATHENA_STATUS_SUCCESS) return status;
                        nodes_[node].name_id = ATHENA_INVALID_ID16;
                        status = intern(encoding_scratch_.data(), encoding_scratch_.size(), false,
                            &nodes_[node].text_id);
                        if (status != ATHENA_STATUS_SUCCESS) return status;
                        nodes_[node].flags = (uint16_t)(nodes_[node].flags | ATHENA_DOM_NODE_COMMENT);
                    }
                    nodes_[node].subtree_end = (uint16_t)(node + 1u);
                    continue;
                }
                if (token.kind == html5_token_ignored) continue;
                if (document_frameset && raw_kind == 0u && fragment_node == ATHENA_INVALID_ID16 &&
                    token.kind == html5_token_text)
                {
                    if (depth == 1u)
                    {
                        status = html5_ensure_html(document_id, source_index, open, last, depth);
                        if (status != ATHENA_STATUS_SUCCESS) return status;
                    }
                    uint32_t index = 0u;
                    while (index < token.size)
                    {
                        while (index < token.size && !html5_space(token.data[index])) ++index;
                        const uint32_t begin = index;
                        while (index < token.size && html5_space(token.data[index])) ++index;
                        if (begin == index) continue;
                        status = html5_text(token.data + begin, index - begin, false,
                            open, last, depth, document_id, source_index);
                        if (status != ATHENA_STATUS_SUCCESS) return status;
                    }
                    continue;
                }
                if ((after_body || after_html) && !document_frameset &&
                    fragment_node == ATHENA_INVALID_ID16 && token.kind != html5_token_comment &&
                    !(token.kind == html5_token_start &&
                        equal_literal(token.data, token.size, "frameset", 8u, true)))
                {
                    status = html5_restore_body(document_id, source_index, open, last, depth);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                    after_body = false;
                    after_html = false;
                    body_started = true;
                }
                if (token.kind == html5_token_start && fragment_node == ATHENA_INVALID_ID16 &&
                    equal_literal(token.data, token.size, "input", 5u, true))
                    (void)html5_close_to("select", open, depth);
                uint16_t parsed_table = html5_table_context(open, depth);
                bool actual_table = false;
                uint16_t actual_table_node = 0u;
                for (uint16_t level = 1u; level < depth; ++level)
                    if (html5_named(nodes_[open[level]], "table", 5u))
                    {
                        actual_table = true;
                        actual_table_node = open[level];
                    }
                if (fragment_node != ATHENA_INVALID_ID16)
                {
                    if (token.kind == html5_token_end && equal_literal(token.data, token.size,
                        fragment_context, (uint32_t)strlen(fragment_context), true))
                    {
                        if (fragment_html) after_body = true;
                        continue;
                    }
                    if (!fragment_html && token.kind == html5_token_start &&
                        (equal_literal(token.data, token.size, "html", 4u, true) ||
                            equal_literal(token.data, token.size, "head", 4u, true) ||
                            equal_literal(token.data, token.size, "body", 4u, true) ||
                            equal_literal(token.data, token.size, "frameset", 8u, true))) continue;
                    if (strcmp(fragment_context, "table") == 0 &&
                        token.kind == html5_token_start &&
                        equal_literal(token.data, token.size, "table", 5u, true)) continue;
                    if (fragment_select && token.kind == html5_token_start &&
                        equal_literal(token.data, token.size, "input", 5u, true)) continue;
                    if (fragment_frameset && token.kind == html5_token_start &&
                        !equal_literal(token.data, token.size, "frame", 5u, true)) continue;
                    if (fragment_frameset && token.kind == html5_token_text && raw_kind == 0u)
                    {
                        bool only_space = true;
                        for (uint32_t index = 0u; index < token.size; ++index)
                            if (!html5_space(token.data[index]))
                            {
                                only_space = false;
                                break;
                            }
                        if (!only_space) continue;
                    }
                    if (fragment_colgroup && token.kind == html5_token_text && raw_kind == 0u)
                    {
                        bool only_space = true;
                        for (uint32_t index = 0u; index < token.size; ++index)
                            if (!html5_space(token.data[index]))
                            {
                                only_space = false;
                                break;
                            }
                        if (!only_space) continue;
                    }
                    bool ignore = false;
                    if (fragment_caption && token.kind == html5_token_start)
                    {
                        static const char* const names[] = {
                            "caption", "col", "colgroup", "tbody", "tfoot", "thead",
                            "td", "th", "tr"
                        };
                        for (uint16_t index = 0u; index < sizeof(names) / sizeof(names[0]); ++index)
                            if (equal_literal(token.data, token.size, names[index],
                                (uint32_t)strlen(names[index]), true)) ignore = true;
                    }
                    if (fragment_colgroup && token.kind == html5_token_start &&
                        equal_literal(token.data, token.size, "a", 1u, true)) ignore = true;
                    if ((fragment_tbody || fragment_row || fragment_cell) &&
                        !actual_table && token.kind == html5_token_start)
                    {
                        static const char* const names[] = {
                            "caption", "col", "colgroup", "tbody", "tfoot", "thead"
                        };
                        for (uint16_t index = 0u; index < sizeof(names) / sizeof(names[0]); ++index)
                            if (equal_literal(token.data, token.size, names[index],
                                (uint32_t)strlen(names[index]), true)) ignore = true;
                    }
                    if ((fragment_row || fragment_cell) && !actual_table &&
                        token.kind == html5_token_start &&
                        equal_literal(token.data, token.size, "tr", 2u, true)) ignore = true;
                    if (fragment_cell && !actual_table && token.kind == html5_token_start &&
                        (equal_literal(token.data, token.size, "td", 2u, true) ||
                            equal_literal(token.data, token.size, "th", 2u, true))) ignore = true;
                    if (ignore) continue;
                }
                uint16_t table = parsed_table;
                if (table == 0u && (fragment_tbody || fragment_row || fragment_colgroup) &&
                    !html5_named(nodes_[open[depth - 1u]], "td", 2u) &&
                    !html5_named(nodes_[open[depth - 1u]], "th", 2u)) table = fragment_node;
                if (table == 0u && (fragment_tbody || fragment_row || fragment_colgroup ||
                    fragment_cell) && token.kind == html5_token_start && html5_table_related(token))
                {
                    table = fragment_node;
                    for (uint16_t level = depth; level > 1u; --level)
                        if (html5_named(nodes_[open[level - 1u]], "table", 5u))
                        {
                            table = open[level - 1u];
                            break;
                        }
                }
                if (table != 0u && (fragment_tbody || fragment_row) &&
                    token.kind == html5_token_start &&
                    (equal_literal(token.data, token.size, "tr", 2u, true) ||
                        equal_literal(token.data, token.size, "td", 2u, true) ||
                        equal_literal(token.data, token.size, "th", 2u, true)) &&
                    html5_close_to("a", open, depth))
                    html5_active_clear_marker(formatting, format_depth);
                uint16_t foster_table = 0u;
                if (table != 0u && !html5_hidden_input(token) &&
                    ((token.kind == html5_token_start && !html5_table_related(token)) ||
                        (token.kind == html5_token_end && !html5_table_related(token)) ||
                        (token.kind == html5_token_text && raw_kind == 0u)))
                {
                    foster_table = table;
                    if (token.kind == html5_token_text)
                    {
                        bool only_space = true;
                        for (uint32_t index = 0u; index < token.size; ++index)
                            if (!html5_space(token.data[index]))
                            {
                                only_space = false;
                                break;
                            }
                        if (only_space) foster_table = 0u;
                    }
                }
                if (token.kind == html5_token_text)
                {
                    if (depth > 1u && token.size != 0u &&
                        nodes_[open[depth - 1u]].first_child == ATHENA_INVALID_ID16 &&
                        ((raw_kind == 2u && html5_named(nodes_[open[depth - 1u]], "textarea", 8u)) ||
                            (raw_kind == 0u &&
                                (html5_named(nodes_[open[depth - 1u]], "pre", 3u) ||
                                    html5_named(nodes_[open[depth - 1u]], "listing", 7u)))))
                    {
                        uint32_t skipped = 0u;
                        if (token.data[0] == (uint8_t)'\n') skipped = 1u;
                        else (void)html5_newline_reference(token.data, token.size, &skipped);
                        token.data += skipped;
                        token.size -= skipped;
                        if (token.size == 0u) continue;
                    }
                    if (raw_kind == 0u || raw_kind == 3u)
                    {
                        status = html5_reconstruct(formatting, format_depth, open, last, depth,
                            document_id, source_index, foster_table);
                        if (status != ATHENA_STATUS_SUCCESS) return status;
                    }
                    bool only_space = true;
                    for (uint32_t index = 0u; index < token.size; ++index)
                        if (!html5_space(token.data[index]))
                        {
                            only_space = false;
                            break;
                        }
                    if (depth == 1u && only_space) continue;
                    if (!body_started && raw_kind == 0u &&
                        !html5_named(nodes_[open[depth - 1u]], "template", 8u))
                    {
                        if (only_space && depth <= 2u) continue;
                        if (!only_space)
                        {
                            status = html5_ensure_body(document_id, source_index, open, last, depth);
                            if (status != ATHENA_STATUS_SUCCESS) return status;
                            body_started = true;
                            body_required = false;
                            while (token.size != 0u && html5_space(token.data[0]))
                            {
                                ++token.data;
                                --token.size;
                            }
                            if (token.size == 0u) continue;
                        }
                    }
                    if (!only_space && (raw_kind == 0u || raw_kind == 3u) &&
                        fragment_node == ATHENA_INVALID_ID16 && body_started) frameset_ok = false;
                    if (depth > 1u)
                    {
                        const uint16_t current = open[depth - 1u];
                        const uint16_t position = html5_append_position(current);
                        if (position != ATHENA_INVALID_ID16 &&
                            html5_named(nodes_[position], "table", 5u) &&
                            (raw_kind != 0u || html5_named(nodes_[current], "select", 6u)))
                        {
                            status = html5_foster_text(token.data, token.size, raw_kind != 2u, current,
                                last[depth - 1u], position, ATHENA_INVALID_ID16, open, last, depth,
                                formatting, format_depth, document_id, source_index);
                            if (status != ATHENA_STATUS_SUCCESS) return status;
                            continue;
                        }
                    }
                    const bool foster = foster_table != 0u && html5_foster_target(open, depth);
                    uint16_t parent = foster ? nodes_[foster_table].parent : open[depth - 1u];
                    uint16_t previous = foster ? nodes_[foster_table].previous_sibling :
                        last[depth - 1u];
                    uint16_t position = foster ? foster_table : html5_append_position(parent);
                    const uint16_t following = foster ? foster_table : ATHENA_INVALID_ID16;
                    if (foster_table != 0u && (foster || position != ATHENA_INVALID_ID16))
                        status = html5_foster_text(token.data, token.size, false, parent, previous,
                            position, following, open, last, depth, formatting, format_depth,
                            document_id, source_index);
                    else
                        status = html5_text(token.data, token.size,
                            raw_kind != 0u && raw_kind != 2u, open, last, depth,
                            document_id, source_index);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                    continue;
                }
                const bool closing = token.kind == html5_token_end;
                if (raw_kind != 0u && closing &&
                    equal_literal(token.data, token.size, (const char*)raw_name, raw_size, true))
                {
                    (void)html5_close_raw(raw_name, raw_size, open, depth);
                    raw_kind = 0u;
                    raw_name = 0;
                    raw_size = 0u;
                    if (after_head_metadata && depth > 1u &&
                        html5_named(nodes_[open[depth - 1u]], "head", 4u))
                        html5_close(open, depth);
                    after_head_metadata = false;
                    continue;
                }
                if (!closing && equal_literal(token.data, token.size, "image", 5u, true))
                {
                    token.data = (const uint8_t*)"img";
                    token.size = 3u;
                }
                if (!closing && fragment_node == ATHENA_INVALID_ID16 && !body_started &&
                    (equal_literal(token.data, token.size, "param", 5u, true) ||
                        equal_literal(token.data, token.size, "source", 6u, true) ||
                        equal_literal(token.data, token.size, "track", 5u, true)))
                {
                    deferred = token;
                    deferred_void = true;
                    continue;
                }
                if (!closing && fragment_node == ATHENA_INVALID_ID16 &&
                    equal_literal(token.data, token.size, "frame", 5u, true) &&
                    (!document_frameset || depth <= 2u)) continue;
                if (closing && document_frameset && raw_kind == 0u &&
                    fragment_node == ATHENA_INVALID_ID16 &&
                    !equal_literal(token.data, token.size, "frameset", 8u, true) &&
                    !equal_literal(token.data, token.size, "html", 4u, true)) continue;
                if (!closing && equal_literal(token.data, token.size, "html", 4u, true))
                {
                    status = html5_ensure_html(document_id, source_index, open, last, depth);
                    if (status == ATHENA_STATUS_SUCCESS)
                        status = html5_merge_attributes(open[1], token);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                    continue;
                }
                if (!closing && equal_literal(token.data, token.size, "head", 4u, true))
                {
                    if (!body_started)
                    {
                        status = html5_ensure_head(document_id, source_index, open, last, depth);
                        if (status != ATHENA_STATUS_SUCCESS) return status;
                        const uint16_t head = html5_named(nodes_[open[depth - 1u]], "head", 4u) ?
                            open[depth - 1u] : nodes_[open[1]].first_child;
                        status = html5_merge_attributes(head, token);
                        if (status != ATHENA_STATUS_SUCCESS) return status;
                    }
                    continue;
                }
                if (!closing && !body_started &&
                    (fragment_node == ATHENA_INVALID_ID16 || fragment_html) &&
                    equal_literal(token.data, token.size, "frameset", 8u, true))
                {
                    status = html5_ensure_head(document_id, source_index, open, last, depth);
                    if (status == ATHENA_STATUS_SUCCESS && depth > 2u) html5_close(open, depth);
                    if (status == ATHENA_STATUS_SUCCESS && depth == 2u)
                        status = html5_push_literal("frameset", document_id, source_index, open, last, depth);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                    if (fragment_html) fragment_frameset = true;
                    else document_frameset = true;
                    body_started = true;
                    body_required = false;
                    continue;
                }
                if (!closing && body_started && !document_frameset &&
                    fragment_node == ATHENA_INVALID_ID16 &&
                    equal_literal(token.data, token.size, "frameset", 8u, true))
                {
                    if (!frameset_ok || depth < 3u || !html5_named(nodes_[open[2]], "body", 4u))
                        continue;
                    status = html5_replace_body_frameset(token, open, last, depth,
                        formatting, format_depth);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                    document_frameset = true;
                    body_required = false;
                    continue;
                }
                if (!closing && equal_literal(token.data, token.size, "body", 4u, true))
                {
                    if (document_frameset && fragment_node == ATHENA_INVALID_ID16) continue;
                    if (fragment_node == ATHENA_INVALID_ID16) frameset_ok = false;
                    status = html5_ensure_body(document_id, source_index, open, last, depth);
                    if (status == ATHENA_STATUS_SUCCESS)
                        status = html5_merge_attributes(open[depth - 1u], token);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                    body_started = true;
                    body_required = false;
                    continue;
                }
                if (!closing && document_frameset && fragment_node == ATHENA_INVALID_ID16 &&
                    !equal_literal(token.data, token.size, "frameset", 8u, true) &&
                    !equal_literal(token.data, token.size, "frame", 5u, true) &&
                    !html5_head_element(token)) continue;
                if (!closing && fragment_node == ATHENA_INVALID_ID16 &&
                    equal_literal(token.data, token.size, "plaintext", 9u, true))
                    (void)html5_close_to("noscript", open, depth);
                if (!closing && !body_started && !body_required && html5_head_element(token))
                {
                    status = html5_ensure_head(document_id, source_index, open, last, depth);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                    if (html5_restore_head(open, last, depth)) after_head_metadata = true;
                }
                else if (!closing && (fragment_node == ATHENA_INVALID_ID16 || fragment_html) &&
                    !html5_named(nodes_[open[depth - 1u]], "template", 8u))
                {
                    status = html5_ensure_body(document_id, source_index, open, last, depth);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                    body_started = true;
                    body_required = false;
                }
                if (!closing && body_started && fragment_node == ATHENA_INVALID_ID16 &&
                    html5_frameset_not_ok_start(token)) frameset_ok = false;
                if (closing && html5_formatting(token))
                {
                    if (html5_named(nodes_[open[depth - 1u]], (const char*)token.data,
                        token.size) && html5_active_find(formatting, format_depth,
                            open[depth - 1u]) == ATHENA_INVALID_ID16)
                    {
                        html5_close(open, depth);
                        continue;
                    }
                    status = html5_adopt(token, formatting, format_depth,
                        open, last, depth, document_id, source_index);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                    continue;
                }
                if (closing)
                {
                    if (!body_started && depth > 2u && html5_named(nodes_[open[2]], "head", 4u) &&
                        equal_literal(token.data, token.size, "p", 1u, true)) continue;
                    if (!body_started && depth <= 2u && fragment_node == ATHENA_INVALID_ID16 &&
                        equal_literal(token.data, token.size, "p", 1u, true)) continue;
                    if (equal_literal(token.data, token.size, "br", 2u, true))
                    {
                        if (foster_table != 0u)
                        {
                            html5_token start = token;
                            start.kind = html5_token_start;
                            status = html5_push_body_token(start, document_id, source_index,
                                open, last, depth, foster_table, formatting, format_depth);
                        }
                        else
                        {
                            if (fragment_node == ATHENA_INVALID_ID16)
                            {
                                status = html5_restore_body(document_id, source_index, open, last, depth);
                                if (status != ATHENA_STATUS_SUCCESS) return status;
                                body_started = true;
                            }
                            status = html5_push_literal("br", document_id, source_index,
                                open, last, depth, true);
                        }
                        if (status != ATHENA_STATUS_SUCCESS) return status;
                        continue;
                    }
                    if (equal_literal(token.data, token.size, "body", 4u, true))
                    {
                        if (fragment_node != ATHENA_INVALID_ID16 || (body_started && !actual_table))
                        {
                            if (fragment_html || fragment_node == ATHENA_INVALID_ID16) after_body = true;
                            while (depth > 1u) html5_close(open, depth);
                        }
                        else if (!body_started) body_required = true;
                        continue;
                    }
                    if (equal_literal(token.data, token.size, "html", 4u, true))
                    {
                        if (fragment_html)
                        {
                            after_body = true;
                            while (depth > 1u) html5_close(open, depth);
                        }
                        else if (fragment_node == ATHENA_INVALID_ID16 && actual_table)
                        {
                            continue;
                        }
                        else if (fragment_node != ATHENA_INVALID_ID16 || body_started)
                        {
                            if (fragment_node == ATHENA_INVALID_ID16)
                            {
                                after_body = true;
                                after_html = true;
                            }
                            while (depth > 1u) html5_close(open, depth);
                        }
                        else
                        {
                            while (depth > 2u && html5_named(nodes_[open[2]], "head", 4u))
                                html5_close(open, depth);
                            body_required = true;
                            after_html = true;
                        }
                        continue;
                    }
                    if (equal_literal(token.data, token.size, "form", 4u, true))
                    {
                        form_active = false;
                        for (uint16_t level = depth; level > 1u; --level)
                            if (html5_named(nodes_[open[level - 1u]], "form", 4u))
                            {
                                html5_open_remove(open, last, depth, (uint16_t)(level - 1u));
                                break;
                            }
                        continue;
                    }
                    if (equal_literal(token.data, token.size, "p", 1u, true))
                    {
                        if (!html5_close_scoped("p", open, depth, 1u))
                        {
                            if (foster_table != 0u)
                            {
                                html5_token start = token;
                                start.kind = html5_token_start;
                                status = html5_push_body_token(start, document_id, source_index,
                                    open, last, depth, foster_table, formatting, format_depth);
                            }
                            else status = html5_push_literal("p", document_id, source_index,
                                open, last, depth);
                            if (status == ATHENA_STATUS_SUCCESS) html5_close(open, depth);
                            if (status != ATHENA_STATUS_SUCCESS) return status;
                        }
                        continue;
                    }
                    if (html5_heading(token.data, token.size))
                    {
                        bool found = false;
                        for (uint16_t level = depth; level > 1u; --level)
                        {
                            const athena_dom_node_t& node = nodes_[open[level - 1u]];
                            const athena_interned_string_t& name = strings_[node.name_id];
                            if (html5_heading(bytes(name), name.size))
                            {
                                found = true;
                                break;
                            }
                            if (html5_scope_boundary(node, 0u)) break;
                        }
                        if (!found) continue;
                        while (depth > 1u)
                        {
                            const athena_interned_string_t& current =
                                strings_[nodes_[open[depth - 1u]].name_id];
                            const bool heading = html5_heading(bytes(current), current.size);
                            html5_close(open, depth);
                            if (heading) break;
                        }
                        continue;
                    }
                    if (html5_formatting_marker(token))
                        for (uint16_t level = depth; level > 1u; --level)
                            if (html5_named(nodes_[open[level - 1u]], (const char*)token.data,
                                token.size))
                            {
                                html5_active_clear_marker(formatting, format_depth);
                                break;
                            }
                    char name[16];
                    if (token.size < sizeof(name))
                    {
                        for (uint32_t index = 0u; index < token.size; ++index)
                            name[index] = (char)fold(token.data[index]);
                        name[token.size] = '\0';
                        const bool unscoped_close = html5_table_related(token) ||
                            html5_raw(token.data, token.size) != 0u ||
                            equal_literal(token.data, token.size, "button", 6u, true) ||
                            equal_literal(token.data, token.size, "select", 6u, true) ||
                            equal_literal(token.data, token.size, "option", 6u, true) ||
                            equal_literal(token.data, token.size, "optgroup", 8u, true);
                        if (unscoped_close)
                        {
                            if (equal_literal(token.data, token.size, "table", 5u, true) &&
                                cell_marker_table_ != 0u && actual_table_node == cell_marker_table_)
                            {
                                uint16_t marker = format_depth;
                                while (marker != 0u && formatting[marker - 1u] != ATHENA_INVALID_ID16)
                                    --marker;
                                if (marker != 0u && marker != format_depth)
                                    html5_active_clear_marker(formatting, format_depth);
                            }
                            (void)html5_close_to(name, open, depth);
                            if (equal_literal(token.data, token.size, "table", 5u, true) &&
                                fostered_anchor_ && depth > 1u &&
                                html5_named(nodes_[open[depth - 1u]], "a", 1u) &&
                                html5_active_find(formatting, format_depth, open[depth - 1u]) !=
                                    ATHENA_INVALID_ID16)
                            {
                                html5_open_remove(open, last, depth, (uint16_t)(depth - 1u));
                                fostered_anchor_ = false;
                            }
                        }
                        else if (html5_block(token)) (void)html5_close_scoped(name, open, depth);
                        else (void)html5_close_inline(name, open, depth);
                    }
                    continue;
                }
                if (equal_literal(token.data, token.size, "a", 1u, true))
                {
                    uint16_t active = format_depth;
                    while (active != 0u && formatting[active - 1u] != ATHENA_INVALID_ID16 &&
                        !html5_named(nodes_[formatting[active - 1u]], "a", 1u))
                        --active;
                    if (active != 0u && formatting[active - 1u] != ATHENA_INVALID_ID16)
                    {
                        status = html5_adopt(token, formatting, format_depth, open, last, depth,
                            document_id, source_index);
                        if (status != ATHENA_STATUS_SUCCESS) return status;
                        active = format_depth;
                        while (active != 0u && formatting[active - 1u] != ATHENA_INVALID_ID16 &&
                        !html5_named(nodes_[formatting[active - 1u]], "a", 1u))
                            --active;
                        if (active != 0u && formatting[active - 1u] != ATHENA_INVALID_ID16)
                        {
                            const uint16_t previous = formatting[active - 1u];
                            html5_active_remove(formatting, format_depth, (uint16_t)(active - 1u));
                            for (uint16_t level = depth; level > 1u; --level)
                                if (open[level - 1u] == previous)
                                {
                                    html5_open_remove(open, last, depth, (uint16_t)(level - 1u));
                                    break;
                                }
                        }
                    }
                }
                else if (equal_literal(token.data, token.size, "nobr", 4u, true))
                {
                    for (uint16_t level = depth; level > 1u; --level)
                        if (html5_named(nodes_[open[level - 1u]], "nobr", 4u) &&
                            html5_in_scope(open, depth, open[level - 1u]))
                        {
                            status = html5_adopt(token, formatting, format_depth, open, last, depth,
                                document_id, source_index);
                            if (status != ATHENA_STATUS_SUCCESS) return status;
                            status = html5_reconstruct(formatting, format_depth, open, last, depth,
                                document_id, source_index, foster_table);
                            if (status != ATHENA_STATUS_SUCCESS) return status;
                            break;
                        }
                }
                if (equal_literal(token.data, token.size, "select", 6u, true) &&
                    html5_close_to("select", open, depth)) continue;
                if (equal_literal(token.data, token.size, "rb", 2u, true) ||
                    equal_literal(token.data, token.size, "rp", 2u, true) ||
                    equal_literal(token.data, token.size, "rt", 2u, true) ||
                    equal_literal(token.data, token.size, "rtc", 3u, true))
                {
                    bool ruby = false;
                    for (uint16_t level = depth; level > 1u; --level)
                    {
                        const athena_dom_node_t& node = nodes_[open[level - 1u]];
                        if (html5_named(node, "ruby", 4u))
                        {
                            ruby = true;
                            break;
                        }
                        if (html5_scope_boundary(node, 0u)) break;
                    }
                    if (ruby)
                    {
                        const bool container = equal_literal(token.data, token.size, "rb", 2u, true) ||
                            equal_literal(token.data, token.size, "rtc", 3u, true);
                        while (depth > 1u && html5_implied_end_node(nodes_[open[depth - 1u]]) &&
                            (container || !html5_named(nodes_[open[depth - 1u]], "rtc", 3u)))
                            html5_close(open, depth);
                    }
                }
                if (depth > 1u && html5_heading(token.data, token.size))
                {
                    const athena_interned_string_t& current = strings_[nodes_[open[depth - 1u]].name_id];
                    if (html5_heading(bytes(current), current.size)) html5_close(open, depth);
                }
                if (equal_literal(token.data, token.size, "button", 6u, true))
                    (void)html5_close_to("button", open, depth);
                if (html5_block(token) &&
                    (doctype_seen || fragment_node != ATHENA_INVALID_ID16 ||
                        !equal_literal(token.data, token.size, "table", 5u, true)))
                {
                    (void)html5_close_scoped("p", open, depth, 1u);
                }
                if (equal_literal(token.data, token.size, "table", 5u, true))
                {
                    if (actual_table && html5_foster_target(open, depth))
                        (void)html5_close_to("table", open, depth);
                    status = html5_push_body_token(token, document_id, source_index, open, last, depth,
                        foster_table, formatting, format_depth);
                }
                else if (equal_literal(token.data, token.size, "caption", 7u, true) ||
                    equal_literal(token.data, token.size, "colgroup", 8u, true) ||
                    equal_literal(token.data, token.size, "tbody", 5u, true) ||
                    equal_literal(token.data, token.size, "thead", 5u, true) ||
                    equal_literal(token.data, token.size, "tfoot", 5u, true))
                {
                    if (table == 0u && !actual_table) continue;
                    html5_active_clear_marker(formatting, format_depth);
                    if (!equal_literal(token.data, token.size, "caption", 7u, true) &&
                        !equal_literal(token.data, token.size, "colgroup", 8u, true))
                    {
                        (void)html5_close_table_scoped("td", open, depth, table, fragment_node);
                        (void)html5_close_table_scoped("th", open, depth, table, fragment_node);
                        (void)html5_close_table_scoped("tr", open, depth, table, fragment_node);
                        (void)html5_close_table_scoped("tbody", open, depth, table, fragment_node);
                        (void)html5_close_table_scoped("thead", open, depth, table, fragment_node);
                        (void)html5_close_table_scoped("tfoot", open, depth, table, fragment_node);
                    }
                    if (actual_table)
                    {
                        while (depth > 1u && !html5_named(nodes_[open[depth - 1u]], "table", 5u))
                            html5_close(open, depth);
                    }
                    else
                    {
                        html5_clear_table(open, depth);
                    }
                    status = html5_push_body_token(token, document_id, source_index, open, last, depth,
                        foster_table, formatting, format_depth);
                }
                else if (equal_literal(token.data, token.size, "col", 3u, true))
                {
                    if (table == 0u && !actual_table) continue;
                    if (actual_table && !html5_named(nodes_[open[depth - 1u]], "colgroup", 8u))
                    {
                        while (depth > 1u && !html5_named(nodes_[open[depth - 1u]], "table", 5u))
                            html5_close(open, depth);
                        if (html5_named(nodes_[open[depth - 1u]], "table", 5u))
                        {
                            status = html5_push_literal("colgroup", document_id, source_index,
                                open, last, depth);
                            if (status != ATHENA_STATUS_SUCCESS) return status;
                        }
                    }
                    status = html5_push_body_token(token, document_id, source_index, open, last, depth,
                        foster_table, formatting, format_depth);
                }
                else if (equal_literal(token.data, token.size, "tr", 2u, true))
                {
                    if (table == 0u) continue;
                    html5_active_clear_marker(formatting, format_depth);
                    (void)html5_close_table_scoped("td", open, depth, table, fragment_node);
                    (void)html5_close_table_scoped("th", open, depth, table, fragment_node);
                    (void)html5_close_table_scoped("tr", open, depth, table, fragment_node);
                    html5_clear_table(open, depth);
                    if (html5_named(nodes_[open[depth - 1u]], "table", 5u))
                    {
                        status = html5_push_literal("tbody", document_id, source_index, open, last, depth);
                        if (status != ATHENA_STATUS_SUCCESS) return status;
                    }
                    status = html5_push_body_token(token, document_id, source_index, open, last, depth,
                        foster_table, formatting, format_depth);
                }
                else if (equal_literal(token.data, token.size, "td", 2u, true) ||
                    equal_literal(token.data, token.size, "th", 2u, true))
                {
                    if (table == 0u && !actual_table) continue;
                    const uint16_t cell_table = table != 0u ? table : actual_table_node;
                    cell_marker_table_ = actual_table_node;
                    html5_active_clear_marker(formatting, format_depth);
                    (void)html5_close_table_scoped("td", open, depth, cell_table, fragment_node);
                    (void)html5_close_table_scoped("th", open, depth, cell_table, fragment_node);
                    html5_clear_table(open, depth);
                    if (!html5_named(nodes_[open[depth - 1u]], "tr", 2u))
                    {
                        if (html5_named(nodes_[open[depth - 1u]], "table", 5u))
                        {
                            status = html5_push_literal("tbody", document_id, source_index, open, last, depth);
                            if (status != ATHENA_STATUS_SUCCESS) return status;
                        }
                        status = html5_push_literal("tr", document_id, source_index, open, last, depth);
                        if (status != ATHENA_STATUS_SUCCESS) return status;
                    }
                    status = html5_push_body_token(token, document_id, source_index, open, last, depth,
                        foster_table, formatting, format_depth);
                }
                else if (equal_literal(token.data, token.size, "li", 2u, true))
                {
                    (void)html5_close_scoped("p", open, depth, 1u);
                    (void)html5_close_list_item_start(open, depth);
                    status = html5_push_body_token(token, document_id, source_index, open, last, depth,
                        foster_table, formatting, format_depth);
                }
                else if (equal_literal(token.data, token.size, "dt", 2u, true) ||
                    equal_literal(token.data, token.size, "dd", 2u, true))
                {
                    (void)html5_close_scoped("p", open, depth, 1u);
                    (void)html5_close_to("dt", open, depth);
                    (void)html5_close_to("dd", open, depth);
                    status = html5_push_body_token(token, document_id, source_index, open, last, depth,
                        foster_table, formatting, format_depth);
                }
                else if (equal_literal(token.data, token.size, "option", 6u, true) ||
                    equal_literal(token.data, token.size, "optgroup", 8u, true))
                {
                    status = html5_reconstruct(formatting, format_depth, open, last, depth,
                        document_id, source_index, foster_table);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                    if (depth > 1u && html5_named(nodes_[open[depth - 1u]], "option", 6u))
                        html5_close(open, depth);
                    if (equal_literal(token.data, token.size, "optgroup", 8u, true) &&
                        depth > 1u && html5_named(nodes_[open[depth - 1u]], "optgroup", 8u))
                        html5_close(open, depth);
                    status = html5_push_body_token(token, document_id, source_index, open, last, depth,
                        foster_table, formatting, format_depth);
                }
                else if (equal_literal(token.data, token.size, "form", 4u, true))
                {
                    if (form_active) continue;
                    status = html5_push_body_token(token, document_id, source_index, open, last, depth,
                        foster_table, formatting, format_depth);
                    if (status == ATHENA_STATUS_SUCCESS) form_active = true;
                }
                else
                {
                    if (!html5_block(token) && !html5_head_element(token))
                    {
                        status = html5_reconstruct(formatting, format_depth, open, last, depth,
                            document_id, source_index, foster_table);
                        if (status != ATHENA_STATUS_SUCCESS) return status;
                    }
                    status = html5_push_body_token(token, document_id, source_index, open, last, depth,
                        foster_table, formatting, format_depth);
                    if (status == ATHENA_STATUS_SUCCESS && html5_formatting(token))
                        status = html5_active_push(formatting, format_depth, open[depth - 1u]);
                }
                if (status != ATHENA_STATUS_SUCCESS) return status;
                if (html5_formatting_marker(token))
                {
                    if (format_depth == 32u) return ATHENA_STATUS_OUT_OF_MEMORY;
                    formatting[format_depth++] = ATHENA_INVALID_ID16;
                }
                raw_kind = html5_raw(token.data, token.size);
                if (raw_kind != 0u ||
                    (equal_literal(token.data, token.size, "noscript", 8u, true) &&
                        !body_started && html5_scripting_))
                {
                    if (token.size >= sizeof(raw_storage)) return ATHENA_STATUS_OUT_OF_MEMORY;
                    for (uint32_t index = 0u; index < token.size; ++index)
                        raw_storage[index] = fold(token.data[index]);
                    raw_storage[token.size] = 0u;
                    raw_name = raw_storage;
                    raw_size = token.size;
                    if (raw_kind == 0u) raw_kind = 1u;
                }
                if (after_head_metadata && raw_kind == 0u &&
                    html5_void(token.data, token.size) && depth > 1u &&
                    html5_named(nodes_[open[depth - 1u]], "head", 4u))
                {
                    html5_close(open, depth);
                    after_head_metadata = false;
                }
            }
            if (fragment_node == ATHENA_INVALID_ID16 &&
                (depth != 1u || !html5_document_has_html(root)))
            {
                status = html5_ensure_head(document_id, source_index, open, last, depth);
                if (status == ATHENA_STATUS_SUCCESS)
                    status = html5_ensure_body(document_id, source_index, open, last, depth);
                if (status != ATHENA_STATUS_SUCCESS) return status;
            }
            if (fragment_node != ATHENA_INVALID_ID16)
            {
                if (fragment_html && nodes_[fragment_node].first_child == ATHENA_INVALID_ID16)
                {
                    status = html5_ensure_head(document_id, source_index, open, last, depth);
                    if (status == ATHENA_STATUS_SUCCESS)
                        status = html5_ensure_body(document_id, source_index, open, last, depth);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
                fragment_node = open[1];
            }
            while (depth > 1u) html5_close(open, depth);
            html5_reindex_subtrees();
            if (fragment_node != ATHENA_INVALID_ID16)
                return html5_finish_fragment(root, fragment_node);
            nodes_[root].subtree_end = nodes_.size();
            return ATHENA_STATUS_SUCCESS;
#endif
        }

        athena_status_t parse_html_bytes(const source_file& source, uint16_t document_id,
            uint16_t source_index) ATHENA_NOEXCEPT
        {
            if ((source.bytes == 0 && source.byte_size != 0u) ||
                !athena_text_view_is_valid_utf8(athena_text_view_make(
                    (const char*)source.bytes, source.byte_size)))
            {
                return ATHENA_STATUS_UNSUPPORTED_FEATURE;
            }
            for (uint32_t index = 0u; index < source.byte_size; ++index)
            {
                if (source.bytes[index] == 0u)
                {
                    return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                }
            }
#if !ATHENA_HTML10_ENABLED
            if (html_profile_ == ATHENA_HTML_PROFILE_HTML_1_0)
                return ATHENA_STATUS_NOT_COMPILED;
#endif
#if !ATHENA_HTML20_ENABLED
            if (html_profile_ == ATHENA_HTML_PROFILE_HTML_2_0)
                return ATHENA_STATUS_NOT_COMPILED;
#endif
#if !ATHENA_HTML32_ENABLED
            if (html_profile_ == ATHENA_HTML_PROFILE_HTML_3_2)
                return ATHENA_STATUS_NOT_COMPILED;
#endif
#if !ATHENA_HTML401_ENABLED
            if (html401_profile())
                return ATHENA_STATUS_NOT_COMPILED;
#endif
            uint16_t root = 0u;
            athena_status_t status = push_node(ATHENA_DOM_NODE_DOCUMENT,
                document_id, source_index, &root);
            if (status != ATHENA_STATUS_SUCCESS)
            {
                return status;
            }
            uint16_t open[256];
            uint16_t last_child[256];
            uint16_t depth = 1u;
            open[0] = root;
            last_child[0] = ATHENA_INVALID_ID16;
            bool top_element = false;
            bool plaintext_document = false;
            uint32_t cursor = 0u;
            while (cursor < source.byte_size)
            {
                if (((html_profile_ == ATHENA_HTML_PROFILE_HTML_1_0) ||
                        html20_legacy()) && (depth > 1u))
                {
                    const athena_dom_node_t& parent = nodes_[open[depth - 1u]];
                    const athena_interned_string_t& tag = strings_[parent.name_id];
                    if (plaintext_document || html_rawtext(bytes(tag), tag.size))
                    {
                        const uint32_t begin = cursor;
                        while ((cursor < source.byte_size) && (plaintext_document ||
                            !html1_raw_end(source.bytes, source.byte_size, cursor,
                                bytes(tag), tag.size))) ++cursor;
                        if (cursor != begin)
                        {
                            uint32_t text_begin = begin;
                            uint32_t text_end = cursor;
                            if (html_preformatted(bytes(tag), tag.size) &&
                                !plaintext_document)
                            {
                                if ((parent.first_child == ATHENA_INVALID_ID16) &&
                                    (text_begin < text_end) &&
                                    (source.bytes[text_begin] == (uint8_t)'\n')) ++text_begin;
                                if ((text_end > text_begin) &&
                                    (source.bytes[text_end - 1u] == (uint8_t)'\n')) --text_end;
                            }
                            if (text_begin != text_end)
                            {
                                uint16_t text_index = 0u;
                                status = push_child(open[depth - 1u], ATHENA_DOM_NODE_TEXT,
                                    document_id, source_index, &last_child[depth - 1u],
                                    &text_index);
                                if (status != ATHENA_STATUS_SUCCESS) return status;
                                status = html_raw_entities(bytes(tag), tag.size) ?
                                    intern_html_text(source.bytes + text_begin,
                                        text_end - text_begin, false, &nodes_[text_index].text_id) :
                                    intern(source.bytes + text_begin, text_end - text_begin,
                                        false, &nodes_[text_index].text_id);
                                if (status != ATHENA_STATUS_SUCCESS) return status;
                            }
                            continue;
                        }
                    }
                }
                if (source.bytes[cursor] != (uint8_t)'<')
                {
                    const uint32_t begin = cursor;
                    while ((cursor < source.byte_size) &&
                        (source.bytes[cursor] != (uint8_t)'<'))
                    {
                        ++cursor;
                    }
                    if (depth == 1u)
                    {
                        bool non_space = false;
                        for (uint32_t index = begin; index < cursor; ++index)
                        {
                            non_space = non_space || !space(source.bytes[index]);
                        }
                        if (non_space && top_element)
                            return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                        if (((html_profile_ == ATHENA_HTML_PROFILE_HTML_1_0) ||
                            html20_legacy()) && non_space)
                        {
                            status = push_html1_root(document_id, source_index,
                                open, last_child, depth);
                            if (status != ATHENA_STATUS_SUCCESS) return status;
                        }
                        else if (non_space)
                        {
                            return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                        }
                    }
                    uint32_t text_begin = begin;
                    uint32_t text_end = cursor;
                    if (((html_profile_ == ATHENA_HTML_PROFILE_HTML_1_0) ||
                        html20_legacy()) && (depth > 1u))
                    {
                        const athena_dom_node_t& parent = nodes_[open[depth - 1u]];
                        const athena_interned_string_t& tag = strings_[parent.name_id];
                        if (html1_named(bytes(tag), tag.size, "pre", 3u))
                        {
                            if ((parent.first_child == ATHENA_INVALID_ID16) &&
                                (text_begin < text_end) &&
                                (source.bytes[text_begin] == (uint8_t)'\n')) ++text_begin;
                            if ((text_end > text_begin) &&
                                (source.bytes[text_end - 1u] == (uint8_t)'\n') &&
                                html1_raw_end(source.bytes, source.byte_size, cursor,
                                    bytes(tag), tag.size)) --text_end;
                        }
                    }
                    if (text_begin == text_end) continue;
                    uint16_t text_index = 0u;
                    status = push_child(open[depth - 1u], ATHENA_DOM_NODE_TEXT,
                        document_id, source_index, &last_child[depth - 1u], &text_index);
                    if (status != ATHENA_STATUS_SUCCESS)
                    {
                        return status;
                    }
                    status = intern_html_text(source.bytes + text_begin, text_end - text_begin,
                        false, &nodes_[text_index].text_id);
                    if (status != ATHENA_STATUS_SUCCESS)
                    {
                        return status;
                    }
                    continue;
                }
                if ((cursor + 4u <= source.byte_size) &&
                    (memcmp(source.bytes + cursor, "<!--", 4u) == 0))
                {
                    cursor += 4u;
                    bool closed = false;
                    while (cursor + 2u <= source.byte_size)
                    {
                        if ((source.bytes[cursor] == (uint8_t)'-') &&
                            (source.bytes[cursor + 1u] == (uint8_t)'-'))
                        {
                            uint32_t end = cursor + 2u;
                            while ((end < source.byte_size) && space(source.bytes[end])) ++end;
                            if ((end < source.byte_size) &&
                                (source.bytes[end] == (uint8_t)'>'))
                            {
                                cursor = end + 1u;
                                closed = true;
                                break;
                            }
                        }
                        ++cursor;
                    }
                    if (!closed)
                    {
                        return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    }
                    continue;
                }
                if ((cursor + 2u < source.byte_size) &&
                    (source.bytes[cursor + 1u] == (uint8_t)'!'))
                {
                    const uint32_t begin = cursor + 2u;
                    if ((begin + 7u > source.byte_size) ||
                        !equal_literal(source.bytes + begin, 7u, "doctype", 7u, true))
                    {
                        return ATHENA_STATUS_UNSUPPORTED_FEATURE;
                    }
                    cursor = begin + 7u;
                    while ((cursor < source.byte_size) &&
                        (source.bytes[cursor] != (uint8_t)'>'))
                    {
                        ++cursor;
                    }
                    if (cursor == source.byte_size)
                    {
                        return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    }
                    ++cursor;
                    continue;
                }
                if (cursor + 2u >= source.byte_size)
                {
                    return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                }
                if (source.bytes[cursor + 1u] == (uint8_t)'/')
                {
                    cursor += 2u;
                    const uint32_t begin = cursor;
                    while ((cursor < source.byte_size) && name_byte(source.bytes[cursor]))
                    {
                        ++cursor;
                    }
                    if ((cursor == begin) || (depth <= 1u))
                    {
                        return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    }
                    uint16_t name_id = 0u;
                    status = intern(source.bytes + begin, cursor - begin, true, &name_id);
                    if (status != ATHENA_STATUS_SUCCESS)
                    {
                        return status;
                    }
                    if (html20_legacy())
                    {
                        while ((depth > 1u) &&
                            (nodes_[open[depth - 1u]].name_id != name_id) &&
                            html20_optional(strings_[nodes_[open[depth - 1u]].name_id]))
                        {
                            nodes_[open[depth - 1u]].subtree_end = nodes_.size();
                            --depth;
                        }
                    }
                    while ((cursor < source.byte_size) && space(source.bytes[cursor]))
                    {
                        ++cursor;
                    }
                    if ((cursor == source.byte_size) ||
                        (source.bytes[cursor] != (uint8_t)'>') ||
                        (nodes_[open[depth - 1u]].name_id != name_id))
                    {
                        return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    }
                    ++cursor;
                    if ((html_profile_ == ATHENA_HTML_PROFILE_HTML_1_0) &&
                        !html1_content_complete(nodes_[open[depth - 1u]]))
                        return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    nodes_[open[depth - 1u]].subtree_end = nodes_.size();
                    --depth;
                    continue;
                }
                ++cursor;
                const uint32_t name_begin = cursor;
                while ((cursor < source.byte_size) && name_byte(source.bytes[cursor]))
                {
                    ++cursor;
                }
                if ((cursor == name_begin) || !name_start(source.bytes[name_begin]))
                {
                    return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                }
                if ((depth == 1u) && top_element)
                    return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                const uint32_t name_size = cursor - name_begin;
                while (html20_legacy() && (depth > 1u) &&
                    html20_implicit_end(strings_[nodes_[open[depth - 1u]].name_id],
                        source.bytes + name_begin, name_size))
                {
                    nodes_[open[depth - 1u]].subtree_end = nodes_.size();
                    --depth;
                }
                if (((html_profile_ == ATHENA_HTML_PROFILE_HTML_1_0) ||
                        html20_legacy()) && (depth == 1u) &&
                    !html1_named(source.bytes + name_begin, name_size, "html", 4u))
                {
                    status = push_html1_root(document_id, source_index,
                        open, last_child, depth);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
                if (html401_profile() &&
                    html1_named(source.bytes + name_begin, name_size, "tr", 2u) &&
                    html20_named(bytes(strings_[nodes_[open[depth - 1u]].name_id]),
                        strings_[nodes_[open[depth - 1u]].name_id].size, "table", 5u))
                {
                    uint16_t section = 0u;
                    status = push_child(open[depth - 1u], ATHENA_DOM_NODE_ELEMENT,
                        document_id, source_index, &last_child[depth - 1u], &section);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                    status = intern(reinterpret_cast<const uint8_t*>("tbody"), 5u, true,
                        &nodes_[section].name_id);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                    open[depth] = section;
                    last_child[depth] = ATHENA_INVALID_ID16;
                    ++depth;
                }
                uint16_t node_index = 0u;
                status = push_child(open[depth - 1u], ATHENA_DOM_NODE_ELEMENT,
                    document_id, source_index, &last_child[depth - 1u], &node_index);
                if (status != ATHENA_STATUS_SUCCESS)
                {
                    return status;
                }
                status = intern(source.bytes + name_begin, name_size, true,
                    &nodes_[node_index].name_id);
                if (status != ATHENA_STATUS_SUCCESS)
                {
                    return status;
                }
                if ((html_profile_ == ATHENA_HTML_PROFILE_HTML_1_0) &&
                    (!html1_known(source.bytes + name_begin, name_size) ||
                    !html1_child_allowed(nodes_[open[depth - 1u]],
                        source.bytes + name_begin, name_size)))
                    return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                if (html20_legacy() &&
                    (!html20_known(source.bytes + name_begin, name_size) ||
                    !html20_child_allowed(nodes_[open[depth - 1u]],
                        source.bytes + name_begin, name_size)))
                    return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                if (((html_profile_ == ATHENA_HTML_PROFILE_HTML_1_0) ||
                        html20_legacy()) &&
                    html1_named(source.bytes + name_begin, name_size, "plaintext", 9u))
                    plaintext_document = true;
                const uint16_t first_attribute = attributes_.size();
                bool self_closing = void_element(source.bytes + name_begin, name_size);
                bool closed = false;
                while (cursor < source.byte_size)
                {
                    while ((cursor < source.byte_size) && space(source.bytes[cursor]))
                    {
                        ++cursor;
                    }
                    if (cursor == source.byte_size)
                    {
                        return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    }
                    if (source.bytes[cursor] == (uint8_t)'>')
                    {
                        ++cursor;
                        closed = true;
                        break;
                    }
                    if ((source.bytes[cursor] == (uint8_t)'/') &&
                        (cursor + 1u < source.byte_size) &&
                        (source.bytes[cursor + 1u] == (uint8_t)'>'))
                    {
                        cursor += 2u;
                        self_closing = true;
                        closed = true;
                        break;
                    }
                    const uint32_t attribute_begin = cursor;
                    while ((cursor < source.byte_size) && name_byte(source.bytes[cursor]))
                    {
                        ++cursor;
                    }
                    if ((cursor == attribute_begin) ||
                        !name_start(source.bytes[attribute_begin]))
                    {
                        return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    }
                    athena_dom_attribute_t attribute;
                    memset(&attribute, 0, sizeof(attribute));
                    attribute.node_index = node_index;
                    status = intern(source.bytes + attribute_begin,
                        cursor - attribute_begin, true, &attribute.name_id);
                    if (status != ATHENA_STATUS_SUCCESS)
                    {
                        return status;
                    }
                    while ((cursor < source.byte_size) && space(source.bytes[cursor]))
                    {
                        ++cursor;
                    }
                    uint32_t value_begin = cursor;
                    uint32_t value_size = 0u;
                    if ((cursor < source.byte_size) &&
                        (source.bytes[cursor] == (uint8_t)'='))
                    {
                        ++cursor;
                        while ((cursor < source.byte_size) && space(source.bytes[cursor]))
                        {
                            ++cursor;
                        }
                        if (cursor == source.byte_size)
                        {
                            return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                        }
                        if ((source.bytes[cursor] == (uint8_t)'\"') ||
                            (source.bytes[cursor] == (uint8_t)'\''))
                        {
                            const uint8_t quote = source.bytes[cursor++];
                            value_begin = cursor;
                            while ((cursor < source.byte_size) &&
                                (source.bytes[cursor] != quote))
                            {
                                if (source.bytes[cursor] == (uint8_t)'<')
                                {
                                    return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                                }
                                ++cursor;
                            }
                            if (cursor == source.byte_size)
                            {
                                return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                            }
                            value_size = cursor - value_begin;
                            ++cursor;
                        }
                        else
                        {
                            value_begin = cursor;
                            while ((cursor < source.byte_size) &&
                                !space(source.bytes[cursor]) &&
                                (source.bytes[cursor] != (uint8_t)'>') &&
                                (source.bytes[cursor] != (uint8_t)'/'))
                            {
                                if ((source.bytes[cursor] == (uint8_t)'=') ||
                                    (source.bytes[cursor] == (uint8_t)'<') ||
                                    (source.bytes[cursor] == (uint8_t)'\"') ||
                                    (source.bytes[cursor] == (uint8_t)'\''))
                                {
                                    return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                                }
                                ++cursor;
                            }
                            value_size = cursor - value_begin;
                        }
                    }
                    status = intern_html_text(source.bytes + value_begin, value_size,
                        false, &attribute.value_id);
                    if (status == ATHENA_STATUS_SUCCESS)
                    {
                        status = attributes_.push_back(attribute);
                    }
                    if (status != ATHENA_STATUS_SUCCESS)
                    {
                        return status;
                    }
                }
                if (!closed)
                {
                    return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                }
                status = sort_attributes(first_attribute,
                    (uint16_t)(attributes_.size() - first_attribute));
                if (status != ATHENA_STATUS_SUCCESS)
                {
                    return status;
                }
                nodes_[node_index].attribute_count =
                    (uint16_t)(attributes_.size() - first_attribute);
                if ((html_profile_ == ATHENA_HTML_PROFILE_HTML_1_0) &&
                    !html1_attributes(nodes_[node_index]))
                    return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                if (self_closing)
                {
                    nodes_[node_index].flags = (uint16_t)(nodes_[node_index].flags |
                        ATHENA_DOM_NODE_SELF_CLOSING);
                    nodes_[node_index].subtree_end = nodes_.size();
                }
                else
                {
                    if (depth == 256u)
                    {
                        return ATHENA_STATUS_OUT_OF_MEMORY;
                    }
                    open[depth] = node_index;
                    last_child[depth] = ATHENA_INVALID_ID16;
                    ++depth;
                }
                if ((depth == 2u) || (self_closing && (depth == 1u)))
                {
                    top_element = true;
                }
            }
            if (html_profile_ == ATHENA_HTML_PROFILE_HTML_1_0)
            {
                if (depth > 2u) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                if ((depth == 2u) &&
                    !html1_named(bytes(strings_[nodes_[open[1]].name_id]),
                        strings_[nodes_[open[1]].name_id].size, "html", 4u))
                    return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
            else if (html20_legacy())
            {
                while ((depth > 1u) && html20_optional(strings_[nodes_[open[depth - 1u]].name_id]))
                {
                    nodes_[open[depth - 1u]].subtree_end = nodes_.size();
                    --depth;
                }
                if (depth != 1u) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
            else if ((depth != 1u) || !top_element)
            {
                return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
            if (((html_profile_ == ATHENA_HTML_PROFILE_HTML_1_0) ||
                        html20_legacy()) && (depth > 1u))
                nodes_[open[depth - 1u]].subtree_end = nodes_.size();
            nodes_[root].subtree_end = nodes_.size();
            return ATHENA_STATUS_SUCCESS;
        }

        static void skip_css(const uint8_t* data, uint32_t size, uint32_t& cursor)
            ATHENA_NOEXCEPT;
        athena_status_t css_identifier(const uint8_t* data, uint32_t size,
            uint32_t& cursor, bool fold_case, uint16_t* id) ATHENA_NOEXCEPT;
        static bool css1_font_shorthand(const uint8_t* data, uint32_t size,
            css1_font_shorthand_parts& parts) ATHENA_NOEXCEPT;
        athena_status_t css1_background_intern(const uint8_t* data, uint32_t size)
            ATHENA_NOEXCEPT;
        athena_status_t add_lookup(uint16_t string_id, uint16_t rule_index,
            uint16_t part_index, uint16_t kind) ATHENA_NOEXCEPT;
        athena_status_t parse_selector(const uint8_t* data, uint32_t size,
            uint16_t rule_index) ATHENA_NOEXCEPT;
        athena_status_t sort_css_lookup() ATHENA_NOEXCEPT;
        template<typename T>
        athena_status_t add_records(section_storage& sections, uint16_t id,
            const athena::vector<T>& values) ATHENA_NOEXCEPT;
        template<typename T>
        athena_status_t add_stream(semantic_chunk_output& output,
            section_storage& sections, uint16_t id, const athena::vector<T>& values,
            uint32_t chunk_bytes, bool byte_range) ATHENA_NOEXCEPT;

    public:
        explicit semantic_builder(athena::memory_resource& memory) ATHENA_NOEXCEPT
            : strings_(memory), string_lookup_(memory),
              remap_(memory), sorted_strings_(memory), pool_(memory), scratch_(memory),
              encoding_scratch_(memory), html20_normalized_(memory),
              nodes_(memory), attributes_(memory), id_lookup_(memory), doctypes_(memory),
              rules_(memory),
              parts_(memory), declarations_(memory), lookup_(memory), classes_(memory),
              html_profile_(ATHENA_HTML_PROFILE_HTML_5_3), html20_mode_(0u),
              xhtml_case_sensitive_(false), ready_(false)
        {
            html5_fragment_context_[0] = '\0';
            ready_ = strings_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                string_lookup_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                remap_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                sorted_strings_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                pool_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                scratch_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                encoding_scratch_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                html20_normalized_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                nodes_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                attributes_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                id_lookup_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                doctypes_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                rules_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                parts_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                declarations_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                lookup_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                classes_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                strings_.reserve(128u) == ATHENA_STATUS_SUCCESS &&
                string_lookup_.reserve(128u) == ATHENA_STATUS_SUCCESS &&
                pool_.reserve(1024u) == ATHENA_STATUS_SUCCESS &&
                encoding_scratch_.reserve(1024u) == ATHENA_STATUS_SUCCESS &&
                html20_normalized_.reserve(1024u) == ATHENA_STATUS_SUCCESS &&
                nodes_.reserve(64u) == ATHENA_STATUS_SUCCESS &&
                attributes_.reserve(64u) == ATHENA_STATUS_SUCCESS &&
                rules_.reserve(32u) == ATHENA_STATUS_SUCCESS;
        }

        bool ready() const ATHENA_NOEXCEPT
        {
            return ready_;
        }

        athena_status_t html5_tokenize(const source_file& source, uint8_t raw_kind,
            const uint8_t* raw_name, uint32_t raw_size,
            athena::memory_resource& memory, FILE* output) ATHENA_NOEXCEPT
        {
            return html5_tokenize_for_test(source, raw_kind, raw_name, raw_size, memory, output);
        }

        void set_html_profile(uint16_t profile) ATHENA_NOEXCEPT
        {
            html_profile_ = profile;
        }

        void set_css1_cascade(uint8_t enabled) ATHENA_NOEXCEPT
        {
            css1_cascade_ = enabled;
        }

        void set_html5_comments(uint8_t enabled) ATHENA_NOEXCEPT
        {
            html5_comments_ = enabled != 0u;
        }

        void set_html5_document_nodes(uint8_t enabled) ATHENA_NOEXCEPT
        {
            html5_document_nodes_ = enabled != 0u;
        }

        void set_html5_scripting(uint8_t enabled) ATHENA_NOEXCEPT
        {
            html5_scripting_ = enabled != 0u;
        }

        athena_status_t set_html5_fragment(const char* context) ATHENA_NOEXCEPT
        {
            if (context == 0 || *context == '\0')
            {
                html5_fragment_context_[0] = '\0';
                return ATHENA_STATUS_SUCCESS;
            }
#if !ATHENA_HTML50_ENABLED
            (void)context;
            return ATHENA_STATUS_NOT_COMPILED;
#else
            static const char* const names[] = { "html", "body", "div", "table", "select", "frameset",
                "caption", "colgroup", "tbody", "tr", "td", "textarea", "style", "plaintext",
                "head", "title", "script" };
            const size_t size = strlen(context);
            if (size >= sizeof(html5_fragment_context_)) return ATHENA_STATUS_INVALID_ARGUMENT;
            bool known = false;
            for (uint16_t index = 0u; index < sizeof(names) / sizeof(names[0]); ++index)
                if (strcmp(context, names[index]) == 0) known = true;
            if (!known) return ATHENA_STATUS_UNSUPPORTED_FEATURE;
            memcpy(html5_fragment_context_, context, size + 1u);
            return ATHENA_STATUS_SUCCESS;
#endif
        }

        uint16_t html_profile() const ATHENA_NOEXCEPT
        {
            return xhtml_profile() ? (uint16_t)ATHENA_HTML_PROFILE_HTML_4_01 : html_profile_;
        }

        bool css1_font_document() const ATHENA_NOEXCEPT
        {
#if ATHENA_CSS1_FONT_ENABLED
            for (uint16_t index = 0u; index < declarations_.size(); ++index)
            {
                const athena_interned_string_t& name = strings_[declarations_[index].property_name_id];
                if (equal_literal(bytes(name), name.size, "font", 4u) ||
                    equal_literal(bytes(name), name.size, "font-size", 9u) ||
                    equal_literal(bytes(name), name.size, "line-height", 11u) ||
                    equal_literal(bytes(name), name.size, "font-family", 11u) ||
                    equal_literal(bytes(name), name.size, "font-weight", 11u) ||
                    equal_literal(bytes(name), name.size, "font-style", 10u) ||
                    equal_literal(bytes(name), name.size, "font-variant", 12u)) return true;
            }
#endif
            return false;
        }

        bool css1_color_document() const ATHENA_NOEXCEPT
        {
#if ATHENA_CSS1_COLOR_ENABLED
            for (uint16_t index = 0u; index < declarations_.size(); ++index)
            {
                const athena_interned_string_t& name = strings_[declarations_[index].property_name_id];
                if (equal_literal(bytes(name), name.size, "color", 5u) ||
                    equal_literal(bytes(name), name.size, "background-color", 16u)) return true;
            }
#endif
            return false;
        }

        bool css1_background_document() const ATHENA_NOEXCEPT
        {
#if ATHENA_CSS1_BACKGROUND_ENABLED
            for (uint16_t index = 0u; index < declarations_.size(); ++index)
            {
                const athena_interned_string_t& name = strings_[declarations_[index].property_name_id];
                if (equal_literal(bytes(name), name.size, "background", 10u) ||
                    equal_literal(bytes(name), name.size, "background-image", 16u) ||
                    equal_literal(bytes(name), name.size, "background-repeat", 17u) ||
                    equal_literal(bytes(name), name.size, "background-position", 19u) ||
                    equal_literal(bytes(name), name.size, "background-attachment", 21u)) return true;
            }
#endif
            return false;
        }

        bool css1_spacing_document() const ATHENA_NOEXCEPT
        {
#if ATHENA_CSS1_SPACING_ENABLED
            for (uint16_t index = 0u; index < declarations_.size(); ++index)
            {
                const athena_interned_string_t& name = strings_[declarations_[index].property_name_id];
                if (equal_literal(bytes(name), name.size, "word-spacing", 12u) ||
                    equal_literal(bytes(name), name.size, "letter-spacing", 14u)) return true;
            }
#endif
            return false;
        }

        bool css1_decoration_document() const ATHENA_NOEXCEPT
        {
#if ATHENA_CSS1_DECORATION_ENABLED
            for (uint16_t index = 0u; index < declarations_.size(); ++index)
            {
                const athena_interned_string_t& name = strings_[declarations_[index].property_name_id];
                if (equal_literal(bytes(name), name.size, "text-decoration", 15u)) return true;
            }
#endif
            return false;
        }

        bool css1_transform_document() const ATHENA_NOEXCEPT
        {
#if ATHENA_CSS1_TRANSFORM_ENABLED
            for (uint16_t index = 0u; index < declarations_.size(); ++index)
            {
                const athena_interned_string_t& name = strings_[declarations_[index].property_name_id];
                if (equal_literal(bytes(name), name.size, "text-transform", 14u)) return true;
            }
#endif
            return false;
        }

        bool css1_align_document() const ATHENA_NOEXCEPT
        {
#if ATHENA_CSS1_ALIGN_ENABLED
            for (uint16_t index = 0u; index < declarations_.size(); ++index)
            {
                const athena_interned_string_t& name = strings_[declarations_[index].property_name_id];
                if (equal_literal(bytes(name), name.size, "text-align", 10u)) return true;
            }
#endif
            return false;
        }

        bool css1_indent_document() const ATHENA_NOEXCEPT
        {
#if ATHENA_CSS1_INDENT_ENABLED
            for (uint16_t index = 0u; index < declarations_.size(); ++index)
            {
                const athena_interned_string_t& name = strings_[declarations_[index].property_name_id];
                if (equal_literal(bytes(name), name.size, "text-indent", 11u)) return true;
            }
#endif
            return false;
        }

        bool css1_vertical_align_document() const ATHENA_NOEXCEPT
        {
#if ATHENA_CSS1_VERTICAL_ALIGN_ENABLED
            for (uint16_t index = 0u; index < declarations_.size(); ++index)
            {
                const athena_interned_string_t& name = strings_[declarations_[index].property_name_id];
                if (equal_literal(bytes(name), name.size, "vertical-align", 14u)) return true;
            }
#endif
            return false;
        }

        bool css1_margin_document() const ATHENA_NOEXCEPT
        {
#if ATHENA_CSS1_MARGIN_ENABLED
            for (uint16_t index = 0u; index < declarations_.size(); ++index)
            {
                const athena_interned_string_t& name = strings_[declarations_[index].property_name_id];
                if (equal_literal(bytes(name), name.size, "margin", 6u) ||
                    equal_literal(bytes(name), name.size, "margin-top", 10u) ||
                    equal_literal(bytes(name), name.size, "margin-right", 12u) ||
                    equal_literal(bytes(name), name.size, "margin-bottom", 13u) ||
                    equal_literal(bytes(name), name.size, "margin-left", 11u)) return true;
            }
#endif
            return false;
        }

        bool css1_padding_document() const ATHENA_NOEXCEPT
        {
#if ATHENA_CSS1_PADDING_ENABLED
            for (uint16_t index = 0u; index < declarations_.size(); ++index)
            {
                const athena_interned_string_t& name = strings_[declarations_[index].property_name_id];
                if (equal_literal(bytes(name), name.size, "padding", 7u) ||
                    equal_literal(bytes(name), name.size, "padding-top", 11u) ||
                    equal_literal(bytes(name), name.size, "padding-right", 13u) ||
                    equal_literal(bytes(name), name.size, "padding-bottom", 14u) ||
                    equal_literal(bytes(name), name.size, "padding-left", 12u)) return true;
            }
#endif
            return false;
        }

        bool css1_border_document() const ATHENA_NOEXCEPT
        {
#if ATHENA_CSS1_BORDER_WIDTH_ENABLED
            for (uint16_t index = 0u; index < declarations_.size(); ++index)
            {
                const athena_interned_string_t& name = strings_[declarations_[index].property_name_id];
                if (equal_literal(bytes(name), name.size, "border-width", 12u) ||
                    equal_literal(bytes(name), name.size, "border-style", 12u) ||
                    equal_literal(bytes(name), name.size, "border-top-style", 16u) ||
                    equal_literal(bytes(name), name.size, "border-right-style", 18u) ||
                    equal_literal(bytes(name), name.size, "border-bottom-style", 19u) ||
                    equal_literal(bytes(name), name.size, "border-left-style", 17u) ||
                    equal_literal(bytes(name), name.size, "border-top-width", 16u) ||
                    equal_literal(bytes(name), name.size, "border-right-width", 18u) ||
                    equal_literal(bytes(name), name.size, "border-bottom-width", 19u) ||
                    equal_literal(bytes(name), name.size, "border-left-width", 17u)) return true;
            }
#endif
            return false;
        }

        bool css1_border_color_document() const ATHENA_NOEXCEPT
        {
#if ATHENA_CSS1_BORDER_COLOR_ENABLED
            for (uint16_t index = 0u; index < declarations_.size(); ++index)
            {
                const athena_interned_string_t& name = strings_[declarations_[index].property_name_id];
                if (equal_literal(bytes(name), name.size, "border-color", 12u) ||
                    equal_literal(bytes(name), name.size, "border-top-color", 16u) ||
                    equal_literal(bytes(name), name.size, "border-right-color", 18u) ||
                    equal_literal(bytes(name), name.size, "border-bottom-color", 19u) ||
                    equal_literal(bytes(name), name.size, "border-left-color", 17u)) return true;
            }
#endif
            return false;
        }

        bool css1_border_style_document() const ATHENA_NOEXCEPT
        {
#if ATHENA_CSS1_BORDER_STYLE_ENABLED
            for (uint16_t index = 0u; index < declarations_.size(); ++index)
            {
                const athena_interned_string_t& name = strings_[declarations_[index].property_name_id];
                if (equal_literal(bytes(name), name.size, "border-style", 12u) ||
                    equal_literal(bytes(name), name.size, "border-top-style", 16u) ||
                    equal_literal(bytes(name), name.size, "border-right-style", 18u) ||
                    equal_literal(bytes(name), name.size, "border-bottom-style", 19u) ||
                    equal_literal(bytes(name), name.size, "border-left-style", 17u)) return true;
            }
#endif
            return false;
        }

        bool css1_border_shorthand_document() const ATHENA_NOEXCEPT
        {
#if ATHENA_CSS1_BORDER_SHORTHAND_ENABLED
            for (uint16_t index = 0u; index < declarations_.size(); ++index)
            {
                const athena_interned_string_t& name = strings_[declarations_[index].property_name_id];
                if (equal_literal(bytes(name), name.size, "border", 6u) ||
                    equal_literal(bytes(name), name.size, "border-top", 10u) ||
                    equal_literal(bytes(name), name.size, "border-right", 12u) ||
                    equal_literal(bytes(name), name.size, "border-bottom", 13u) ||
                    equal_literal(bytes(name), name.size, "border-left", 11u)) return true;
            }
#endif
            return false;
        }

        bool css1_display_document() const ATHENA_NOEXCEPT
        {
#if ATHENA_CSS1_DISPLAY_ENABLED
            for (uint16_t index = 0u; index < declarations_.size(); ++index)
                if (equal_literal(bytes(strings_[declarations_[index].property_name_id]),
                    strings_[declarations_[index].property_name_id].size, "display", 7u)) return true;
#endif
            return false;
        }

        bool css1_cascade_document() const ATHENA_NOEXCEPT
        {
#if ATHENA_CSS1_CASCADE_ENABLED
            return rules_.size() != 0u;
#else
            return false;
#endif
        }

        bool css1_box_size_document() const ATHENA_NOEXCEPT
        {
#if ATHENA_CSS1_BOX_SIZE_ENABLED
            for (uint16_t index = 0u; index < declarations_.size(); ++index)
            {
                const athena_interned_string_t& name = strings_[declarations_[index].property_name_id];
                if (equal_literal(bytes(name), name.size, "width", 5u) ||
                    equal_literal(bytes(name), name.size, "height", 6u)) return true;
            }
#endif
            return false;
        }

        bool css1_white_space_document() const ATHENA_NOEXCEPT
        {
#if ATHENA_CSS1_WHITE_SPACE_ENABLED
            for (uint16_t index = 0u; index < declarations_.size(); ++index)
                if (equal_literal(bytes(strings_[declarations_[index].property_name_id]),
                    strings_[declarations_[index].property_name_id].size,
                    "white-space", 11u)) return true;
#endif
            return false;
        }

        bool css1_list_style_document() const ATHENA_NOEXCEPT
        {
#if ATHENA_CSS1_LIST_STYLE_ENABLED
            for (uint16_t index = 0u; index < declarations_.size(); ++index)
            {
                const athena_interned_string_t& name = strings_[declarations_[index].property_name_id];
                if (equal_literal(bytes(name), name.size, "list-style", 10u) ||
                    equal_literal(bytes(name), name.size, "list-style-type", 15u) ||
                    equal_literal(bytes(name), name.size, "list-style-image", 16u) ||
                    equal_literal(bytes(name), name.size, "list-style-position", 18u)) return true;
            }
#endif
            return false;
        }

        bool css1_float_document() const ATHENA_NOEXCEPT
        {
#if ATHENA_CSS1_FLOAT_ENABLED
            for (uint16_t index = 0u; index < declarations_.size(); ++index)
            {
                const athena_interned_string_t& name = strings_[declarations_[index].property_name_id];
                if (equal_literal(bytes(name), name.size, "float", 5u) ||
                    equal_literal(bytes(name), name.size, "clear", 5u)) return true;
            }
#endif
            return false;
        }

        athena_status_t build(const source_collection& sources,
            const document_collection& documents, section_storage& sections,
            semantic_chunk_output* stream, uint32_t chunk_bytes) ATHENA_NOEXCEPT;

        athena_status_t parse_css(const source_file& source, uint16_t source_index)
            ATHENA_NOEXCEPT;
        athena_status_t parse_css_imports(const source_collection& sources) ATHENA_NOEXCEPT;
        athena_status_t css_import_next(const source_collection& sources,
            uint16_t source_index, uint32_t& cursor, uint16_t& target_index,
            bool& found) ATHENA_NOEXCEPT;
        athena_status_t finish() ATHENA_NOEXCEPT;
        athena_status_t attach(section_storage& sections) ATHENA_NOEXCEPT;
        athena_status_t attach_stream(semantic_chunk_output& output,
            section_storage& sections, uint32_t chunk_bytes) ATHENA_NOEXCEPT;
    };

    void semantic_builder::skip_css(const uint8_t* data, uint32_t size,
        uint32_t& cursor) ATHENA_NOEXCEPT
    {
        for (;;)
        {
            while ((cursor < size) && space(data[cursor]))
            {
                ++cursor;
            }
            if ((cursor + 1u >= size) || (data[cursor] != (uint8_t)'/') ||
                (data[cursor + 1u] != (uint8_t)'*'))
            {
                return;
            }
            cursor += 2u;
            while ((cursor + 1u < size) &&
                ((data[cursor] != (uint8_t)'*') ||
                 (data[cursor + 1u] != (uint8_t)'/')))
            {
                ++cursor;
            }
            if (cursor + 1u == size)
            {
                cursor = size;
                return;
            }
            cursor += 2u;
        }
    }

    athena_status_t semantic_builder::css_identifier(const uint8_t* data,
        uint32_t size, uint32_t& cursor, bool fold_case, uint16_t* id)
        ATHENA_NOEXCEPT
    {
        if ((cursor == size) || !name_start(data[cursor]))
        {
            return ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }
        const uint32_t begin = cursor++;
        while ((cursor < size) && name_byte(data[cursor]) &&
            (data[cursor] != (uint8_t)':'))
        {
            ++cursor;
        }
        return intern(data + begin, cursor - begin, fold_case, id);
    }

    bool semantic_builder::css1_font_shorthand(const uint8_t* data, uint32_t size,
        css1_font_shorthand_parts& parts) ATHENA_NOEXCEPT
    {
        memset(&parts, 0, sizeof(parts));
        parts.style = (uint16_t)ATHENA_CSS1_FONT_STYLE_NORMAL;
        parts.variant = (uint16_t)ATHENA_CSS1_FONT_VARIANT_NORMAL;
        parts.weight = 400u;
        uint32_t cursor = 0u;
        uint8_t seen = 0u;
        for (;;)
        {
            while (cursor < size && space(data[cursor])) ++cursor;
            const uint32_t begin = cursor;
            while (cursor < size && !space(data[cursor]) && data[cursor] != (uint8_t)'/') ++cursor;
            const uint32_t token_size = cursor - begin;
            if (token_size == 0u) return false;
            const uint8_t* token = data + begin;
            if (equal_literal(token, token_size, "normal", 6u))
            {
                if ((seen & 1u) == 0u) seen |= 1u;
                else if ((seen & 2u) == 0u) seen |= 2u;
                else if ((seen & 4u) == 0u) seen |= 4u;
                else return false;
            }
            else if (equal_literal(token, token_size, "italic", 6u) ||
                equal_literal(token, token_size, "oblique", 7u))
            {
                if ((seen & 1u) != 0u) return false;
                seen |= 1u;
                parts.style = token[0] == (uint8_t)'i' ? (uint16_t)ATHENA_CSS1_FONT_STYLE_ITALIC :
                    (uint16_t)ATHENA_CSS1_FONT_STYLE_OBLIQUE;
            }
            else if (equal_literal(token, token_size, "small-caps", 10u))
            {
                if ((seen & 2u) != 0u) return false;
                seen |= 2u;
                parts.variant = (uint16_t)ATHENA_CSS1_FONT_VARIANT_SMALL_CAPS;
            }
            else if (equal_literal(token, token_size, "bold", 4u) ||
                equal_literal(token, token_size, "bolder", 6u) ||
                equal_literal(token, token_size, "lighter", 7u))
            {
                if ((seen & 4u) != 0u) return false;
                seen |= 4u;
                if (token_size == 4u) parts.weight = 700u;
                else parts.relative_weight = token[0] == (uint8_t)'b' ? 1u : 2u;
            }
            else
            {
                uint16_t weight = 0u;
                bool numeric = token_size == 3u;
                for (uint32_t index = 0u; index < token_size && numeric; ++index)
                {
                    if (token[index] < (uint8_t)'0' || token[index] > (uint8_t)'9')
                        numeric = false;
                    else weight = (uint16_t)(weight * 10u + token[index] - (uint8_t)'0');
                }
                if (numeric && weight >= 100u && weight <= 900u && weight % 100u == 0u)
                {
                    if ((seen & 4u) != 0u) return false;
                    seen |= 4u;
                    parts.weight = weight;
                    continue;
                }
                parts.size_begin = begin;
                parts.size_size = token_size;
                break;
            }
        }
        while (cursor < size && space(data[cursor])) ++cursor;
        if (cursor < size && data[cursor] == (uint8_t)'/')
        {
            ++cursor;
            while (cursor < size && space(data[cursor])) ++cursor;
            parts.line_height_begin = cursor;
            while (cursor < size && !space(data[cursor])) ++cursor;
            parts.line_height_size = cursor - parts.line_height_begin;
            if (parts.line_height_size == 0u) return false;
            parts.has_line_height = 1u;
            while (cursor < size && space(data[cursor])) ++cursor;
        }
        if (cursor == size) return false;
        parts.family_begin = cursor;
        parts.family_size = size - cursor;
        return true;
    }

    athena_status_t semantic_builder::css1_background_intern(const uint8_t* data,
        uint32_t size) ATHENA_NOEXCEPT
    {
        uint32_t cursor = 0u;
        uint8_t count = 0u;
        while (cursor < size)
        {
            while (cursor < size && space(data[cursor])) ++cursor;
            if (cursor == size) break;
            if (count == 8u) return ATHENA_STATUS_SUCCESS;
            const uint32_t begin = cursor;
            uint8_t quote = 0u;
            uint16_t depth = 0u;
            while (cursor < size)
            {
                const uint8_t value = data[cursor];
                if (quote != 0u)
                {
                    if (value == quote) quote = 0u;
                }
                else if (value == (uint8_t)'\'' || value == (uint8_t)'"') quote = value;
                else if (value == (uint8_t)'(') ++depth;
                else if (value == (uint8_t)')')
                {
                    if (depth == 0u) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    --depth;
                }
                else if (depth == 0u && space(value)) break;
                ++cursor;
            }
            if (quote != 0u || depth != 0u) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            uint16_t id = ATHENA_INVALID_ID16;
            const athena_status_t status = intern(data + begin, cursor - begin, false, &id);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            ++count;
        }
        return ATHENA_STATUS_SUCCESS;
    }

    athena_status_t semantic_builder::add_lookup(uint16_t string_id,
        uint16_t rule_index, uint16_t part_index, uint16_t kind) ATHENA_NOEXCEPT
    {
        if (lookup_.size() == 65535u)
        {
            return ATHENA_STATUS_OUT_OF_MEMORY;
        }
        athena_css_lookup_t entry;
        entry.string_id = string_id;
        entry.rule_index = rule_index;
        entry.part_index = part_index;
        entry.kind = kind;
        return lookup_.push_back(entry);
    }

    athena_status_t semantic_builder::parse_selector(const uint8_t* data,
        uint32_t size, uint16_t rule_index) ATHENA_NOEXCEPT
    {
        uint32_t cursor = 0u;
        uint16_t part_index = 0u;
        const uint16_t first_part = parts_.size();
        skip_css(data, size, cursor);
        while (cursor < size)
        {
            athena_css_selector_part_t part;
            memset(&part, 0, sizeof(part));
            part.rule_index = rule_index;
            part.part_index = part_index;
            part.tag_name_id = ATHENA_INVALID_ID16;
            part.id_name_id = ATHENA_INVALID_ID16;
            part.first_class = classes_.size();
            part.flags = part_index != 0u ?
                (uint16_t)ATHENA_CSS_SELECTOR_DESCENDANT_BEFORE : 0u;
            bool universal = false;
            if (data[cursor] == (uint8_t)'*')
            {
                universal = true;
                ++cursor;
            }
            else if (name_start(data[cursor]))
            {
                const athena_status_t status = css_identifier(data, size, cursor,
                    true, &part.tag_name_id);
                if (status != ATHENA_STATUS_SUCCESS)
                {
                    return status;
                }
            }
            for (;;)
            {
                if (cursor == size || space(data[cursor]) ||
                    (data[cursor] == (uint8_t)'/'))
                {
                    break;
                }
                if ((data[cursor] != (uint8_t)'#') &&
                    (data[cursor] != (uint8_t)'.'))
                {
                    return ATHENA_STATUS_UNSUPPORTED_FEATURE;
                }
                const bool class_name = data[cursor] == (uint8_t)'.';
                ++cursor;
                uint16_t string_id = 0u;
                const athena_status_t status = css_identifier(data, size, cursor,
                    false, &string_id);
                if (status != ATHENA_STATUS_SUCCESS)
                {
                    return status;
                }
                if (class_name)
                {
                    if (classes_.size() == 65535u)
                    {
                        return ATHENA_STATUS_OUT_OF_MEMORY;
                    }
                    const athena_status_t append_status = classes_.push_back(string_id);
                    if (append_status != ATHENA_STATUS_SUCCESS)
                    {
                        return append_status;
                    }
                }
                else
                {
                    if (part.id_name_id != ATHENA_INVALID_ID16)
                    {
                        return ATHENA_STATUS_UNSUPPORTED_FEATURE;
                    }
                    part.id_name_id = string_id;
                }
            }
            part.class_count = (uint16_t)(classes_.size() - part.first_class);
            if (!universal && (part.tag_name_id == ATHENA_INVALID_ID16) &&
                (part.id_name_id == ATHENA_INVALID_ID16) &&
                (part.class_count == 0u))
            {
                return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
            const athena_status_t part_status = parts_.push_back(part);
            if (part_status != ATHENA_STATUS_SUCCESS)
            {
                return part_status;
            }
            if ((part.tag_name_id != ATHENA_INVALID_ID16) &&
                (add_lookup(part.tag_name_id, rule_index, part_index,
                     ATHENA_CSS_LOOKUP_TAG) != ATHENA_STATUS_SUCCESS))
            {
                return ATHENA_STATUS_OUT_OF_MEMORY;
            }
            if ((part.id_name_id != ATHENA_INVALID_ID16) &&
                (add_lookup(part.id_name_id, rule_index, part_index,
                     ATHENA_CSS_LOOKUP_ID) != ATHENA_STATUS_SUCCESS))
            {
                return ATHENA_STATUS_OUT_OF_MEMORY;
            }
            for (uint16_t index = 0u; index < part.class_count; ++index)
            {
                const athena_status_t status = add_lookup(
                    classes_[part.first_class + index], rule_index, part_index,
                    ATHENA_CSS_LOOKUP_CLASS);
                if (status != ATHENA_STATUS_SUCCESS)
                {
                    return status;
                }
            }
            for (uint16_t index = 1u; index < part.class_count; ++index)
            {
                const uint16_t value = classes_[part.first_class + index];
                uint16_t position = index;
                while ((position != 0u) &&
                    (compare_ids(classes_[part.first_class + position - 1u], value) > 0))
                {
                    classes_[part.first_class + position] =
                        classes_[part.first_class + position - 1u];
                    --position;
                }
                classes_[part.first_class + position] = value;
            }
            ++part_index;
            skip_css(data, size, cursor);
        }
        if (parts_.size() == first_part)
        {
            return ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }
        parts_[parts_.size() - 1u].flags = (uint16_t)(
            parts_[parts_.size() - 1u].flags | ATHENA_CSS_SELECTOR_PART_LAST);
        return ATHENA_STATUS_SUCCESS;
    }

    athena_status_t semantic_builder::css_import_next(const source_collection& sources,
        uint16_t source_index, uint32_t& cursor, uint16_t& target_index,
        bool& found) ATHENA_NOEXCEPT
    {
        found = false;
        target_index = ATHENA_INVALID_ID16;
        const source_file& source = sources.items[source_index];
        const uint8_t* data = source.bytes;
        skip_css(data, source.byte_size, cursor);
        if (cursor + 7u > source.byte_size || memcmp(data + cursor, "@import", 7u) != 0)
            return ATHENA_STATUS_SUCCESS;
        found = true;
        cursor += 7u;
        if (cursor == source.byte_size || !space(data[cursor])) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
        skip_css(data, source.byte_size, cursor);
        uint32_t begin = cursor;
        uint32_t end = cursor;
        if (cursor + 4u <= source.byte_size && memcmp(data + cursor, "url(", 4u) == 0)
        {
            cursor += 4u;
            skip_css(data, source.byte_size, cursor);
            uint8_t quote = 0u;
            if (cursor < source.byte_size && (data[cursor] == (uint8_t)'\'' ||
                data[cursor] == (uint8_t)'"')) quote = data[cursor++];
            begin = cursor;
            if (quote != 0u)
            {
                while (cursor < source.byte_size && data[cursor] != quote) ++cursor;
                if (cursor == source.byte_size) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                end = cursor++;
                skip_css(data, source.byte_size, cursor);
            }
            else
            {
                while (cursor < source.byte_size && data[cursor] != (uint8_t)')') ++cursor;
                end = cursor;
                while (end > begin && space(data[end - 1u])) --end;
            }
            if (cursor == source.byte_size || data[cursor] != (uint8_t)')')
                return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            ++cursor;
        }
        else if (cursor < source.byte_size && (data[cursor] == (uint8_t)'\'' ||
            data[cursor] == (uint8_t)'"'))
        {
            const uint8_t quote = data[cursor++];
            begin = cursor;
            while (cursor < source.byte_size && data[cursor] != quote) ++cursor;
            if (cursor == source.byte_size) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            end = cursor++;
        }
        else
        {
            begin = cursor;
            while (cursor < source.byte_size && data[cursor] != (uint8_t)';' &&
                !space(data[cursor])) ++cursor;
            end = cursor;
        }
        if (end == begin || end - begin > 1024u) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
        skip_css(data, source.byte_size, cursor);
        if (cursor == source.byte_size || data[cursor] != (uint8_t)';')
            return ATHENA_STATUS_UNSUPPORTED_FORMAT;
        ++cursor;
        for (uint16_t index = 0u; index < sources.items.size(); ++index)
        {
            const source_file& candidate = sources.items[index];
            if (candidate.kind == ATHENA_SOURCE_KIND_CSS && candidate.path_size == end - begin &&
                memcmp(candidate.logical_path, data + begin, end - begin) == 0)
            {
                target_index = index;
                break;
            }
        }
        if (target_index == ATHENA_INVALID_ID16) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
        return ATHENA_STATUS_SUCCESS;
    }

    athena_status_t semantic_builder::parse_css_imports(const source_collection& sources)
        ATHENA_NOEXCEPT
    {
        uint16_t stack[256];
        uint32_t scan_positions[256] = {};
        for (uint16_t root = 0u; root < sources.items.size(); ++root)
        {
            if (sources.items[root].kind != ATHENA_SOURCE_KIND_CSS || css_parsed_[root] != 0u)
                continue;
            uint16_t depth = 1u;
            stack[0] = root;
            css_parsed_[root] = 1u;
            while (depth != 0u)
            {
                const uint16_t current = stack[depth - 1u];
                uint16_t target = ATHENA_INVALID_ID16;
                bool found = false;
                athena_status_t status = css_import_next(sources, current,
                    scan_positions[current], target, found);
                if (status != ATHENA_STATUS_SUCCESS) return status;
                if (found)
                {
                    if (css_parsed_[target] == 1u) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    if (css_parsed_[target] == 0u)
                    {
                        if (depth == 256u) return ATHENA_STATUS_OUT_OF_MEMORY;
                        css_parsed_[target] = 1u;
                        stack[depth++] = target;
                    }
                    continue;
                }
                status = parse_css(sources.items[current], current);
                if (status != ATHENA_STATUS_SUCCESS) return status;
                css_parsed_[current] = 2u;
                --depth;
            }
        }
        return ATHENA_STATUS_SUCCESS;
    }

    static athena_status_t css_skip_declaration(const uint8_t* data, uint32_t size,
        uint32_t& cursor) ATHENA_NOEXCEPT
    {
        uint16_t parentheses = 0u;
        uint16_t brackets = 0u;
        uint8_t quote = 0u;
        bool escaped = false;
        while (cursor < size)
        {
            const uint8_t value = data[cursor];
            if (quote != 0u)
            {
                if (escaped) escaped = false;
                else if (value == (uint8_t)'\\') escaped = true;
                else if (value == quote) quote = 0u;
                ++cursor;
                continue;
            }
            if (value == (uint8_t)'\'' || value == (uint8_t)'"')
            {
                quote = value;
                ++cursor;
                continue;
            }
            if (value == (uint8_t)'/' && cursor + 1u < size && data[cursor + 1u] == (uint8_t)'*')
            {
                cursor += 2u;
                while (cursor + 1u < size && (data[cursor] != (uint8_t)'*' ||
                    data[cursor + 1u] != (uint8_t)'/')) ++cursor;
                if (cursor + 1u == size) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                cursor += 2u;
                continue;
            }
            if (value == (uint8_t)'(') ++parentheses;
            else if (value == (uint8_t)'[') ++brackets;
            else if (value == (uint8_t)')' && parentheses != 0u) --parentheses;
            else if (value == (uint8_t)']' && brackets != 0u) --brackets;
            else if (parentheses == 0u && brackets == 0u && value == (uint8_t)';')
            {
                ++cursor;
                return ATHENA_STATUS_SUCCESS;
            }
            else if (parentheses == 0u && brackets == 0u && value == (uint8_t)'}')
                return ATHENA_STATUS_SUCCESS;
            ++cursor;
        }
        return ATHENA_STATUS_UNSUPPORTED_FORMAT;
    }

    static athena_status_t css_skip_rule(const uint8_t* data, uint32_t size,
        uint32_t& cursor) ATHENA_NOEXCEPT
    {
        uint16_t depth = 1u;
        uint8_t quote = 0u;
        bool escaped = false;
        while (cursor < size)
        {
            const uint8_t value = data[cursor++];
            if (quote != 0u)
            {
                if (escaped) escaped = false;
                else if (value == (uint8_t)'\\') escaped = true;
                else if (value == quote) quote = 0u;
                continue;
            }
            if (value == (uint8_t)'\'' || value == (uint8_t)'"')
            {
                quote = value;
                continue;
            }
            if (value == (uint8_t)'/' && cursor < size && data[cursor] == (uint8_t)'*')
            {
                ++cursor;
                while (cursor + 1u < size && (data[cursor] != (uint8_t)'*' ||
                    data[cursor + 1u] != (uint8_t)'/')) ++cursor;
                if (cursor + 1u == size) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                cursor += 2u;
                continue;
            }
            if (value == (uint8_t)'{') ++depth;
            else if (value == (uint8_t)'}' && --depth == 0u) return ATHENA_STATUS_SUCCESS;
        }
        return ATHENA_STATUS_UNSUPPORTED_FORMAT;
    }

    athena_status_t semantic_builder::parse_css(const source_file& source,
        uint16_t source_index) ATHENA_NOEXCEPT
    {
        if ((source.bytes == 0 && source.byte_size != 0u) ||
            !athena_text_view_is_valid_utf8(athena_text_view_make(
                (const char*)source.bytes, source.byte_size)))
        {
            return ATHENA_STATUS_UNSUPPORTED_FEATURE;
        }
        for (uint32_t index = 0u; index < source.byte_size; ++index)
        {
            if (source.bytes[index] == 0u)
            {
                return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
        }
        uint32_t cursor = 0u;
        if (css1_cascade_ != 0u)
        {
            for (;;)
            {
                uint16_t target = ATHENA_INVALID_ID16;
                bool found = false;
                const athena_status_t status = css_import_next(*css_sources_, source_index,
                    cursor, target, found);
                if (status != ATHENA_STATUS_SUCCESS) return status;
                if (!found) break;
            }
        }
        uint16_t media_depth = 0u;
        uint8_t media_active = 1u;
        uint8_t media_stack[16];
        while (cursor < source.byte_size)
        {
            skip_css(source.bytes, source.byte_size, cursor);
            if (css1_cascade_ != 0u && cursor < source.byte_size &&
                source.bytes[cursor] == (uint8_t)'}' && media_depth != 0u)
            {
                --media_depth;
                media_active = media_stack[media_depth];
                ++cursor;
                continue;
            }
            if (cursor == source.byte_size)
            {
                break;
            }
            if (css1_cascade_ != 0u && cursor + 6u <= source.byte_size &&
                memcmp(source.bytes + cursor, "@media", 6u) == 0)
            {
                cursor += 6u;
                if (cursor == source.byte_size || !space(source.bytes[cursor]))
                    return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                bool matches = false;
                for (;;)
                {
                    skip_css(source.bytes, source.byte_size, cursor);
                    const uint32_t begin = cursor;
                    while (cursor < source.byte_size && name_byte(source.bytes[cursor])) ++cursor;
                    if (begin == cursor) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    if (equal_literal(source.bytes + begin, cursor - begin, "all", 3u, true) ||
                        equal_literal(source.bytes + begin, cursor - begin, "screen", 6u, true))
                        matches = true;
                    skip_css(source.bytes, source.byte_size, cursor);
                    if (cursor < source.byte_size && source.bytes[cursor] == (uint8_t)',')
                    {
                        ++cursor;
                        continue;
                    }
                    break;
                }
                if (cursor == source.byte_size || source.bytes[cursor] != (uint8_t)'{')
                    return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                ++cursor;
                if (media_depth == 16u) return ATHENA_STATUS_OUT_OF_MEMORY;
                media_stack[media_depth++] = media_active;
                media_active = (uint8_t)(media_active && matches);
                continue;
            }
            const uint32_t selector_begin = cursor;
            while ((cursor < source.byte_size) &&
                (source.bytes[cursor] != (uint8_t)'{'))
            {
                if (source.bytes[cursor] == (uint8_t)'}')
                {
                    return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                }
                ++cursor;
            }
            if (cursor == source.byte_size)
            {
                return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
            uint32_t selector_end = cursor++;
            while ((selector_end > selector_begin) &&
                space(source.bytes[selector_end - 1u]))
            {
                --selector_end;
            }
            if (selector_end == selector_begin)
            {
                return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
            const uint16_t rule_index = rules_.size();
            athena_css_rule_t rule;
            memset(&rule, 0, sizeof(rule));
            rule.source_index = source_index;
            rule.flags = media_active != 0u ? 0u : (uint16_t)ATHENA_CSS_RULE_SUPPRESSED;
            rule.first_part = parts_.size();
            rule.first_declaration = declarations_.size();
            athena_status_t status = intern(source.bytes + selector_begin,
                selector_end - selector_begin, false, &rule.selector_text_id);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            uint32_t group_begin = selector_begin;
            bool skip_rule = false;
            for (uint32_t group_cursor = selector_begin; ; ++group_cursor)
            {
                if (group_cursor != selector_end && source.bytes[group_cursor] != (uint8_t)',')
                    continue;
                uint32_t group_end = group_cursor;
                while (group_begin < group_end && space(source.bytes[group_begin])) ++group_begin;
                while (group_end > group_begin && space(source.bytes[group_end - 1u])) --group_end;
                if (group_end == group_begin) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                const uint16_t group_first = parts_.size();
                const uint16_t lookup_first = lookup_.size();
                const uint16_t class_first = classes_.size();
                status = parse_selector(source.bytes + group_begin, group_end - group_begin,
                    rule_index);
                if (status != ATHENA_STATUS_SUCCESS)
                {
                    if (css1_cascade_ == 0u || status == ATHENA_STATUS_OUT_OF_MEMORY)
                        return status;
                    (void)parts_.resize(group_first);
                    (void)lookup_.resize(lookup_first);
                    (void)classes_.resize(class_first);
                    status = css_skip_rule(source.bytes, source.byte_size, cursor);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                    skip_rule = true;
                    break;
                }
                for (uint16_t index = group_first; index < parts_.size(); ++index)
                    parts_[index].part_index = (uint16_t)(index - rule.first_part);
                for (uint16_t index = lookup_first; index < lookup_.size(); ++index)
                    lookup_[index].part_index = (uint16_t)(lookup_[index].part_index +
                        group_first - rule.first_part);
                if (group_first != rule.first_part)
                    parts_[group_first].flags = (uint16_t)(parts_[group_first].flags |
                        ATHENA_CSS_SELECTOR_GROUP_START);
                if (group_cursor == selector_end) break;
                group_begin = group_cursor + 1u;
            }
            if (skip_rule) continue;
            rule.part_count = (uint16_t)(parts_.size() - rule.first_part);
            status = rules_.push_back(rule);
            if (status != ATHENA_STATUS_SUCCESS)
            {
                return status;
            }
            bool closed = false;
            while (cursor < source.byte_size)
            {
                skip_css(source.bytes, source.byte_size, cursor);
                if (cursor == source.byte_size)
                {
                    return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                }
                if (source.bytes[cursor] == (uint8_t)'}')
                {
                    ++cursor;
                    closed = true;
                    break;
                }
                const bool custom = (cursor + 1u < source.byte_size) &&
                    (source.bytes[cursor] == (uint8_t)'-') &&
                    (source.bytes[cursor + 1u] == (uint8_t)'-');
                uint16_t property_id = 0u;
                status = css_identifier(source.bytes, source.byte_size, cursor,
                    !custom, &property_id);
                if (status != ATHENA_STATUS_SUCCESS)
                {
                    if (css1_cascade_ == 0u || status == ATHENA_STATUS_OUT_OF_MEMORY)
                        return status;
                    status = css_skip_declaration(source.bytes, source.byte_size, cursor);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                    continue;
                }
                skip_css(source.bytes, source.byte_size, cursor);
                if ((cursor == source.byte_size) ||
                    (source.bytes[cursor] != (uint8_t)':'))
                {
                    if (css1_cascade_ == 0u) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    status = css_skip_declaration(source.bytes, source.byte_size, cursor);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                    continue;
                }
                uint32_t value_begin = ++cursor;
                uint8_t quote = 0u;
                bool escaped = false;
                uint16_t parentheses = 0u;
                uint16_t brackets = 0u;
                while (cursor < source.byte_size)
                {
                    const uint8_t value = source.bytes[cursor];
                    if (quote != 0u)
                    {
                        if (escaped)
                        {
                            escaped = false;
                        }
                        else if (value == (uint8_t)'\\')
                        {
                            escaped = true;
                        }
                        else if (value == quote)
                        {
                            quote = 0u;
                        }
                        ++cursor;
                        continue;
                    }
                    if ((value == (uint8_t)'\"') || (value == (uint8_t)'\''))
                    {
                        quote = value;
                        ++cursor;
                        continue;
                    }
                    if ((value == (uint8_t)'/') &&
                        (cursor + 1u < source.byte_size) &&
                        (source.bytes[cursor + 1u] == (uint8_t)'*'))
                    {
                        cursor += 2u;
                        while ((cursor + 1u < source.byte_size) &&
                            ((source.bytes[cursor] != (uint8_t)'*') ||
                             (source.bytes[cursor + 1u] != (uint8_t)'/')))
                        {
                            ++cursor;
                        }
                        if (cursor + 1u == source.byte_size)
                        {
                            return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                        }
                        cursor += 2u;
                        continue;
                    }
                    if (value == (uint8_t)'(')
                    {
                        if (parentheses == 65535u)
                        {
                            return ATHENA_STATUS_OUT_OF_MEMORY;
                        }
                        ++parentheses;
                    }
                    else if (value == (uint8_t)'[')
                    {
                        if (brackets == 65535u)
                        {
                            return ATHENA_STATUS_OUT_OF_MEMORY;
                        }
                        ++brackets;
                    }
                    else if (value == (uint8_t)')')
                    {
                        if (parentheses == 0u)
                        {
                            return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                        }
                        --parentheses;
                    }
                    else if (value == (uint8_t)']')
                    {
                        if (brackets == 0u)
                        {
                            return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                        }
                        --brackets;
                    }
                    else if ((value == (uint8_t)'{') &&
                        (parentheses == 0u) && (brackets == 0u))
                    {
                        return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    }
                    else if (((value == (uint8_t)';') || (value == (uint8_t)'}')) &&
                        (parentheses == 0u) && (brackets == 0u))
                    {
                        break;
                    }
                    ++cursor;
                }
                if ((quote != 0u) || (parentheses != 0u) || (brackets != 0u) ||
                    (cursor == source.byte_size))
                {
                    return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                }
                uint32_t value_end = cursor;
                while ((value_end > value_begin) && space(source.bytes[value_end - 1u]))
                {
                    --value_end;
                }
                while ((value_begin < value_end) && space(source.bytes[value_begin]))
                {
                    ++value_begin;
                }
                uint16_t flags = custom ?
                    (uint16_t)ATHENA_CSS_DECLARATION_CUSTOM_PROPERTY : 0u;
                uint32_t important_end = value_end;
                while ((important_end > value_begin) &&
                    space(source.bytes[important_end - 1u]))
                {
                    --important_end;
                }
                const uint32_t word_end = important_end;
                while ((important_end > value_begin) &&
                    (((source.bytes[important_end - 1u] >= (uint8_t)'a') &&
                      (source.bytes[important_end - 1u] <= (uint8_t)'z')) ||
                     ((source.bytes[important_end - 1u] >= (uint8_t)'A') &&
                      (source.bytes[important_end - 1u] <= (uint8_t)'Z'))))
                {
                    --important_end;
                }
                if (equal_literal(source.bytes + important_end,
                        word_end - important_end, "important", 9u, true))
                {
                    uint32_t mark = important_end;
                    while ((mark > value_begin) && space(source.bytes[mark - 1u]))
                    {
                        --mark;
                    }
                    if ((mark > value_begin) &&
                        (source.bytes[mark - 1u] == (uint8_t)'!'))
                    {
                        flags = (uint16_t)(flags | ATHENA_CSS_DECLARATION_IMPORTANT);
                        value_end = mark - 1u;
                        while ((value_end > value_begin) &&
                            space(source.bytes[value_end - 1u]))
                        {
                            --value_end;
                        }
                    }
                }
                if (value_end == value_begin)
                {
                    return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                }
                athena_css_declaration_t declaration;
                declaration.rule_index = rule_index;
                declaration.property_name_id = property_id;
                declaration.value_id = ATHENA_INVALID_ID16;
                declaration.flags = flags;
                status = intern(source.bytes + value_begin, value_end - value_begin,
                    false, &declaration.value_id);
                if (status == ATHENA_STATUS_SUCCESS &&
                    equal_literal(bytes(strings_[property_id]), strings_[property_id].size,
                        "font", 4u, true))
                {
                    css1_font_shorthand_parts parts;
                    if (css1_font_shorthand(source.bytes + value_begin,
                        value_end - value_begin, parts))
                    {
                        uint16_t family_id = ATHENA_INVALID_ID16;
                        status = intern(source.bytes + value_begin + parts.family_begin,
                            parts.family_size, false, &family_id);
                    }
                }
                if (status == ATHENA_STATUS_SUCCESS &&
                    equal_literal(bytes(strings_[property_id]), strings_[property_id].size,
                        "background", 10u, true))
                {
                    status = css1_background_intern(source.bytes + value_begin,
                        value_end - value_begin);
                }
                if (status == ATHENA_STATUS_SUCCESS)
                {
                    status = declarations_.push_back(declaration);
                }
                if (status != ATHENA_STATUS_SUCCESS)
                {
                    return status;
                }
                ++rules_[rule_index].declaration_count;
                if (source.bytes[cursor] == (uint8_t)'}')
                {
                    ++cursor;
                    closed = true;
                    break;
                }
                ++cursor;
            }
            if (!closed)
            {
                return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
        }
        if (media_depth != 0u) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
        return ATHENA_STATUS_SUCCESS;
    }

    athena_status_t semantic_builder::sort_css_lookup() ATHENA_NOEXCEPT
    {
        for (uint16_t index = 1u; index < lookup_.size(); ++index)
        {
            const athena_css_lookup_t value = lookup_[index];
            uint16_t position = index;
            while (position != 0u)
            {
                const athena_css_lookup_t& previous = lookup_[position - 1u];
                const int order = compare_ids(previous.string_id, value.string_id);
                if ((order < 0) ||
                    ((order == 0) && ((previous.kind < value.kind) ||
                     ((previous.kind == value.kind) &&
                      ((previous.rule_index < value.rule_index) ||
                       ((previous.rule_index == value.rule_index) &&
                        previous.part_index <= value.part_index))))))
                {
                    break;
                }
                lookup_[position] = previous;
                --position;
            }
            lookup_[position] = value;
        }
        return ATHENA_STATUS_SUCCESS;
    }

    athena_status_t semantic_builder::finish() ATHENA_NOEXCEPT
    {
        if ((html_profile_ == ATHENA_HTML_PROFILE_HTML_1_0) &&
            !html1_unique_anchor_names()) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
        athena_status_t status = sort_css_lookup();
        if (status != ATHENA_STATUS_SUCCESS)
        {
            return status;
        }
        status = remap_.resize(strings_.size());
        if (status == ATHENA_STATUS_SUCCESS)
        {
            status = sorted_strings_.resize(strings_.size());
        }
        if (status != ATHENA_STATUS_SUCCESS)
        {
            return status;
        }
        for (uint16_t index = 0u; index < string_lookup_.size(); ++index)
        {
            const string_lookup_entry& entry = string_lookup_[index];
            remap_[entry.id] = index;
            string_lookup_[index].id = index;
            sorted_strings_[index].offset = entry.offset;
            sorted_strings_[index].size = entry.size;
            sorted_strings_[index].reserved = 0u;
        }
        for (uint16_t index = 0u; index < strings_.size(); ++index)
        {
            strings_[index] = sorted_strings_[index];
        }
        for (uint16_t index = 0u; index < nodes_.size(); ++index)
        {
            if (nodes_[index].name_id != ATHENA_INVALID_ID16)
            {
                nodes_[index].name_id = remap_[nodes_[index].name_id];
            }
            if (nodes_[index].text_id != ATHENA_INVALID_ID16)
            {
                nodes_[index].text_id = remap_[nodes_[index].text_id];
            }
        }
        for (uint16_t index = 0u; index < attributes_.size(); ++index)
        {
            attributes_[index].name_id = remap_[attributes_[index].name_id];
            attributes_[index].value_id = remap_[attributes_[index].value_id];
        }
        for (uint16_t index = 0u; index < doctypes_.size(); ++index)
        {
            doctypes_[index].public_id = remap_[doctypes_[index].public_id];
            doctypes_[index].system_id = remap_[doctypes_[index].system_id];
        }
        for (uint16_t index = 0u; index < rules_.size(); ++index)
        {
            rules_[index].selector_text_id = remap_[rules_[index].selector_text_id];
        }
        for (uint16_t index = 0u; index < parts_.size(); ++index)
        {
            if (parts_[index].tag_name_id != ATHENA_INVALID_ID16)
            {
                parts_[index].tag_name_id = remap_[parts_[index].tag_name_id];
            }
            if (parts_[index].id_name_id != ATHENA_INVALID_ID16)
            {
                parts_[index].id_name_id = remap_[parts_[index].id_name_id];
            }
        }
        for (uint16_t index = 0u; index < classes_.size(); ++index)
        {
            classes_[index] = remap_[classes_[index]];
        }
        for (uint16_t index = 0u; index < declarations_.size(); ++index)
        {
            declarations_[index].property_name_id =
                remap_[declarations_[index].property_name_id];
            declarations_[index].value_id = remap_[declarations_[index].value_id];
        }
        for (uint16_t index = 0u; index < lookup_.size(); ++index)
        {
            lookup_[index].string_id = remap_[lookup_[index].string_id];
        }
        for (uint16_t index = 0u; index < attributes_.size(); ++index)
        {
            const athena_dom_attribute_t& attribute = attributes_[index];
            const athena_interned_string_t& name = strings_[attribute.name_id];
            const athena_interned_string_t& value = strings_[attribute.value_id];
            if (!equal_literal(bytes(name), name.size, "id", 2u) || (value.size == 0u))
            {
                continue;
            }
            athena_dom_id_lookup_t entry;
            entry.string_id = attribute.value_id;
            entry.node_index = attribute.node_index;
            uint16_t position = id_lookup_.size();
            status = id_lookup_.push_back(entry);
            if (status != ATHENA_STATUS_SUCCESS)
            {
                return status;
            }
            while (position != 0u)
            {
                const athena_dom_id_lookup_t& previous = id_lookup_[position - 1u];
                if ((previous.string_id < entry.string_id) ||
                    ((previous.string_id == entry.string_id) &&
                     previous.node_index < entry.node_index))
                {
                    break;
                }
                id_lookup_[position] = previous;
                --position;
            }
            id_lookup_[position] = entry;
        }
        return ATHENA_STATUS_SUCCESS;
    }

    template<typename T>
    athena_status_t semantic_builder::add_records(section_storage& sections,
        uint16_t id, const athena::vector<T>& values) ATHENA_NOEXCEPT
    {
        const uint32_t bytes = (uint32_t)sizeof(T) * values.size();
        athena_status_t status = sections.add(id, 0u, (uint16_t)sizeof(T), bytes,
            values.size(), values.size() != 0u ? 1u : 0u,
            (uint16_t)ATHENA_ALIGNOF(T));
        if (status != ATHENA_STATUS_SUCCESS)
        {
            return status;
        }
        if (bytes != 0u)
        {
            const uint16_t index = sections.find(id);
            status = sections.assign(index, bytes, (uint16_t)ATHENA_ALIGNOF(T));
            if (status != ATHENA_STATUS_SUCCESS)
            {
                return status;
            }
            memcpy(const_cast<void*>(sections.items[index].data), values.data(), bytes);
        }
        return ATHENA_STATUS_SUCCESS;
    }

    template<typename T>
    athena_status_t semantic_builder::add_stream(semantic_chunk_output& output,
        section_storage& sections, uint16_t id, const athena::vector<T>& values,
        uint32_t chunk_bytes, bool byte_range) ATHENA_NOEXCEPT
    {
        return output.add_section(sections, id, (uint16_t)sizeof(T), values.size(),
            (uint16_t)ATHENA_ALIGNOF(T), values.data(),
            (uint32_t)sizeof(T) * values.size(), chunk_bytes, byte_range);
    }

    athena_status_t semantic_builder::attach_stream(semantic_chunk_output& output,
        section_storage& sections, uint32_t chunk_bytes) ATHENA_NOEXCEPT
    {
        athena_status_t status = add_stream(output, sections,
            ATHENA_PACKAGE_SECTION_DOM, nodes_, chunk_bytes, false);
        if (status == ATHENA_STATUS_SUCCESS) status = add_stream(output, sections,
            ATHENA_PACKAGE_SECTION_CSS, rules_, chunk_bytes, false);
        if (status == ATHENA_STATUS_SUCCESS) status = output.add_section(sections,
            ATHENA_PACKAGE_SECTION_STRINGS, 1u, 0u, 1u, pool_.data(), pool_.size(),
            chunk_bytes, true);
        if (status == ATHENA_STATUS_SUCCESS) status = add_stream(output, sections,
            ATHENA_PACKAGE_SECTION_STRING_TABLE, strings_, chunk_bytes, false);
        if (status == ATHENA_STATUS_SUCCESS) status = add_stream(output, sections,
            ATHENA_PACKAGE_SECTION_DOM_ATTRIBUTES, attributes_, chunk_bytes, false);
        if (status == ATHENA_STATUS_SUCCESS) status = add_stream(output, sections,
            ATHENA_PACKAGE_SECTION_CSS_SELECTOR_PARTS, parts_, chunk_bytes, false);
        if (status == ATHENA_STATUS_SUCCESS) status = add_stream(output, sections,
            ATHENA_PACKAGE_SECTION_CSS_DECLARATIONS, declarations_, chunk_bytes, false);
        if (status == ATHENA_STATUS_SUCCESS) status = add_stream(output, sections,
            ATHENA_PACKAGE_SECTION_CSS_LOOKUP, lookup_, chunk_bytes, false);
        if (status == ATHENA_STATUS_SUCCESS) status = add_stream(output, sections,
            ATHENA_PACKAGE_SECTION_DOM_ID_LOOKUP, id_lookup_, chunk_bytes, false);
        if (status == ATHENA_STATUS_SUCCESS && doctypes_.size() != 0u)
            status = add_stream(output, sections, ATHENA_PACKAGE_SECTION_DOM_DOCTYPE,
                doctypes_, chunk_bytes, false);
        if (status == ATHENA_STATUS_SUCCESS) status = add_stream(output, sections,
            ATHENA_PACKAGE_SECTION_CSS_CLASS_NAMES, classes_, chunk_bytes, false);
        if (status == ATHENA_STATUS_SUCCESS)
        {
            status = add_records(sections, ATHENA_PACKAGE_SECTION_CHUNK_DIRECTORY,
                output.chunks);
        }
        return status;
    }

    athena_status_t semantic_builder::attach(section_storage& sections)
        ATHENA_NOEXCEPT
    {
        athena_status_t status = add_records(sections, ATHENA_PACKAGE_SECTION_DOM,
            nodes_);
        if (status == ATHENA_STATUS_SUCCESS) status = add_records(sections,
            ATHENA_PACKAGE_SECTION_CSS, rules_);
        if (status == ATHENA_STATUS_SUCCESS) status = add_records(sections,
            ATHENA_PACKAGE_SECTION_STRING_TABLE, strings_);
        if (status == ATHENA_STATUS_SUCCESS) status = add_records(sections,
            ATHENA_PACKAGE_SECTION_DOM_ATTRIBUTES, attributes_);
        if (status == ATHENA_STATUS_SUCCESS) status = add_records(sections,
            ATHENA_PACKAGE_SECTION_DOM_ID_LOOKUP, id_lookup_);
        if (status == ATHENA_STATUS_SUCCESS && doctypes_.size() != 0u)
            status = add_records(sections, ATHENA_PACKAGE_SECTION_DOM_DOCTYPE, doctypes_);
        if (status == ATHENA_STATUS_SUCCESS) status = add_records(sections,
            ATHENA_PACKAGE_SECTION_CSS_SELECTOR_PARTS, parts_);
        if (status == ATHENA_STATUS_SUCCESS) status = add_records(sections,
            ATHENA_PACKAGE_SECTION_CSS_DECLARATIONS, declarations_);
        if (status == ATHENA_STATUS_SUCCESS) status = add_records(sections,
            ATHENA_PACKAGE_SECTION_CSS_LOOKUP, lookup_);
        if (status == ATHENA_STATUS_SUCCESS) status = add_records(sections,
            ATHENA_PACKAGE_SECTION_CSS_CLASS_NAMES, classes_);
        if (status != ATHENA_STATUS_SUCCESS)
        {
            return status;
        }
        uint16_t stride = 1u;
        uint16_t count = 0u;
        uint16_t chunks = 0u;
        uint16_t flags = 0u;
        uint32_t stored_bytes = 0u;
        byte_layout(pool_.size(), stride, stored_bytes, count, chunks, flags);
        status = sections.add(ATHENA_PACKAGE_SECTION_STRINGS, flags, stride,
            stored_bytes, count, chunks, 1u);
        if ((status == ATHENA_STATUS_SUCCESS) && (stored_bytes != 0u))
        {
            const uint16_t index = sections.find(ATHENA_PACKAGE_SECTION_STRINGS);
            status = sections.assign(index, stored_bytes, 1u);
            if (status == ATHENA_STATUS_SUCCESS)
            {
                memcpy(const_cast<void*>(sections.items[index].data), pool_.data(),
                    pool_.size());
            }
        }
        return status;
    }

    athena_status_t semantic_builder::build(const source_collection& sources,
        const document_collection& documents, section_storage& sections,
        semantic_chunk_output* stream, uint32_t chunk_bytes) ATHENA_NOEXCEPT
    {
        if (!ready_)
        {
            return ATHENA_STATUS_OUT_OF_MEMORY;
        }
        memset(css_parsed_, 0, sizeof(css_parsed_));
        css_sources_ = &sources;
        if (css1_cascade_ != 0u)
        {
            const athena_status_t import_status = parse_css_imports(sources);
            if (import_status != ATHENA_STATUS_SUCCESS) return import_status;
        }
        for (uint16_t index = 0u; index < sources.items.size(); ++index)
        {
            const source_file& source = sources.items[index];
            athena_status_t status = ATHENA_STATUS_SUCCESS;
            if ((source.kind == ATHENA_SOURCE_KIND_HTML) ||
                (source.kind == ATHENA_SOURCE_KIND_RML))
            {
                uint16_t document_id = ATHENA_INVALID_ID16;
                for (uint16_t mapping = 0u; mapping < documents.sources.size(); ++mapping)
                {
                    if (documents.sources[mapping].source_index == index)
                    {
                        document_id = documents.sources[mapping].document_id;
                        break;
                    }
                }
                if (document_id == ATHENA_INVALID_ID16)
                {
                    return ATHENA_STATUS_INVALID_ARGUMENT;
                }
                status = parse_html(source, document_id, index);
            }
            else if ((source.kind == ATHENA_SOURCE_KIND_CSS) ||
                (source.kind == ATHENA_SOURCE_KIND_RCSS))
            {
                if (css1_cascade_ != 0u && css_parsed_[index] != 0u) continue;
                status = parse_css(source, index);
            }
            if (status != ATHENA_STATUS_SUCCESS)
            {
                fprintf(stderr, "athena_bake: semantic source %s: %s\n",
                    source.logical_path, athena_status_string(status));
                return status;
            }
        }
        const athena_status_t status = finish();
        if (status != ATHENA_STATUS_SUCCESS)
        {
            return status;
        }
        athena_status_t attach_status = stream != 0 ?
            attach_stream(*stream, sections, chunk_bytes) : attach(sections);
        if (attach_status == ATHENA_STATUS_SUCCESS &&
            (html5_comments_ || html5_document_nodes_))
        {
            const uint16_t dom = sections.find(ATHENA_PACKAGE_SECTION_DOM);
            if (dom == sections.items.size()) return ATHENA_STATUS_INVALID_STATE;
            sections.items[dom].section.version = html5_document_nodes_ ?
                ATHENA_PACKAGE_SECTION_DOM_VERSION_3 : ATHENA_PACKAGE_SECTION_DOM_VERSION_2;
        }
        return attach_status;
    }

    class resource_sidecar
    {
    public:
        explicit resource_sidecar(athena::memory_resource& memory) ATHENA_NOEXCEPT
            : memory_(&memory), data_(0), size_(0u)
        {
        }

        ~resource_sidecar() ATHENA_NOEXCEPT
        {
            free_block(*memory_, data_, size_, 4u);
        }

        athena_status_t build(source_collection& sources) ATHENA_NOEXCEPT
        {
            uint32_t payload_size = 0u;
            uint16_t resource_count = 0u;
            for (uint16_t index = 0u; index < sources.items.size(); ++index)
            {
                const source_file& source = sources.items[index];
                if (source.resource_mode == ATHENA_RESOURCE_MODE_EXTERNAL_BAKED)
                {
                    if (payload_size > 0xFFFFFFFFu - source.byte_size)
                    {
                        return ATHENA_STATUS_OUT_OF_MEMORY;
                    }
                    payload_size += source.byte_size;
                    ++resource_count;
                }
            }
            if (resource_count == 0u)
            {
                return ATHENA_STATUS_SUCCESS;
            }
            if (payload_size > 0xFFFFFFFFu - 16u)
            {
                return ATHENA_STATUS_OUT_OF_MEMORY;
            }
            size_ = 16u + payload_size;
            data_ = memory_->allocate(size_, 4u);
            if (data_ == 0)
            {
                size_ = 0u;
                return ATHENA_STATUS_OUT_OF_MEMORY;
            }
            memset(data_, 0, size_);
            athena_resource_file_header_t* header =
                static_cast<athena_resource_file_header_t*>(data_);
            header->magic[0] = (uint8_t)'A';
            header->magic[1] = (uint8_t)'T';
            header->magic[2] = (uint8_t)'H';
            header->magic[3] = (uint8_t)'R';
            header->format_version = 1u;
            header->resource_count = resource_count;
            header->payload_size = payload_size;
            uint8_t* payload = static_cast<uint8_t*>(data_) + 16u;
            uint32_t cursor = 0u;
            for (uint16_t index = 0u; index < sources.items.size(); ++index)
            {
                source_file& source = sources.items[index];
                if (source.resource_mode != ATHENA_RESOURCE_MODE_EXTERNAL_BAKED)
                {
                    continue;
                }
                source.baked_offset = 16u + cursor;
                if (source.byte_size != 0u)
                {
                    memcpy(payload + cursor, source.bytes, source.byte_size);
                }
                cursor += source.byte_size;
            }
            return ATHENA_STATUS_SUCCESS;
        }

        const void* data() const ATHENA_NOEXCEPT
        {
            return data_;
        }

        uint32_t size() const ATHENA_NOEXCEPT
        {
            return size_;
        }

    private:
        athena::memory_resource* memory_;
        void* data_;
        uint32_t size_;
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

    bool same_string(const char* left, uint16_t left_size,
        const char* right, uint16_t right_size) ATHENA_NOEXCEPT
    {
        return (left_size == right_size) &&
            (memcmp(left, right, left_size) == 0);
    }

    uint32_t document_name_offset(const source_collection& sources,
        const document_collection& documents, uint16_t document_index)
        ATHENA_NOEXCEPT
    {
        const document_entry& document = documents.items[document_index];
        uint32_t offset = 0u;
        for (uint16_t index = 0u; index < sources.items.size(); ++index)
        {
            const source_file& source = sources.items[index];
            if (same_string(source.logical_path, source.path_size,
                    document.name, document.record.name_size))
            {
                return offset;
            }
            offset += (uint32_t)source.path_size + 1u;
        }
        for (uint16_t index = 0u; index < document_index; ++index)
        {
            const document_entry& previous = documents.items[index];
            bool shared_with_source = false;
            for (uint16_t source = 0u; source < sources.items.size(); ++source)
            {
                if (same_string(previous.name, previous.record.name_size,
                        sources.items[source].logical_path,
                        sources.items[source].path_size))
                {
                    shared_with_source = true;
                    break;
                }
            }
            if (shared_with_source)
            {
                continue;
            }
            if (same_string(previous.name, previous.record.name_size,
                    document.name, document.record.name_size))
            {
                return offset;
            }
            offset += (uint32_t)previous.record.name_size + 1u;
        }
        return offset;
    }

    bool source_is_embedded(const source_file& source, bool debug_maps,
        bool runtime_sources) ATHENA_NOEXCEPT
    {
        if ((source.resource_mode == ATHENA_RESOURCE_MODE_EXTERNAL_BAKED) ||
            (source.resource_mode == ATHENA_RESOURCE_MODE_EXTERNAL_RUNTIME))
        {
            return false;
        }
        return (source.resource_mode == ATHENA_RESOURCE_MODE_EMBEDDED) ||
            debug_maps || runtime_sources;
    }

    class layout_builder
    {
        friend class paint_builder;
        friend class zoom_builder;

    public:
        struct dimension
        {
            float value;
            uint8_t kind;
        };

    private:
        struct computed_style
        {
            dimension width;
            dimension height;
            dimension parent_width;
            dimension parent_height;
            float padding[4];
            int16_t padding_q4[4];
            int16_t parent_padding_q4[4];
            uint16_t border_width_q4[4];
            uint16_t parent_border_width_q4[4];
            uint32_t border_colors[4];
            uint32_t parent_border_colors[4];
            float margin[4];
            int16_t margin_q4[4];
            int16_t parent_margin_q4[4];
            float offset_x;
            float offset_y;
            float content_offset_y;
            uint32_t background;
            uint32_t color;
            uint32_t parent_background;
            uint32_t parent_color;
            uint16_t color_rule;
            uint16_t color_declaration;
            uint16_t color_ids;
            uint16_t color_classes;
            uint16_t color_tags;
            uint16_t color_flags;
            uint16_t font_size;
            uint16_t font_size_q4;
            uint16_t parent_font_size_q4;
            uint16_t parent_font_weight;
            uint16_t line_height_q4;
            uint16_t line_height_number_q8;
            uint16_t parent_line_height_q4;
            uint16_t parent_line_height_number_q8;
            float font_size_exact;
            float parent_font_size_exact;
            float line_height_ratio;
            float parent_line_height_ratio;
            uint16_t font_family_id;
            uint16_t font_weight;
            uint16_t font_style;
            uint16_t font_variant;
            uint16_t background_image;
            uint16_t background_repeat;
            uint16_t background_position_flags;
            int16_t background_position_x_q4;
            int16_t background_position_y_q4;
            int16_t word_spacing_q4;
            int16_t letter_spacing_q4;
            int16_t parent_word_spacing_q4;
            int16_t parent_letter_spacing_q4;
            uint16_t text_decoration;
            uint16_t parent_text_decoration;
            uint16_t text_transform;
            uint16_t parent_text_transform;
            int16_t text_indent_q4;
            int16_t parent_text_indent_q4;
            uint16_t text_indent_flags;
            uint16_t parent_text_indent_flags;
            int16_t vertical_align_q4;
            int16_t parent_vertical_align_q4;
            uint16_t vertical_align_kind;
            uint16_t parent_vertical_align_kind;
            uint8_t margin_flags;
            uint8_t parent_margin_flags;
            uint8_t padding_flags;
            uint8_t parent_padding_flags;
            uint8_t border_solid_flags;
            uint8_t parent_border_solid_flags;
            uint8_t border_styles[4];
            uint8_t parent_border_styles[4];
            uint8_t border_color_flags;
            uint8_t parent_border_color_flags;
            uint8_t display;
            uint8_t parent_display;
            uint8_t float_mode;
            uint8_t clear_mode;
            uint8_t parent_float;
            uint8_t parent_clear;
            uint8_t list_type;
            uint8_t list_position;
            uint16_t list_image;
            uint16_t list_image_resource;
            uint8_t parent_list_type;
            uint8_t parent_list_position;
            uint16_t parent_list_image;
            uint16_t parent_list_image_resource;
            uint8_t position_absolute;
            uint8_t overflow_hidden;
            uint8_t preserve_space;
            uint8_t parent_preserve_space;
            uint8_t text_align;
            uint8_t parent_text_align;
            uint8_t nowrap;
            uint8_t parent_nowrap;
            uint8_t css1_profile;
            uint8_t css1_color_profile;
            uint8_t css1_background_profile;
            uint8_t css1_spacing_profile;
            uint8_t css1_decoration_profile;
            uint8_t css1_transform_profile;
            uint8_t css1_align_profile;
            uint8_t css1_indent_profile;
            uint8_t css1_vertical_align_profile;
            uint8_t css1_margin_profile;
            uint8_t css1_padding_profile;
            uint8_t css1_border_profile;
            uint8_t css1_border_color_profile;
            uint8_t css1_border_style_profile;
            uint8_t css1_border_shorthand_profile;
            uint8_t css1_display_profile;
            uint8_t css1_float_profile;
            uint8_t css1_list_style_profile;
            uint8_t css1_box_size_profile;
            uint8_t css1_white_space_profile;
            uint8_t line_height_kind;
            uint8_t line_height_relative;
            uint8_t parent_line_height_kind;
        };

        struct priority
        {
            uint16_t ids;
            uint16_t classes;
            uint16_t tags;
            uint16_t order;
            uint8_t important;
        };

        struct frame
        {
            computed_style style;
            uint16_t box_index;
            float left;
            float right;
            float flow_left;
            float flow_right;
            float float_left;
            float float_right;
            float float_left_bottom;
            float float_right_bottom;
            float cursor_x;
            float cursor_y;
            float line_height;
            float line_base_height;
            float line_above;
            float line_below;
            float vertical_raise;
            float previous_margin_bottom;
            uint8_t pending_space;
            uint8_t vertical_box;
            uint16_t line_first_glyph;
        };

        struct image_request
        {
            uint16_t box_index;
            uint16_t string_id;
            uint16_t resource_index;
            uint16_t flags;
        };

        struct list_image_request
        {
            float x;
            float y;
            uint16_t box_index;
            uint16_t string_id;
            uint16_t resource_index;
            uint16_t reserved;
        };

        struct vertical_glyph
        {
            uint16_t line_height_q4;
            uint8_t kind;
            uint8_t reserved;
        };

        struct html32_geometry
        {
            float x;
            float width;
            float height;
            float content_offset_y;
            uint16_t node_index;
            uint16_t row;
            uint16_t column;
            uint16_t rowspan;
            uint16_t colspan;
            uint8_t flags;
            uint8_t group;
        };

        athena::vector<html32_geometry> html32_geometry_;
        athena::vector<athena_layout_box_t> boxes_;
        athena::vector<image_request> image_requests_;
        athena::vector<uint16_t> clip_requests_;
        athena::vector<athena_layout_text_t> texts_;
        athena::vector<athena_layout_glyph_t> glyphs_;
        athena::vector<athena_css1_font_t> fonts_;
        athena::vector<athena_css1_font_size_t> font_sizes_;
        athena::vector<athena_css1_line_height_t> line_heights_;
        athena::vector<athena_css1_color_t> colors_;
        athena::vector<athena_css1_background_t> backgrounds_;
        athena::vector<athena_css1_text_spacing_t> spacings_;
        athena::vector<athena_css1_text_decoration_t> decorations_;
        athena::vector<athena_css1_text_transform_t> transforms_;
        athena::vector<athena_css1_text_align_t> aligns_;
        athena::vector<athena_css1_text_indent_t> indents_;
        athena::vector<athena_css1_vertical_align_t> verticals_;
        athena::vector<athena_css1_margin_t> margins_;
        athena::vector<athena_css1_padding_t> paddings_;
        athena::vector<athena_css1_border_width_t> borders_;
        athena::vector<athena_css1_border_color_t> border_colors_;
        athena::vector<athena_css1_border_style_t> border_styles_;
        athena::vector<athena_css1_display_t> displays_;
        athena::vector<athena_css1_float_t> floats_;
        athena::vector<athena_css1_list_style_t> list_styles_;
        athena::vector<athena_css1_box_size_t> box_sizes_;
        athena::vector<athena_css1_white_space_t> white_spaces_;
        athena::vector<athena_css1_cascade_t> cascades_;
        athena::vector<list_image_request> list_image_requests_;
        athena::vector<vertical_glyph> vertical_glyphs_;
        athena::vector<uint16_t> box_map_;
        athena::vector<uint16_t> candidates_;
        athena::vector<uint32_t> word_;
        athena_layout_profile_t profile_;
        frame frames_[256];
        uint16_t depth_;
        uint8_t html50_controls_;
        uint8_t css1_font_;
        uint8_t css1_color_;
        uint8_t css1_background_;
        uint8_t css1_spacing_;
        uint8_t css1_decoration_;
        uint8_t css1_transform_;
        uint8_t css1_align_;
        uint8_t css1_indent_;
        uint8_t css1_vertical_align_;
        uint8_t css1_margin_;
        uint8_t css1_padding_;
        uint8_t css1_border_;
        uint8_t css1_border_color_;
        uint8_t css1_border_style_;
        uint8_t css1_border_shorthand_;
        uint8_t css1_display_;
        uint8_t css1_float_;
        uint8_t css1_list_style_;
        uint8_t css1_box_size_;
        uint8_t css1_white_space_;
        uint8_t css1_cascade_;
        uint16_t hidden_subtree_end_;
        bool ready_;

        static bool string_equal(const semantic_builder& semantic, uint16_t id,
            const char* text) ATHENA_NOEXCEPT;
        static uint16_t find_bytes(const semantic_builder& semantic,
            const uint8_t* data, uint32_t size, bool fold) ATHENA_NOEXCEPT;
        static uint16_t find_string(const semantic_builder& semantic,
            const char* text, bool fold = false) ATHENA_NOEXCEPT;
        static bool is_tag(const semantic_builder& semantic,
            const athena_dom_node_t& node, const char* name) ATHENA_NOEXCEPT;
        static uint16_t attribute(const semantic_builder& semantic,
            const athena_dom_node_t& node, const char* name) ATHENA_NOEXCEPT;
        static bool class_has(const semantic_builder& semantic, uint16_t value_id,
            uint16_t class_id) ATHENA_NOEXCEPT;
        static bool match_part(const semantic_builder& semantic,
            const athena_css_selector_part_t& part, uint16_t node_index)
            ATHENA_NOEXCEPT;
        static bool match_rule(const semantic_builder& semantic,
            const athena_css_rule_t& rule, uint16_t node_index) ATHENA_NOEXCEPT;
        static athena_status_t gather_rules(const semantic_builder& semantic,
            uint16_t node_index, athena::vector<uint16_t>& candidates) ATHENA_NOEXCEPT;
        static priority rule_priority(const semantic_builder& semantic,
            const athena_css_rule_t& rule, const athena_css_declaration_t& declaration)
            ATHENA_NOEXCEPT;
        static bool better(priority value, priority current) ATHENA_NOEXCEPT;
        static float html20_number(const semantic_builder& semantic,
            const athena_dom_node_t& node, const char* name, float fallback)
            ATHENA_NOEXCEPT;
        static bool html20_type(const semantic_builder& semantic,
            const athena_dom_node_t& node, const char* type) ATHENA_NOEXCEPT;
        static bool html20_hidden(const semantic_builder& semantic,
            const athena_dom_node_t& node) ATHENA_NOEXCEPT;
        bool html20_input_checked(const semantic_builder& semantic,
            const athena_dom_node_t& node) ATHENA_NOEXCEPT;
        uint16_t html20_selected_text(const semantic_builder& semantic,
            const athena_dom_node_t& node) ATHENA_NOEXCEPT;
        const html32_geometry* html32_geometry_find(uint16_t node_index) const ATHENA_NOEXCEPT;
        athena_status_t html32_push_geometry(const html32_geometry& geometry)
            ATHENA_NOEXCEPT;
        athena_status_t html32_measure_table(const semantic_builder& semantic,
            uint16_t table_index, float parent_width, uint16_t font_size)
            ATHENA_NOEXCEPT;
        static float html32_text_width(const semantic_builder& semantic,
            const athena_dom_node_t& cell, uint16_t font_size, bool longest_word)
            ATHENA_NOEXCEPT;
        static uint16_t html32_font_metric(int16_t value, uint16_t base)
            ATHENA_NOEXCEPT;
        void html32_presentation(const semantic_builder& semantic,
            const athena_dom_node_t& node, computed_style& style, float parent_width,
            const computed_style* parent_style) ATHENA_NOEXCEPT;
        computed_style default_style(const semantic_builder& semantic,
            const athena_dom_node_t& node, uint16_t font_size,
            float parent_width = 640.0f, const computed_style* parent_style = 0)
            ATHENA_NOEXCEPT;
        static athena_status_t html1_image(const semantic_builder& semantic,
            const source_collection& sources, const athena_dom_node_t& node,
            computed_style& style, uint16_t* resource_index) ATHENA_NOEXCEPT;
        static athena_status_t apply_declaration(const semantic_builder& semantic,
            const athena_css_declaration_t& declaration, computed_style& style,
            priority* priorities) ATHENA_NOEXCEPT;
        static athena_status_t apply_rules(const semantic_builder& semantic,
            uint16_t node_index, athena::vector<uint16_t>& candidates,
            computed_style& style, priority* priorities) ATHENA_NOEXCEPT;
        static athena_status_t parse_dimension(const semantic_builder& semantic,
            uint16_t string_id, bool percent_allowed, dimension& output)
            ATHENA_NOEXCEPT;
        static athena_status_t parse_box(const semantic_builder& semantic,
            uint16_t string_id, float* output) ATHENA_NOEXCEPT;
        static athena_status_t parse_color(const semantic_builder& semantic,
            uint16_t string_id, uint32_t& output) ATHENA_NOEXCEPT;
        static athena_status_t css1_color_value(const semantic_builder& semantic,
            uint16_t string_id, bool allow_transparent, uint32_t& output) ATHENA_NOEXCEPT;
        static uint8_t css1_background_position_atom(const uint8_t* data, uint32_t size,
            const computed_style& style, int16_t& value, uint16_t& percent) ATHENA_NOEXCEPT;
        static bool css1_background_position_pair(const uint8_t* first, uint32_t first_size,
            const uint8_t* second, uint32_t second_size, const computed_style& style,
            int16_t& x, int16_t& y, uint16_t& flags) ATHENA_NOEXCEPT;
        static bool css1_background_position_value(const uint8_t* data, uint32_t size,
            const computed_style& style, int16_t& x, int16_t& y, uint16_t& flags) ATHENA_NOEXCEPT;
        static bool css1_background_shorthand(const semantic_builder& semantic,
            const athena_css_declaration_t& declaration, const computed_style& style,
            computed_style& expanded) ATHENA_NOEXCEPT;
        static bool css1_font_size_value(const semantic_builder& semantic,
            uint16_t string_id, const computed_style& style, uint16_t& size_q4,
            float& size_exact) ATHENA_NOEXCEPT;
        static bool css1_font_size_data(const uint8_t* data, uint32_t size,
            uint16_t parent_size_q4, float parent_size_exact, uint16_t& size_q4,
            float& size_exact) ATHENA_NOEXCEPT;
        static bool css1_decoration_data(const semantic_builder& semantic, uint16_t string_id,
            uint16_t parent, uint16_t& flags) ATHENA_NOEXCEPT;
        static bool css1_transform_data(const semantic_builder& semantic, uint16_t string_id,
            uint16_t parent, uint16_t& flags) ATHENA_NOEXCEPT;
        static uint32_t css1_transform_codepoint(uint32_t codepoint, uint16_t flags,
            uint8_t word_start) ATHENA_NOEXCEPT;
        static bool css1_align_data(const semantic_builder& semantic, uint16_t string_id,
            uint8_t parent, uint8_t& align) ATHENA_NOEXCEPT;
        static bool css1_indent_data(const semantic_builder& semantic,
            const athena_css_declaration_t& declaration, const computed_style& style,
            int16_t& value, uint16_t& flags) ATHENA_NOEXCEPT;
        static bool css1_vertical_align_data(const semantic_builder& semantic,
            const athena_css_declaration_t& declaration, const computed_style& style,
            int16_t& value, uint16_t& kind) ATHENA_NOEXCEPT;
        static float css1_vertical_raise(const computed_style& style) ATHENA_NOEXCEPT;
        static bool css1_margin_data(const semantic_builder& semantic, uint16_t string_id,
            const computed_style& style, int16_t* values, uint8_t& flags) ATHENA_NOEXCEPT;
        static float css1_margin_side(const computed_style& style, uint8_t side,
            float parent_width) ATHENA_NOEXCEPT;
        static bool css1_padding_data(const semantic_builder& semantic, uint16_t string_id,
            const computed_style& style, int16_t* values, uint8_t& flags) ATHENA_NOEXCEPT;
        static float css1_padding_side(const computed_style& style, uint8_t side,
            float parent_width) ATHENA_NOEXCEPT;
        static bool css1_border_width_atom(const uint8_t* data, uint32_t size,
            const computed_style& style, uint16_t& value) ATHENA_NOEXCEPT;
        static bool css1_border_width_data(const semantic_builder& semantic, uint16_t string_id,
            const computed_style& style, uint16_t* values) ATHENA_NOEXCEPT;
        static bool css1_border_style_atom(const uint8_t* data, uint32_t size,
            uint8_t& value) ATHENA_NOEXCEPT;
        static bool css1_border_style_data(const semantic_builder& semantic, uint16_t string_id,
            const computed_style& style, uint8_t* styles) ATHENA_NOEXCEPT;
        static bool css1_border_color_atom(const uint8_t* data, uint32_t size,
            const computed_style& style, uint32_t& color) ATHENA_NOEXCEPT;
        static bool css1_border_shorthand_data(const semantic_builder& semantic, uint16_t string_id,
            const computed_style& style, uint16_t* widths, uint8_t* styles,
            uint32_t* colors, uint8_t& color_flags) ATHENA_NOEXCEPT;
        static bool css1_border_color_data(const semantic_builder& semantic, uint16_t string_id,
            const computed_style& style, uint32_t* colors) ATHENA_NOEXCEPT;
        static float css1_border_side(const computed_style& style, uint8_t side) ATHENA_NOEXCEPT;
        static float css1_float_auto_width(const semantic_builder& semantic,
            const athena_dom_node_t& node, const computed_style& style) ATHENA_NOEXCEPT;
        static bool css1_list_type_atom(const uint8_t* data, uint32_t size,
            uint8_t& type) ATHENA_NOEXCEPT;
        static bool css1_list_shorthand(const semantic_builder& semantic,
            const athena_css_declaration_t& declaration, const computed_style& style,
            computed_style& expanded) ATHENA_NOEXCEPT;
        static bool css1_box_dimension_data(const uint8_t* data, uint32_t size,
            bool percent_allowed, const computed_style& style, dimension& output) ATHENA_NOEXCEPT;
        static bool css1_line_height_data(const uint8_t* data, uint32_t size,
            const computed_style& style, computed_style& output) ATHENA_NOEXCEPT;
        static void css1_line_height_refresh(computed_style& style) ATHENA_NOEXCEPT;
        static float width_of(const computed_style& style, float parent_width)
            ATHENA_NOEXCEPT;
        static float height_of(const computed_style& style, float parent_width) ATHENA_NOEXCEPT;

        athena_status_t start_box(const semantic_builder& semantic,
            const athena_dom_node_t& node, const computed_style& style,
            uint16_t node_index) ATHENA_NOEXCEPT;
        athena_status_t close_box(const computed_style& style) ATHENA_NOEXCEPT;
        athena_status_t align_line(frame& current, uint8_t justify) ATHENA_NOEXCEPT;
        uint16_t line_depth() const ATHENA_NOEXCEPT;
        void vertical_line_add(frame& line, float raise, float own_height) ATHENA_NOEXCEPT;
        void vertical_line_finish(frame& line) ATHENA_NOEXCEPT;
        athena_status_t new_line(uint8_t wrapped = 1u) ATHENA_NOEXCEPT;
        athena_status_t append_run(const semantic_builder& semantic,
            const athena_dom_node_t& node, const computed_style& style,
            uint16_t node_index = ATHENA_INVALID_ID16) ATHENA_NOEXCEPT;
        athena_status_t append_marker(const semantic_builder& semantic,
            const athena_dom_node_t& node, const computed_style& style,
            uint16_t node_index, uint16_t ordinal) ATHENA_NOEXCEPT;
        athena_status_t append_word(const semantic_builder& semantic,
            const athena_dom_node_t& node, const computed_style& style,
            uint16_t node_index = ATHENA_INVALID_ID16) ATHENA_NOEXCEPT;
        athena_status_t html20_control_text(const semantic_builder& semantic,
            const athena_dom_node_t& node, const computed_style& style)
            ATHENA_NOEXCEPT;
        athena_status_t append_pre_word(const semantic_builder& semantic,
            const athena_dom_node_t& node, const computed_style& style)
            ATHENA_NOEXCEPT;
        athena_status_t append_text(const semantic_builder& semantic,
            const athena_dom_node_t& node, const computed_style& style)
            ATHENA_NOEXCEPT;
        athena_status_t append_glyph(uint32_t codepoint, uint16_t font_size,
            uint16_t flags) ATHENA_NOEXCEPT;
        athena_status_t add_records(section_storage& sections, uint16_t id,
            const void* data, uint16_t stride, uint16_t count, uint16_t alignment)
            ATHENA_NOEXCEPT;

    public:
        static uint16_t css1_image_resource(const source_collection& sources,
            const semantic_builder& semantic, uint16_t string_id,
            athena_status_t& status) ATHENA_NOEXCEPT;

        explicit layout_builder(athena::memory_resource& memory) ATHENA_NOEXCEPT
            : html32_geometry_(memory), boxes_(memory), image_requests_(memory), clip_requests_(memory),
              texts_(memory), glyphs_(memory), fonts_(memory), font_sizes_(memory),
              line_heights_(memory), colors_(memory), backgrounds_(memory), spacings_(memory),
              decorations_(memory), transforms_(memory), aligns_(memory), indents_(memory),
              verticals_(memory), margins_(memory), paddings_(memory), borders_(memory),
              border_colors_(memory), border_styles_(memory), displays_(memory), floats_(memory),
              list_styles_(memory), box_sizes_(memory), white_spaces_(memory), cascades_(memory),
              list_image_requests_(memory),
              vertical_glyphs_(memory), box_map_(memory), candidates_(memory), word_(memory), depth_(0u),
              html50_controls_(0u), css1_font_(0u), css1_color_(0u),
              css1_background_(0u), css1_spacing_(0u), css1_decoration_(0u), css1_transform_(0u),
              css1_align_(0u), css1_indent_(0u), css1_vertical_align_(0u), css1_margin_(0u),
              css1_padding_(0u), css1_border_(0u), css1_border_color_(0u),
              css1_border_style_(0u), css1_border_shorthand_(0u), css1_display_(0u),
              css1_float_(0u), css1_list_style_(0u), css1_box_size_(0u), css1_white_space_(0u),
              css1_cascade_(0u), hidden_subtree_end_(0u), ready_(false)
        {
            memset(&profile_, 0, sizeof(profile_));
            ready_ = html32_geometry_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                boxes_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                image_requests_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                clip_requests_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                texts_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                glyphs_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                fonts_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                font_sizes_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                line_heights_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                colors_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                backgrounds_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                spacings_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                decorations_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                transforms_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                aligns_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                indents_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                verticals_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                margins_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                paddings_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                borders_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                border_colors_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                border_styles_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                displays_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                floats_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                list_styles_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                box_sizes_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                white_spaces_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                cascades_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                list_image_requests_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                vertical_glyphs_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                box_map_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                candidates_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                word_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                html32_geometry_.reserve(32u) == ATHENA_STATUS_SUCCESS &&
                boxes_.reserve(64u) == ATHENA_STATUS_SUCCESS &&
                image_requests_.reserve(16u) == ATHENA_STATUS_SUCCESS &&
                list_image_requests_.reserve(16u) == ATHENA_STATUS_SUCCESS &&
                clip_requests_.reserve(16u) == ATHENA_STATUS_SUCCESS &&
                texts_.reserve(64u) == ATHENA_STATUS_SUCCESS &&
                glyphs_.reserve(256u) == ATHENA_STATUS_SUCCESS &&
                vertical_glyphs_.reserve(256u) == ATHENA_STATUS_SUCCESS &&
                box_map_.reserve(64u) == ATHENA_STATUS_SUCCESS &&
                candidates_.reserve(32u) == ATHENA_STATUS_SUCCESS &&
                word_.reserve(64u) == ATHENA_STATUS_SUCCESS;
        }

        void set_html50_controls(uint8_t enabled) ATHENA_NOEXCEPT
        {
            html50_controls_ = enabled;
        }

        void set_css1_font(uint8_t enabled) ATHENA_NOEXCEPT
        {
            css1_font_ = enabled;
        }

        void set_css1_color(uint8_t enabled) ATHENA_NOEXCEPT
        {
            css1_color_ = enabled;
        }

        void set_css1_background(uint8_t enabled) ATHENA_NOEXCEPT
        {
            css1_background_ = enabled;
        }

        void set_css1_spacing(uint8_t enabled) ATHENA_NOEXCEPT
        {
            css1_spacing_ = enabled;
        }

        void set_css1_decoration(uint8_t enabled) ATHENA_NOEXCEPT
        {
            css1_decoration_ = enabled;
        }

        void set_css1_transform(uint8_t enabled) ATHENA_NOEXCEPT
        {
            css1_transform_ = enabled;
        }

        void set_css1_align(uint8_t enabled) ATHENA_NOEXCEPT
        {
            css1_align_ = enabled;
        }

        void set_css1_indent(uint8_t enabled) ATHENA_NOEXCEPT
        {
            css1_indent_ = enabled;
        }

        void set_css1_vertical_align(uint8_t enabled) ATHENA_NOEXCEPT
        {
            css1_vertical_align_ = enabled;
        }

        void set_css1_margin(uint8_t enabled) ATHENA_NOEXCEPT
        {
            css1_margin_ = enabled;
        }

        void set_css1_padding(uint8_t enabled) ATHENA_NOEXCEPT
        {
            css1_padding_ = enabled;
        }

        void set_css1_border(uint8_t enabled) ATHENA_NOEXCEPT
        {
            css1_border_ = enabled;
        }

        void set_css1_border_color(uint8_t enabled) ATHENA_NOEXCEPT
        {
            css1_border_color_ = enabled;
        }

        void set_css1_border_style(uint8_t enabled) ATHENA_NOEXCEPT
        {
            css1_border_style_ = enabled;
        }

        void set_css1_border_shorthand(uint8_t enabled) ATHENA_NOEXCEPT
        {
            css1_border_shorthand_ = enabled;
        }

        void set_css1_display(uint8_t enabled) ATHENA_NOEXCEPT
        {
            css1_display_ = enabled;
        }

        void set_css1_float(uint8_t enabled) ATHENA_NOEXCEPT
        {
            css1_float_ = enabled;
        }

        void set_css1_list_style(uint8_t enabled) ATHENA_NOEXCEPT
        {
            css1_list_style_ = enabled;
        }

        void set_css1_box_size(uint8_t enabled) ATHENA_NOEXCEPT
        {
            css1_box_size_ = enabled;
        }

        void set_css1_white_space(uint8_t enabled) ATHENA_NOEXCEPT
        {
            css1_white_space_ = enabled;
        }

        void set_css1_cascade(uint8_t enabled) ATHENA_NOEXCEPT
        {
            css1_cascade_ = enabled;
        }

        bool ready() const ATHENA_NOEXCEPT
        {
            return ready_;
        }

        void reset() ATHENA_NOEXCEPT
        {
            html32_geometry_.clear();
            boxes_.clear();
            image_requests_.clear();
            clip_requests_.clear();
            texts_.clear();
            glyphs_.clear();
            fonts_.clear();
            font_sizes_.clear();
            line_heights_.clear();
            colors_.clear();
            backgrounds_.clear();
            spacings_.clear();
            decorations_.clear();
            transforms_.clear();
            aligns_.clear();
            indents_.clear();
            verticals_.clear();
            margins_.clear();
            paddings_.clear();
            borders_.clear();
            border_colors_.clear();
            border_styles_.clear();
            displays_.clear();
            floats_.clear();
            list_styles_.clear();
            box_sizes_.clear();
            white_spaces_.clear();
            cascades_.clear();
            list_image_requests_.clear();
            vertical_glyphs_.clear();
            box_map_.clear();
            candidates_.clear();
            word_.clear();
            depth_ = 0u;
            hidden_subtree_end_ = 0u;
        }

        athena_status_t build(const semantic_builder& semantic,
            const source_collection& sources, uint16_t viewport_width,
            uint16_t viewport_height, uint16_t font_size) ATHENA_NOEXCEPT;
        athena_status_t attach(section_storage& sections) ATHENA_NOEXCEPT;
    };

    bool layout_builder::string_equal(const semantic_builder& semantic, uint16_t id,
        const char* text) ATHENA_NOEXCEPT
    {
        if (id == ATHENA_INVALID_ID16)
        {
            return false;
        }
        const athena_interned_string_t& string = semantic.strings_[id];
        const size_t size = strlen(text);
        return string.size == size && memcmp(semantic.pool_.data() + string.offset,
            text, size) == 0;
    }

    uint16_t layout_builder::find_bytes(const semantic_builder& semantic, const uint8_t* data,
        uint32_t size, bool fold) ATHENA_NOEXCEPT
    {
        uint32_t left = 0u;
        uint32_t right = semantic.string_lookup_.size();
        while (left < right)
        {
            const uint32_t middle = left + (right - left) / 2u;
            const semantic_builder::string_lookup_entry& entry =
                semantic.string_lookup_[(uint16_t)middle];
            const uint8_t* bytes = semantic.pool_.data() + entry.offset;
            const uint32_t count = entry.size < size ? entry.size : size;
            int order = 0;
            for (uint32_t index = 0u; index < count; ++index)
            {
                const uint8_t a = bytes[index];
                uint8_t b = data[index];
                if (fold && b >= (uint8_t)'A' && b <= (uint8_t)'Z')
                {
                    b = (uint8_t)(b + 32u);
                }
                if (a != b)
                {
                    order = a < b ? -1 : 1;
                    break;
                }
            }
            if (order == 0)
            {
                order = entry.size < size ? -1 : (entry.size > size ? 1 : 0);
            }
            if (order < 0)
            {
                left = middle + 1u;
            }
            else
            {
                right = middle;
            }
        }
        if (left != semantic.string_lookup_.size())
        {
            const semantic_builder::string_lookup_entry& entry =
                semantic.string_lookup_[(uint16_t)left];
            const uint8_t* bytes = semantic.pool_.data() + entry.offset;
            if (entry.size == size)
            {
                bool equal = true;
                for (uint32_t index = 0u; index < size; ++index)
                {
                    uint8_t b = data[index];
                    if (fold && b >= (uint8_t)'A' && b <= (uint8_t)'Z')
                    {
                        b = (uint8_t)(b + 32u);
                    }
                    if (bytes[index] != b)
                    {
                        equal = false;
                        break;
                    }
                }
                if (equal)
                {
                    return entry.id;
                }
            }
        }
        return ATHENA_INVALID_ID16;
    }

    uint16_t layout_builder::find_string(const semantic_builder& semantic,
        const char* text, bool fold) ATHENA_NOEXCEPT
    {
        return layout_builder::find_bytes(semantic, (const uint8_t*)text,
            (uint32_t)strlen(text), fold);
    }

    bool layout_builder::is_tag(const semantic_builder& semantic,
        const athena_dom_node_t& node, const char* name) ATHENA_NOEXCEPT
    {
        return string_equal(semantic, node.name_id, name);
    }

    uint16_t layout_builder::attribute(const semantic_builder& semantic,
        const athena_dom_node_t& node, const char* name) ATHENA_NOEXCEPT
    {
        const uint16_t name_id = find_string(semantic, name, true);
        if (name_id == ATHENA_INVALID_ID16)
        {
            return ATHENA_INVALID_ID16;
        }
        uint16_t left = 0u;
        uint16_t right = node.attribute_count;
        while (left < right)
        {
            const uint16_t middle = (uint16_t)(left + (right - left) / 2u);
            const athena_dom_attribute_t& attribute =
                semantic.attributes_[node.first_attribute + middle];
            if (attribute.name_id < name_id)
            {
                left = (uint16_t)(middle + 1u);
            }
            else
            {
                right = middle;
            }
        }
        return left != node.attribute_count &&
            semantic.attributes_[node.first_attribute + left].name_id == name_id ?
            semantic.attributes_[node.first_attribute + left].value_id :
            (uint16_t)ATHENA_INVALID_ID16;
    }

    bool layout_space(uint8_t value) ATHENA_NOEXCEPT;

    bool layout_builder::class_has(const semantic_builder& semantic,
        uint16_t value_id, uint16_t class_id) ATHENA_NOEXCEPT
    {
        if ((value_id == ATHENA_INVALID_ID16) || (class_id == ATHENA_INVALID_ID16))
        {
            return false;
        }
        const athena_interned_string_t& value = semantic.strings_[value_id];
        const uint8_t* bytes = semantic.pool_.data() + value.offset;
        uint32_t cursor = 0u;
        while (cursor < value.size)
        {
            while ((cursor < value.size) && layout_space(bytes[cursor]))
            {
                ++cursor;
            }
            const uint32_t begin = cursor;
            while ((cursor < value.size) && (bytes[cursor] != (uint8_t)' ') &&
                (bytes[cursor] != (uint8_t)'\t') && (bytes[cursor] != (uint8_t)'\r') &&
                (bytes[cursor] != (uint8_t)'\n') && (bytes[cursor] != (uint8_t)'\f'))
            {
                ++cursor;
            }
            if ((cursor != begin) &&
                (layout_builder::find_bytes(semantic, bytes + begin, cursor - begin, false) ==
                    class_id))
            {
                return true;
            }
        }
        return false;
    }

    bool layout_builder::match_part(const semantic_builder& semantic,
        const athena_css_selector_part_t& part, uint16_t node_index) ATHENA_NOEXCEPT
    {
        const athena_dom_node_t& node = semantic.nodes_[node_index];
        if ((node.flags & ATHENA_DOM_NODE_KIND_MASK) != ATHENA_DOM_NODE_ELEMENT)
        {
            return false;
        }
        if ((part.tag_name_id != ATHENA_INVALID_ID16) &&
            (part.tag_name_id != node.name_id))
        {
            return false;
        }
        if ((part.id_name_id != ATHENA_INVALID_ID16) &&
            (attribute(semantic, node, "id") != part.id_name_id))
        {
            return false;
        }
        const uint16_t class_value = attribute(semantic, node, "class");
        for (uint16_t index = 0u; index < part.class_count; ++index)
        {
            if (!class_has(semantic, class_value, semantic.classes_[part.first_class + index]))
            {
                return false;
            }
        }
        return true;
    }

    bool layout_builder::match_rule(const semantic_builder& semantic,
        const athena_css_rule_t& rule, uint16_t node_index) ATHENA_NOEXCEPT
    {
        for (uint16_t first = 0u; first < rule.part_count;)
        {
            uint16_t end = (uint16_t)(first + 1u);
            while (end < rule.part_count &&
                (semantic.parts_[rule.first_part + end].flags & ATHENA_CSS_SELECTOR_GROUP_START) == 0u)
                ++end;
            uint16_t current = node_index;
            bool matched = true;
            for (uint16_t offset = 0u; offset < end - first; ++offset)
            {
                const uint16_t part_index = (uint16_t)(end - offset - 1u);
                const athena_css_selector_part_t& part =
                    semantic.parts_[rule.first_part + part_index];
                if (offset != 0u)
                {
                    bool found = false;
                    while (current != ATHENA_INVALID_ID16)
                    {
                        current = semantic.nodes_[current].parent;
                        if ((current != ATHENA_INVALID_ID16) &&
                            match_part(semantic, part, current))
                        {
                            found = true;
                            break;
                        }
                    }
                    if (!found)
                    {
                        matched = false;
                        break;
                    }
                }
                else if (!match_part(semantic, part, current))
                {
                    matched = false;
                    break;
                }
            }
            if (matched) return true;
            first = end;
        }
        return false;
    }

    athena_status_t layout_builder::gather_rules(const semantic_builder& semantic,
        uint16_t node_index, athena::vector<uint16_t>& candidates) ATHENA_NOEXCEPT
    {
        const athena_status_t resize_status = candidates.resize(0u);
        if (resize_status != ATHENA_STATUS_SUCCESS)
        {
            return resize_status;
        }
        const athena_dom_node_t& node = semantic.nodes_[node_index];
        for (uint16_t index = 0u; index < semantic.rules_.size(); ++index)
        {
            const athena_css_rule_t& rule = semantic.rules_[index];
            const athena_css_selector_part_t& part =
                semantic.parts_[rule.first_part + rule.part_count - 1u];
            bool grouped = false;
            for (uint16_t part_index = 1u; part_index < rule.part_count; ++part_index)
                if ((semantic.parts_[rule.first_part + part_index].flags &
                    ATHENA_CSS_SELECTOR_GROUP_START) != 0u) grouped = true;
            if (grouped)
            {
                bool duplicate = false;
                for (uint16_t candidate = 0u; candidate < candidates.size(); ++candidate)
                    if (candidates[candidate] == index) duplicate = true;
                if (!duplicate)
                {
                    const athena_status_t status = candidates.push_back(index);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
                continue;
            }
            uint16_t string_id = ATHENA_INVALID_ID16;
            uint16_t kind = 0u;
            if (part.id_name_id != ATHENA_INVALID_ID16)
            {
                string_id = part.id_name_id;
                kind = ATHENA_CSS_LOOKUP_ID;
            }
            else if (part.class_count != 0u)
            {
                string_id = semantic.classes_[part.first_class];
                kind = ATHENA_CSS_LOOKUP_CLASS;
            }
            else if (part.tag_name_id != ATHENA_INVALID_ID16)
            {
                string_id = part.tag_name_id;
                kind = ATHENA_CSS_LOOKUP_TAG;
            }
            if (string_id == ATHENA_INVALID_ID16)
            {
                (void)candidates.push_back(index);
                continue;
            }
            if (((kind == ATHENA_CSS_LOOKUP_ID) &&
                 (attribute(semantic, node, "id") != string_id)) ||
                ((kind == ATHENA_CSS_LOOKUP_CLASS) &&
                 !class_has(semantic, attribute(semantic, node, "class"), string_id)) ||
                ((kind == ATHENA_CSS_LOOKUP_TAG) && (node.name_id != string_id)))
            {
                continue;
            }
            uint32_t left = 0u;
            uint32_t right = semantic.lookup_.size();
            while (left < right)
            {
                const uint32_t middle = left + (right - left) / 2u;
                const athena_css_lookup_t& lookup = semantic.lookup_[(uint16_t)middle];
                if ((lookup.string_id < string_id) ||
                    ((lookup.string_id == string_id) && (lookup.kind < kind)))
                {
                    left = middle + 1u;
                }
                else
                {
                    right = middle;
                }
            }
            while ((left < semantic.lookup_.size()) &&
                (semantic.lookup_[(uint16_t)left].string_id == string_id) &&
                (semantic.lookup_[(uint16_t)left].kind == kind))
            {
                const athena_css_lookup_t& lookup = semantic.lookup_[(uint16_t)left];
                if (lookup.part_index + 1u == semantic.rules_[lookup.rule_index].part_count)
                {
                    bool duplicate = false;
                    for (uint16_t candidate = 0u; candidate < candidates.size(); ++candidate)
                    {
                        if (candidates[candidate] == lookup.rule_index)
                        {
                            duplicate = true;
                            break;
                        }
                    }
                    if (!duplicate)
                    {
                        const athena_status_t status = candidates.push_back(
                            lookup.rule_index);
                        if (status != ATHENA_STATUS_SUCCESS)
                        {
                            return status;
                        }
                    }
                }
                ++left;
            }
        }
        return ATHENA_STATUS_SUCCESS;
    }

    layout_builder::priority layout_builder::rule_priority(
        const semantic_builder& semantic, const athena_css_rule_t& rule,
        const athena_css_declaration_t& declaration) ATHENA_NOEXCEPT
    {
        priority result;
        memset(&result, 0, sizeof(result));
        for (uint16_t first = 0u; first < rule.part_count;)
        {
            uint16_t end = (uint16_t)(first + 1u);
            while (end < rule.part_count &&
                (semantic.parts_[rule.first_part + end].flags & ATHENA_CSS_SELECTOR_GROUP_START) == 0u)
                ++end;
            priority group;
            memset(&group, 0, sizeof(group));
            for (uint16_t index = first; index < end; ++index)
            {
                const athena_css_selector_part_t& part = semantic.parts_[rule.first_part + index];
                group.ids += part.id_name_id != ATHENA_INVALID_ID16 ? 1u : 0u;
                group.classes = (uint16_t)(group.classes + part.class_count);
                group.tags += part.tag_name_id != ATHENA_INVALID_ID16 ? 1u : 0u;
            }
            if (better(group, result))
            {
                result.ids = group.ids;
                result.classes = group.classes;
                result.tags = group.tags;
            }
            first = end;
        }
        result.order = declaration.rule_index;
        result.important = (declaration.flags & ATHENA_CSS_DECLARATION_IMPORTANT) != 0u ?
            1u : 0u;
        return result;
    }

    bool layout_builder::better(priority value, priority current) ATHENA_NOEXCEPT
    {
        if (value.important != current.important)
        {
            return value.important > current.important;
        }
        if (value.ids != current.ids)
        {
            return value.ids > current.ids;
        }
        if (value.classes != current.classes)
        {
            return value.classes > current.classes;
        }
        if (value.tags != current.tags)
        {
            return value.tags > current.tags;
        }
        return value.order >= current.order;
    }

    float layout_builder::html20_number(const semantic_builder& semantic,
        const athena_dom_node_t& node,
        const char* name, float fallback) ATHENA_NOEXCEPT
    {
        const uint16_t id = attribute(semantic, node, name);
        if (id == ATHENA_INVALID_ID16) return fallback;
        const athena_interned_string_t& string = semantic.strings_[id];
        const uint8_t* data = semantic.bytes(string);
        float value = 0.0f;
        for (uint16_t index = 0u; index < string.size; ++index)
        {
            if (data[index] < (uint8_t)'0' || data[index] > (uint8_t)'9') return fallback;
            value = value * 10.0f + (float)(data[index] - (uint8_t)'0');
        }
        return value;
    }

    bool layout_builder::html20_type(const semantic_builder& semantic,
        const athena_dom_node_t& node,
        const char* type) ATHENA_NOEXCEPT
    {
        const uint16_t id = attribute(semantic, node, "type");
        if (id == ATHENA_INVALID_ID16) return strcmp(type, "text") == 0;
        const athena_interned_string_t& value = semantic.strings_[id];
        const uint32_t size = (uint32_t)strlen(type);
        if (value.size != size) return false;
        const uint8_t* data = semantic.bytes(value);
        for (uint32_t index = 0u; index < size; ++index)
        {
            uint8_t folded = data[index];
            if (folded >= (uint8_t)'A' && folded <= (uint8_t)'Z')
                folded = (uint8_t)(folded + 32u);
            if (folded != (uint8_t)type[index]) return false;
        }
        return true;
    }

    bool layout_builder::html20_hidden(const semantic_builder& semantic,
        const athena_dom_node_t& node)
        ATHENA_NOEXCEPT
    {
        return html20_type(semantic, node, "hidden");
    }

    bool layout_builder::html20_input_checked(const semantic_builder& semantic,
        const athena_dom_node_t& node)
        ATHENA_NOEXCEPT
    {
        if (attribute(semantic, node, "checked") != ATHENA_INVALID_ID16) return true;
        if (html50_controls_ != 0u) return false;
        if (!html20_type(semantic, node, "radio")) return false;
        const uint16_t input_index = (uint16_t)(&node - semantic.nodes_.data());
        uint16_t form_index = input_index;
        while (semantic.nodes_[form_index].parent != ATHENA_INVALID_ID16)
        {
            form_index = semantic.nodes_[form_index].parent;
            const athena_dom_node_t& parent = semantic.nodes_[form_index];
            if ((parent.flags & ATHENA_DOM_NODE_KIND_MASK) == ATHENA_DOM_NODE_DOCUMENT)
                return false;
            if (is_tag(semantic, parent, "form")) break;
        }
        const athena_dom_node_t& form = semantic.nodes_[form_index];
        const uint16_t name = attribute(semantic, node, "name");
        uint16_t first = ATHENA_INVALID_ID16;
        bool has_checked = false;
        for (uint16_t index = (uint16_t)(form_index + 1u); index < form.subtree_end; ++index)
        {
            const athena_dom_node_t& candidate = semantic.nodes_[index];
            if (!is_tag(semantic, candidate, "input") ||
                !html20_type(semantic, candidate, "radio") ||
                attribute(semantic, candidate, "name") != name) continue;
            if (first == ATHENA_INVALID_ID16) first = index;
            if (attribute(semantic, candidate, "checked") != ATHENA_INVALID_ID16)
                has_checked = true;
        }
        return !has_checked && first == input_index;
    }

    uint16_t layout_builder::html20_selected_text(const semantic_builder& semantic,
        const athena_dom_node_t& node) ATHENA_NOEXCEPT
    {
        if (is_tag(semantic, node, "input"))
        {
            const uint16_t value = attribute(semantic, node, "value");
            if (html20_type(semantic, node, "text") ||
                html20_type(semantic, node, "password")) return value;
            if ((html50_controls_ != 0u) && !html20_type(semantic, node, "checkbox") &&
                !html20_type(semantic, node, "radio") && !html20_type(semantic, node, "image") &&
                !html20_type(semantic, node, "hidden") && !html20_type(semantic, node, "file") &&
                !html20_type(semantic, node, "submit") && !html20_type(semantic, node, "reset") &&
                !html20_type(semantic, node, "button")) return value;
            if (html20_type(semantic, node, "submit") ||
                html20_type(semantic, node, "reset") ||
                html20_type(semantic, node, "button"))
                return value != ATHENA_INVALID_ID16 ? value :
                    attribute(semantic, node, "type");
            return ATHENA_INVALID_ID16;
        }
        if ((html50_controls_ != 0u) && is_tag(semantic, node, "button"))
        {
            if (node.first_child != ATHENA_INVALID_ID16)
                return semantic.nodes_[node.first_child].text_id;
            return attribute(semantic, node, "value");
        }
        if (!is_tag(semantic, node, "select")) return ATHENA_INVALID_ID16;
        uint16_t first = ATHENA_INVALID_ID16;
        uint16_t first_selected = ATHENA_INVALID_ID16;
        for (uint16_t index = node.first_child; index != ATHENA_INVALID_ID16;
            index = semantic.nodes_[index].next_sibling)
        {
            const athena_dom_node_t& option = semantic.nodes_[index];
            if (!is_tag(semantic, option, "option"))
            {
                if ((html50_controls_ == 0u &&
                    semantic.html_profile() != ATHENA_HTML_PROFILE_HTML_4_01) ||
                    !is_tag(semantic, option, "optgroup")) continue;
                for (uint16_t nested = option.first_child; nested != ATHENA_INVALID_ID16;
                    nested = semantic.nodes_[nested].next_sibling)
                {
                    const athena_dom_node_t& entry = semantic.nodes_[nested];
                    if (!is_tag(semantic, entry, "option")) continue;
                    if (first == ATHENA_INVALID_ID16) first = nested;
                    if ((html50_controls_ != 0u || first_selected == ATHENA_INVALID_ID16) &&
                        attribute(semantic, entry, "selected") != ATHENA_INVALID_ID16)
                        first_selected = nested;
                }
                continue;
            }
            if (first == ATHENA_INVALID_ID16) first = index;
            if ((html50_controls_ != 0u || first_selected == ATHENA_INVALID_ID16) &&
                attribute(semantic, option, "selected") != ATHENA_INVALID_ID16)
                first_selected = index;
        }
        const uint16_t selected = first_selected != ATHENA_INVALID_ID16 ? first_selected : first;
        if (selected == ATHENA_INVALID_ID16) return ATHENA_INVALID_ID16;
        const athena_dom_node_t& option = semantic.nodes_[selected];
        if (option.first_child != ATHENA_INVALID_ID16)
            return semantic.nodes_[option.first_child].text_id;
        return attribute(semantic, option, "value");
    }

    const layout_builder::html32_geometry* layout_builder::html32_geometry_find(
        uint16_t node_index) const ATHENA_NOEXCEPT
    {
        uint16_t left = 0u;
        uint16_t right = html32_geometry_.size();
        while (left < right)
        {
            const uint16_t middle = (uint16_t)(left + (right - left) / 2u);
            const uint16_t value = html32_geometry_[middle].node_index;
            if (value < node_index) left = (uint16_t)(middle + 1u);
            else right = middle;
        }
        return left < html32_geometry_.size() &&
            html32_geometry_[left].node_index == node_index ? &html32_geometry_[left] : 0;
    }

    athena_status_t layout_builder::html32_push_geometry(
        const html32_geometry& geometry) ATHENA_NOEXCEPT
    {
        uint16_t position = html32_geometry_.size();
        const athena_status_t status = html32_geometry_.push_back(geometry);
        if (status != ATHENA_STATUS_SUCCESS) return status;
        while (position != 0u &&
            html32_geometry_[position - 1u].node_index > geometry.node_index)
        {
            html32_geometry_[position] = html32_geometry_[position - 1u];
            --position;
        }
        html32_geometry_[position] = geometry;
        return ATHENA_STATUS_SUCCESS;
    }

    float layout_builder::html32_text_width(const semantic_builder& semantic,
        const athena_dom_node_t& cell, uint16_t font_size, bool longest_word)
        ATHENA_NOEXCEPT
    {
        uint32_t total = 0u;
        uint32_t longest = 0u;
        for (uint16_t index = cell.subtree_end > 0u ?
            (uint16_t)(&cell - semantic.nodes_.data() + 1u) : 0u;
            index < cell.subtree_end; ++index)
        {
            const athena_dom_node_t& node = semantic.nodes_[index];
            if (node.text_id == ATHENA_INVALID_ID16) continue;
            const athena_interned_string_t& string = semantic.strings_[node.text_id];
            const uint8_t* data = semantic.bytes(string);
            uint32_t current = 0u;
            for (uint16_t part = 0u; part < string.size; ++part)
            {
                if ((data[part] & 0xC0u) == 0x80u) continue;
                const bool whitespace = data[part] == 0x20u || data[part] == 0x09u ||
                    data[part] == 0x0Au || data[part] == 0x0Du || data[part] == 0x0Cu;
                if (whitespace)
                {
                    if (current > longest) longest = current;
                    current = 0u;
                }
                else
                {
                    ++current;
                }
                ++total;
            }
            if (current > longest) longest = current;
        }
        return (float)(longest_word ? longest : total) * (float)font_size * 0.5f;
    }

    uint16_t layout_builder::html32_font_metric(int16_t value, uint16_t base)
        ATHENA_NOEXCEPT
    {
        static const uint16_t sizes[] = {10u, 12u, 14u, 16u, 20u, 24u, 32u};
        uint8_t index = 0u;
        while (index + 1u < 7u && sizes[index + 1u] <= base) ++index;
        const int16_t selected = (int16_t)index + value;
        if (selected <= 0) return sizes[0];
        if (selected >= 7) return sizes[6];
        return sizes[selected];
    }

    athena_status_t layout_builder::html32_measure_table(const semantic_builder& semantic,
        uint16_t table_index, float parent_width, uint16_t font_size) ATHENA_NOEXCEPT
    {
        if (html32_geometry_find(table_index) != 0) return ATHENA_STATUS_SUCCESS;
        const athena_dom_node_t& table = semantic.nodes_[table_index];
        const float border = html20_number(semantic, table, "border", 0.0f);
        const float spacing = html20_number(semantic, table, "cellspacing", 2.0f);
        const float padding = html20_number(semantic, table, "cellpadding", 1.0f);
        uint16_t remaining[256];
        float widths[256];
        float row_heights[256];
        uint16_t row_nodes[256];
        memset(remaining, 0, sizeof(remaining));
        memset(widths, 0, sizeof(widths));
        memset(row_heights, 0, sizeof(row_heights));
        memset(row_nodes, 0, sizeof(row_nodes));
        html32_geometry table_geometry;
        memset(&table_geometry, 0, sizeof(table_geometry));
        table_geometry.node_index = table_index;
        table_geometry.rowspan = 1u;
        table_geometry.colspan = 1u;
        athena_status_t status = html32_push_geometry(table_geometry);
        if (status != ATHENA_STATUS_SUCCESS) return status;
        uint16_t rows = 0u;
        uint16_t columns = 0u;
        float caption_height = 0.0f;
        uint8_t next_group = 0u;
        for (uint16_t child = table.first_child; child != ATHENA_INVALID_ID16;
            child = semantic.nodes_[child].next_sibling)
        {
            const athena_dom_node_t& node = semantic.nodes_[child];
            if (is_tag(semantic, node, "caption"))
            {
                caption_height = (float)font_size;
                html32_geometry caption;
                memset(&caption, 0, sizeof(caption));
                caption.node_index = child;
                caption.height = caption_height;
                caption.rowspan = 1u;
                caption.colspan = 1u;
                caption.flags = string_equal(semantic, attribute(semantic, node, "align"),
                    "bottom") ? 1u : 0u;
                status = html32_push_geometry(caption);
                if (status != ATHENA_STATUS_SUCCESS) return status;
                continue;
            }
            uint16_t row_node_index = child;
            const uint8_t group = semantic.html_profile() == ATHENA_HTML_PROFILE_HTML_4_01 ?
                ++next_group : 0u;
            const bool section_rows = is_tag(semantic, node, "thead") ||
                is_tag(semantic, node, "tbody") || is_tag(semantic, node, "tfoot");
            if (section_rows) row_node_index = node.first_child;
            while (row_node_index != ATHENA_INVALID_ID16)
            {
                const athena_dom_node_t& row_node = semantic.nodes_[row_node_index];
                if (is_tag(semantic, row_node, "tr"))
                {
                    if (rows == 255u) return ATHENA_STATUS_OUT_OF_MEMORY;
                    ++rows;
                    row_nodes[rows] = row_node_index;
                    html32_geometry row_geometry;
                    memset(&row_geometry, 0, sizeof(row_geometry));
                    row_geometry.node_index = row_node_index;
                    row_geometry.row = rows;
                    row_geometry.rowspan = 1u;
                    row_geometry.colspan = 1u;
                    row_geometry.group = group;
                    status = html32_push_geometry(row_geometry);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                    for (uint16_t cell_index = row_node.first_child;
                        cell_index != ATHENA_INVALID_ID16;
                        cell_index = semantic.nodes_[cell_index].next_sibling)
                    {
                        const athena_dom_node_t& cell = semantic.nodes_[cell_index];
                        if (!is_tag(semantic, cell, "th") && !is_tag(semantic, cell, "td")) continue;
                        const uint16_t rowspan = (uint16_t)html20_number(semantic, cell, "rowspan", 1.0f);
                        const uint16_t colspan = (uint16_t)html20_number(semantic, cell, "colspan", 1.0f);
                        if (rows + rowspan - 1u > 255u || colspan == 0u)
                            return ATHENA_STATUS_OUT_OF_MEMORY;
                        uint16_t column = 0u;
                        for (;;)
                        {
                            while (column < 255u && remaining[column] != 0u) ++column;
                            uint16_t end = column;
                            while (end < column + colspan && end < 255u && remaining[end] == 0u) ++end;
                            if (end == column + colspan) break;
                            column = (uint16_t)(end + 1u);
                            if (column >= 255u) return ATHENA_STATUS_OUT_OF_MEMORY;
                        }
                        if (column + colspan > columns) columns = (uint16_t)(column + colspan);
                        html32_geometry geometry;
                        memset(&geometry, 0, sizeof(geometry));
                        geometry.node_index = cell_index;
                        geometry.row = rows;
                        geometry.column = (uint16_t)(column + 1u);
                        geometry.rowspan = rowspan;
                        geometry.colspan = colspan;
                        geometry.flags = attribute(semantic, cell, "nowrap") != ATHENA_INVALID_ID16 ? 2u : 0u;
                        geometry.group = group;
                        geometry.height = html32_text_width(semantic, cell, font_size, false) +
                            2.0f * padding;
                        status = html32_push_geometry(geometry);
                        if (status != ATHENA_STATUS_SUCCESS) return status;
                        float needed = html32_text_width(semantic, cell, font_size,
                            (geometry.flags & 2u) != 0u) + 2.0f * padding;
                        const uint16_t declared = attribute(semantic, cell, "width");
                        if (declared != ATHENA_INVALID_ID16)
                        {
                            const float declared_width = html20_number(semantic, cell, "width", 0.0f) +
                                2.0f * padding;
                            if (declared_width > needed) needed = declared_width;
                        }
                        for (uint16_t part = 0u; part < colspan; ++part)
                        {
                            remaining[column + part] = rowspan;
                            const float share = needed / (float)colspan;
                            if (widths[column + part] < share) widths[column + part] = share;
                        }
                    }
                    for (uint16_t column = 0u; column < columns; ++column)
                        if (remaining[column] != 0u) --remaining[column];
                }
                row_node_index = section_rows ? row_node.next_sibling : ATHENA_INVALID_ID16;
            }
        }
        if (columns == 0u) columns = 1u;
        float natural = 2.0f * border + spacing * (float)(columns + 1u);
        for (uint16_t column = 0u; column < columns; ++column) natural += widths[column];
        float table_width = natural;
        const uint16_t width_id = attribute(semantic, table, "width");
        float length = 0.0f;
        if (width_id != ATHENA_INVALID_ID16)
        {
            const uint8_t kind = semantic.html32_length(width_id, &length);
            if (kind == 1u) table_width = length;
            else if (kind == 2u) table_width = parent_width * length * 0.01f;
        }
        else if (table_width > parent_width) table_width = parent_width;
        float available = table_width - 2.0f * border - spacing * (float)(columns + 1u);
        if (available < 0.0f) available = 0.0f;
        float width_sum = 0.0f;
        for (uint16_t column = 0u; column < columns; ++column) width_sum += widths[column];
        const float scale = width_sum > 0.0f ? available / width_sum : 1.0f;
        for (uint16_t column = 0u; column < columns; ++column) widths[column] *= scale;
        for (uint16_t index = 0u; index < html32_geometry_.size(); ++index)
        {
            html32_geometry& geometry = html32_geometry_[index];
            if (geometry.node_index <= table_index || geometry.node_index >= table.subtree_end)
                continue;
            const athena_dom_node_t& cell = semantic.nodes_[geometry.node_index];
            if (!is_tag(semantic, cell, "th") && !is_tag(semantic, cell, "td")) continue;
            float width = geometry.colspan > 1u ? spacing * (float)(geometry.colspan - 1u) : 0.0f;
            for (uint16_t part = 0u; part < geometry.colspan; ++part)
                width += widths[geometry.column - 1u + part];
            const float text_width = width - 2.0f * padding;
            const float content_width = html32_text_width(semantic, cell, font_size, false);
            uint16_t lines = 1u;
            if ((geometry.flags & 2u) == 0u && text_width > 0.0f)
            {
                const float estimate = content_width / text_width;
                if (estimate > 65534.0f) return ATHENA_STATUS_OUT_OF_MEMORY;
                lines = (uint16_t)estimate;
                if ((float)lines * text_width < content_width) ++lines;
            }
            if (lines == 0u) lines = 1u;
            float content_height = (float)lines * (float)font_size + 2.0f * padding;
            const float declared_height = html20_number(semantic, cell, "height", 0.0f) +
                2.0f * padding;
            if (declared_height > content_height) content_height = declared_height;
            geometry.height = content_height;
        }
        for (uint16_t index = 0u; index < html32_geometry_.size(); ++index)
        {
            html32_geometry& geometry = html32_geometry_[index];
            if (geometry.node_index <= table_index || geometry.node_index >= table.subtree_end)
                continue;
            const athena_dom_node_t& node = semantic.nodes_[geometry.node_index];
            if (is_tag(semantic, node, "caption"))
            {
                geometry.width = table_width - 2.0f * border;
                continue;
            }
            if (is_tag(semantic, node, "tr"))
            {
                float height = (float)font_size + 2.0f * padding;
                for (uint16_t other = 0u; other < html32_geometry_.size(); ++other)
                {
                    const html32_geometry& cell = html32_geometry_[other];
                    if (cell.node_index <= table_index || cell.node_index >= table.subtree_end ||
                        cell.row != geometry.row || cell.node_index == geometry.node_index ||
                        cell.column == 0u) continue;
                    if (cell.height > height) height = cell.height;
                }
                row_heights[geometry.row] = height;
                geometry.height = height;
                geometry.width = table_width - 2.0f * border;
            }
        }
        if (semantic.html_profile() == ATHENA_HTML_PROFILE_HTML_4_01)
        {
            float source_y = 0.0f;
            for (uint16_t child = table.first_child; child != ATHENA_INVALID_ID16;
                child = semantic.nodes_[child].next_sibling)
            {
                const athena_dom_node_t& section = semantic.nodes_[child];
                if (!is_tag(semantic, section, "thead") && !is_tag(semantic, section, "tbody") &&
                    !is_tag(semantic, section, "tfoot")) continue;
                html32_geometry section_geometry;
                memset(&section_geometry, 0, sizeof(section_geometry));
                section_geometry.node_index = child;
                section_geometry.x = source_y;
                section_geometry.row = is_tag(semantic, section, "thead") ? 1u :
                    is_tag(semantic, section, "tbody") ? 2u : 3u;
                for (uint16_t row = section.first_child; row != ATHENA_INVALID_ID16;
                    row = semantic.nodes_[row].next_sibling)
                {
                    const html32_geometry* row_geometry = html32_geometry_find(row);
                    if (row_geometry != 0 && is_tag(semantic, semantic.nodes_[row], "tr"))
                        section_geometry.height += row_geometry->height + spacing;
                }
                source_y += section_geometry.height;
                status = html32_push_geometry(section_geometry);
                if (status != ATHENA_STATUS_SUCCESS) return status;
            }
            float target_y = 0.0f;
            for (uint8_t group = 1u; group <= 3u; ++group)
                for (uint16_t child = table.first_child; child != ATHENA_INVALID_ID16;
                    child = semantic.nodes_[child].next_sibling)
                {
                    html32_geometry* section = const_cast<html32_geometry*>(
                        html32_geometry_find(child));
                    if (section == 0 || section->row != group ||
                        (section->flags & 4u) != 0u) continue;
                    section->content_offset_y = target_y - section->x;
                    section->flags = 4u;
                    target_y += section->height;
                }
        }
        for (uint16_t index = 0u; index < html32_geometry_.size(); ++index)
        {
            html32_geometry& geometry = html32_geometry_[index];
            if (geometry.node_index <= table_index || geometry.node_index >= table.subtree_end)
                continue;
            const athena_dom_node_t& cell = semantic.nodes_[geometry.node_index];
            if (!is_tag(semantic, cell, "th") && !is_tag(semantic, cell, "td")) continue;
            if (geometry.row + geometry.rowspan - 1u > rows)
                return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            if (semantic.html_profile() == ATHENA_HTML_PROFILE_HTML_4_01)
                for (uint16_t part = 1u; part < geometry.rowspan; ++part)
                {
                    const html32_geometry* spanned = html32_geometry_find(
                        row_nodes[geometry.row + part]);
                    if (spanned == 0 || spanned->group != geometry.group)
                        return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                }
            float width = geometry.colspan > 1u ? spacing * (float)(geometry.colspan - 1u) : 0.0f;
            float height = geometry.rowspan > 1u ? spacing * (float)(geometry.rowspan - 1u) : 0.0f;
            for (uint16_t part = 0u; part < geometry.colspan; ++part)
                width += widths[geometry.column - 1u + part];
            for (uint16_t part = 0u; part < geometry.rowspan; ++part)
                height += row_heights[geometry.row + part];
            float x = spacing;
            for (uint16_t part = 1u; part < geometry.column; ++part)
                x += widths[part - 1u] + spacing;
            const float content_height = geometry.height;
            const uint16_t row = row_nodes[geometry.row];
            const uint16_t valign = attribute(semantic, cell, "valign") != ATHENA_INVALID_ID16 ?
                attribute(semantic, cell, "valign") : attribute(semantic, semantic.nodes_[row], "valign");
            float offset = 0.0f;
            if (valign == ATHENA_INVALID_ID16 ||
                string_equal(semantic, valign, "middle")) offset = (height - content_height) * 0.5f;
            else if (string_equal(semantic, valign, "bottom")) offset = height - content_height;
            if (offset < 0.0f) offset = 0.0f;
            geometry.x = x;
            geometry.width = width;
            geometry.height = height;
            geometry.content_offset_y = offset;
        }
        float table_height = caption_height + 2.0f * border + spacing * (float)(rows + 1u);
        for (uint16_t row = 1u; row <= rows; ++row) table_height += row_heights[row];
        html32_geometry* output = const_cast<html32_geometry*>(html32_geometry_find(table_index));
        output->width = table_width;
        output->height = table_height;
        return ATHENA_STATUS_SUCCESS;
    }

    void layout_builder::html32_presentation(const semantic_builder& semantic,
        const athena_dom_node_t& node, computed_style& style, float parent_width,
        const computed_style* parent_style) ATHENA_NOEXCEPT
    {
        if (parent_style != 0)
        {
            style.color = parent_style->color;
            style.text_align = parent_style->text_align;
            style.nowrap = parent_style->nowrap;
        }
        const uint16_t node_index = (uint16_t)(&node - semantic.nodes_.data());
        if (is_tag(semantic, node, "script") || is_tag(semantic, node, "style") ||
            is_tag(semantic, node, "map") || is_tag(semantic, node, "param") ||
            is_tag(semantic, node, "area") || is_tag(semantic, node, "basefont"))
        {
            style.display = 0u;
            return;
        }
        if (is_tag(semantic, node, "body"))
        {
            uint32_t color = 0u;
            const uint16_t background = attribute(semantic, node, "bgcolor");
            if (semantic.html32_color(background, &color)) style.background = color;
            const uint16_t text = attribute(semantic, node, "text");
            if (semantic.html32_color(text, &color)) style.color = color;
            style.background_image = attribute(semantic, node, "background");
        }
        if (is_tag(semantic, node, "font") || is_tag(semantic, node, "big") ||
            is_tag(semantic, node, "small"))
        {
            int16_t delta = 0;
            if (is_tag(semantic, node, "big")) delta = 1;
            else if (is_tag(semantic, node, "small")) delta = -1;
            else delta = semantic.html32_font_size(attribute(semantic, node, "size"));
            style.font_size = html32_font_metric(delta, style.font_size);
            uint32_t color = 0u;
            if (semantic.html32_color(attribute(semantic, node, "color"), &color))
                style.color = color;
        }
        if (is_tag(semantic, node, "sub")) style.content_offset_y = (float)style.font_size * 0.2f;
        if (is_tag(semantic, node, "sup")) style.content_offset_y = -(float)style.font_size * 0.2f;
        if (is_tag(semantic, node, "hr"))
        {
            style.display = ATHENA_LAYOUT_DISPLAY_BLOCK;
            style.background = 0x808080FFu;
            style.width.kind = 1u;
            style.width.value = parent_width;
            float length = 0.0f;
            const uint16_t width = attribute(semantic, node, "width");
            const uint8_t kind = semantic.html32_length(width, &length);
            if (kind == 1u) style.width.value = length;
            else if (kind == 2u) style.width.value = parent_width * length * 0.01f;
            style.height.kind = 1u;
            style.height.value = html20_number(semantic, node, "size", 2.0f);
        }
        if (is_tag(semantic, node, "img"))
        {
            if (attribute(semantic, node, "width") != ATHENA_INVALID_ID16)
            {
                style.width.kind = 1u;
                style.width.value = html20_number(semantic, node, "width", 1.0f);
            }
            if (attribute(semantic, node, "height") != ATHENA_INVALID_ID16)
            {
                style.height.kind = 1u;
                style.height.value = html20_number(semantic, node, "height", 1.0f);
            }
        }
        if (is_tag(semantic, node, "applet"))
        {
            style.width.kind = 1u;
            style.width.value = html20_number(semantic, node, "width", 0.0f);
            style.height.kind = 1u;
            style.height.value = html20_number(semantic, node, "height", 0.0f);
        }
        if (semantic.html_profile() == ATHENA_HTML_PROFILE_HTML_4_01)
        {
            if (is_tag(semantic, node, "colgroup") || is_tag(semantic, node, "col") ||
                is_tag(semantic, node, "frame"))
            {
                style.display = 0u;
                return;
            }
            if (is_tag(semantic, node, "thead") || is_tag(semantic, node, "tbody") ||
                is_tag(semantic, node, "tfoot") || is_tag(semantic, node, "fieldset"))
                style.display = ATHENA_LAYOUT_DISPLAY_BLOCK;
        }
        const html32_geometry* geometry = html32_geometry_find(node_index);
        if (geometry == 0) return;
        if (is_tag(semantic, node, "table"))
        {
            style.display = ATHENA_LAYOUT_DISPLAY_BLOCK;
            style.width.kind = 1u;
            style.width.value = geometry->width;
            style.height.kind = 1u;
            style.height.value = geometry->height;
            const float border = html20_number(semantic, node, "border", 0.0f);
            if (border > 0.0f) style.background = 0x808080FFu;
            for (uint16_t index = 0u; index < 4u; ++index) style.padding[index] = border;
            const uint16_t align = attribute(semantic, node, "align");
            if (string_equal(semantic, align, "center"))
                style.margin[3] = (parent_width - geometry->width) * 0.5f;
            else if (string_equal(semantic, align, "right"))
                style.margin[3] = parent_width - geometry->width;
            if (style.margin[3] < 0.0f) style.margin[3] = 0.0f;
            return;
        }
        if (is_tag(semantic, node, "tr"))
        {
            style.display = ATHENA_LAYOUT_DISPLAY_BLOCK;
            style.width.kind = 1u;
            style.width.value = geometry->width;
            style.height.kind = 1u;
            style.height.value = geometry->height;
            const athena_dom_node_t& row_parent = semantic.nodes_[node.parent];
            const athena_dom_node_t& row_table = is_tag(semantic, row_parent, "table") ?
                row_parent : semantic.nodes_[row_parent.parent];
            style.margin[0] = html20_number(semantic, row_table, "cellspacing", 2.0f);
            style.text_align = 0u;
            const uint16_t align = attribute(semantic, node, "align");
            if (string_equal(semantic, align, "center")) style.text_align = 1u;
            else if (string_equal(semantic, align, "right")) style.text_align = 2u;
            return;
        }
        if (is_tag(semantic, node, "caption"))
        {
            style.display = ATHENA_LAYOUT_DISPLAY_BLOCK;
            style.width.kind = 1u;
            style.width.value = geometry->width;
            style.height.kind = 1u;
            style.height.value = geometry->height;
            const uint16_t align = attribute(semantic, node, "align");
            if (string_equal(semantic, align, "center")) style.text_align = 1u;
            else if (string_equal(semantic, align, "right")) style.text_align = 2u;
            return;
        }
        if (!is_tag(semantic, node, "th") && !is_tag(semantic, node, "td")) return;
        style.display = ATHENA_LAYOUT_DISPLAY_BLOCK;
        style.width.kind = 1u;
        style.width.value = geometry->width;
        style.height.kind = 1u;
        style.height.value = geometry->height;
        style.margin[3] = geometry->x;
        style.content_offset_y = geometry->content_offset_y;
        style.nowrap = (geometry->flags & 2u) != 0u ? 1u : 0u;
        const athena_dom_node_t& row = semantic.nodes_[node.parent];
        const athena_dom_node_t& section = semantic.nodes_[row.parent];
        const athena_dom_node_t& table = is_tag(semantic, section, "table") ? section :
            semantic.nodes_[section.parent];
        for (uint16_t index = 0u; index < 4u; ++index)
            style.padding[index] = html20_number(semantic, table, "cellpadding", 1.0f);
        if (html20_number(semantic, table, "border", 0.0f) > 0.0f)
            style.background = 0xFFFFFFFFu;
        const uint16_t align = attribute(semantic, node, "align");
        if (string_equal(semantic, align, "left")) style.text_align = 0u;
        else if (string_equal(semantic, align, "center")) style.text_align = 1u;
        else if (string_equal(semantic, align, "right")) style.text_align = 2u;
        else if (is_tag(semantic, node, "th") &&
            attribute(semantic, row, "align") == ATHENA_INVALID_ID16) style.text_align = 1u;
    }

    layout_builder::computed_style layout_builder::default_style(
        const semantic_builder& semantic, const athena_dom_node_t& node,
        uint16_t font_size, float parent_width, const computed_style* parent_style)
        ATHENA_NOEXCEPT
    {
        computed_style style;
        memset(&style, 0, sizeof(style));
        style.display = ATHENA_LAYOUT_DISPLAY_INLINE;
        style.color = 0xFF000000u;
        style.background_image = ATHENA_INVALID_ID16;
        style.background_repeat = ATHENA_CSS1_BACKGROUND_REPEAT_X | ATHENA_CSS1_BACKGROUND_REPEAT_Y;
        style.background_position_flags = ATHENA_CSS1_BACKGROUND_POSITION_X_PERCENT |
            ATHENA_CSS1_BACKGROUND_POSITION_Y_PERCENT;
        style.font_size = font_size;
        style.font_size_q4 = (uint16_t)(font_size * 16u);
        style.font_size_exact = (float)font_size;
        style.color_rule = ATHENA_INVALID_ID16;
        style.color_declaration = ATHENA_INVALID_ID16;
        style.font_family_id = ATHENA_INVALID_ID16;
        style.font_weight = 400u;
        style.font_style = ATHENA_CSS1_FONT_STYLE_NORMAL;
        style.font_variant = ATHENA_CSS1_FONT_VARIANT_NORMAL;
        if (parent_style != 0)
        {
            style.font_family_id = parent_style->font_family_id;
            style.font_size_q4 = parent_style->font_size_q4;
            style.font_size_exact = parent_style->font_size_exact;
            style.font_weight = parent_style->font_weight;
            style.font_style = parent_style->font_style;
            style.font_variant = parent_style->font_variant;
            style.word_spacing_q4 = parent_style->word_spacing_q4;
            style.letter_spacing_q4 = parent_style->letter_spacing_q4;
        }
        style.parent_word_spacing_q4 = parent_style != 0 ? parent_style->word_spacing_q4 : 0;
        style.parent_letter_spacing_q4 = parent_style != 0 ? parent_style->letter_spacing_q4 : 0;
        style.parent_text_decoration = parent_style != 0 ? parent_style->text_decoration : 0u;
        if (parent_style != 0) style.text_transform = parent_style->text_transform;
        style.parent_text_transform = parent_style != 0 ? parent_style->text_transform : 0u;
        if (parent_style != 0) style.text_align = parent_style->text_align;
        style.parent_text_align = parent_style != 0 ? parent_style->text_align : 0u;
        if (parent_style != 0)
        {
            style.text_indent_q4 = parent_style->text_indent_q4;
            style.text_indent_flags = parent_style->text_indent_flags;
        }
        style.parent_text_indent_q4 = parent_style != 0 ? parent_style->text_indent_q4 : 0;
        style.parent_text_indent_flags = parent_style != 0 ? parent_style->text_indent_flags : 0u;
        style.parent_vertical_align_q4 = parent_style != 0 ? parent_style->vertical_align_q4 : 0;
        style.parent_vertical_align_kind = parent_style != 0 ? parent_style->vertical_align_kind :
            (uint16_t)ATHENA_CSS1_VERTICAL_ALIGN_BASELINE;
        for (uint8_t side = 0u; side < 4u; ++side)
            style.parent_margin_q4[side] = parent_style != 0 ? parent_style->margin_q4[side] : 0;
        style.parent_margin_flags = parent_style != 0 ? parent_style->margin_flags : 0u;
        for (uint8_t side = 0u; side < 4u; ++side)
            style.parent_padding_q4[side] = parent_style != 0 ? parent_style->padding_q4[side] : 0;
        style.parent_padding_flags = parent_style != 0 ? parent_style->padding_flags : 0u;
        for (uint8_t side = 0u; side < 4u; ++side)
        {
            style.border_width_q4[side] = 48u;
            style.parent_border_width_q4[side] = parent_style != 0 ?
                parent_style->border_width_q4[side] : 48u;
        }
        style.parent_border_solid_flags = parent_style != 0 ? parent_style->border_solid_flags : 0u;
        for (uint8_t side = 0u; side < 4u; ++side)
            style.parent_border_styles[side] = parent_style != 0 ?
                parent_style->border_styles[side] : (uint8_t)ATHENA_CSS1_BORDER_STYLE_NONE;
        for (uint8_t side = 0u; side < 4u; ++side)
            style.parent_border_colors[side] = parent_style != 0 ? parent_style->border_colors[side] :
                style.color;
        style.parent_border_color_flags = parent_style != 0 ? parent_style->border_color_flags : 0u;
        style.parent_display = parent_style != 0 ? parent_style->display :
            (uint8_t)ATHENA_LAYOUT_DISPLAY_INLINE;
        style.parent_float = parent_style != 0 ? parent_style->float_mode : 0u;
        style.parent_clear = parent_style != 0 ? parent_style->clear_mode : 0u;
        style.parent_width = parent_style != 0 ? parent_style->width : style.width;
        style.parent_height = parent_style != 0 ? parent_style->height : style.height;
        if (css1_white_space_ != 0u && parent_style != 0)
        {
            style.preserve_space = parent_style->preserve_space;
            style.nowrap = parent_style->nowrap;
        }
        style.parent_preserve_space = parent_style != 0 ? parent_style->preserve_space : 0u;
        style.parent_nowrap = parent_style != 0 ? parent_style->nowrap : 0u;
        style.list_type = parent_style != 0 ? parent_style->list_type :
            (uint8_t)ATHENA_CSS1_LIST_DISC;
        style.list_position = parent_style != 0 ? parent_style->list_position :
            (uint8_t)ATHENA_CSS1_LIST_OUTSIDE;
        style.list_image = parent_style != 0 ? parent_style->list_image : ATHENA_INVALID_ID16;
        style.list_image_resource = parent_style != 0 ? parent_style->list_image_resource :
            ATHENA_INVALID_ID16;
        style.parent_list_type = parent_style != 0 ? parent_style->list_type :
            (uint8_t)ATHENA_CSS1_LIST_DISC;
        style.parent_list_position = parent_style != 0 ? parent_style->list_position :
            (uint8_t)ATHENA_CSS1_LIST_OUTSIDE;
        style.parent_list_image = parent_style != 0 ? parent_style->list_image : ATHENA_INVALID_ID16;
        style.parent_list_image_resource = parent_style != 0 ? parent_style->list_image_resource :
            ATHENA_INVALID_ID16;
        style.parent_font_size_q4 = parent_style != 0 ? parent_style->font_size_q4 :
            style.font_size_q4;
        style.parent_font_size_exact = parent_style != 0 ? parent_style->font_size_exact :
            style.font_size_exact;
        style.parent_font_weight = parent_style != 0 ? parent_style->font_weight : 400u;
        style.parent_color = parent_style != 0 ? parent_style->color : 0xFF000000u;
        style.parent_background = parent_style != 0 ? parent_style->background : 0u;
        style.parent_line_height_kind = parent_style != 0 ? parent_style->line_height_kind :
            (uint8_t)ATHENA_CSS1_LINE_HEIGHT_NORMAL;
        style.parent_line_height_q4 = parent_style != 0 ? parent_style->line_height_q4 :
            style.font_size_q4;
        style.parent_line_height_number_q8 = parent_style != 0 ?
            parent_style->line_height_number_q8 : 0u;
        style.parent_line_height_ratio = parent_style != 0 ? parent_style->line_height_ratio : 1.0f;
        style.line_height_kind = style.parent_line_height_kind;
        style.line_height_q4 = style.parent_line_height_q4;
        style.line_height_number_q8 = style.parent_line_height_number_q8;
        style.line_height_ratio = style.parent_line_height_ratio;
        style.line_height_relative = 0u;
        css1_line_height_refresh(style);
        if (semantic.html_profile() == ATHENA_HTML_PROFILE_HTML_1_0)
        {
            if (is_tag(semantic, node, "head") || is_tag(semantic, node, "title") ||
                is_tag(semantic, node, "isindex") || is_tag(semantic, node, "nextid") ||
                is_tag(semantic, node, "link") || is_tag(semantic, node, "base"))
            {
                style.display = 0u;
            }
            else if (is_tag(semantic, node, "html") || is_tag(semantic, node, "body") ||
                is_tag(semantic, node, "h1") || is_tag(semantic, node, "h2") ||
                is_tag(semantic, node, "h3") || is_tag(semantic, node, "h4") ||
                is_tag(semantic, node, "h5") || is_tag(semantic, node, "h6") ||
                is_tag(semantic, node, "dl") || is_tag(semantic, node, "ul") ||
                is_tag(semantic, node, "ol") || is_tag(semantic, node, "dir") ||
                is_tag(semantic, node, "menu") || is_tag(semantic, node, "blockquote") ||
                is_tag(semantic, node, "address") || is_tag(semantic, node, "pre") ||
                is_tag(semantic, node, "xmp") || is_tag(semantic, node, "listing") ||
                is_tag(semantic, node, "plaintext") || is_tag(semantic, node, "p") ||
                is_tag(semantic, node, "dt") || is_tag(semantic, node, "dd") ||
                is_tag(semantic, node, "li"))
            {
                style.display = ATHENA_LAYOUT_DISPLAY_BLOCK;
            }
            style.preserve_space = 2u;
            if (is_tag(semantic, node, "p"))
            {
                style.margin[0] = (float)font_size;
                style.margin[2] = (float)font_size;
                if ((node.parent != ATHENA_INVALID_ID16) &&
                    is_tag(semantic, semantic.nodes_[node.parent], "pre"))
                {
                    style.margin[0] = 0.0f;
                    style.margin[2] = 0.0f;
                }
            }
            if (is_tag(semantic, node, "pre") || is_tag(semantic, node, "xmp") ||
                is_tag(semantic, node, "listing") || is_tag(semantic, node, "plaintext"))
            {
                style.preserve_space = 1u;
            }
            return style;
        }
        if (semantic.html_profile() == ATHENA_HTML_PROFILE_HTML_2_0 ||
            semantic.html_profile() == ATHENA_HTML_PROFILE_HTML_3_2 ||
            semantic.html_profile() == ATHENA_HTML_PROFILE_HTML_4_01)
        {
            style.color = 0x000000FFu;
            style.preserve_space = 2u;
            if (is_tag(semantic, node, "head") || is_tag(semantic, node, "title") ||
                is_tag(semantic, node, "isindex") || is_tag(semantic, node, "nextid") ||
                is_tag(semantic, node, "link") || is_tag(semantic, node, "base") ||
                is_tag(semantic, node, "meta") || is_tag(semantic, node, "option"))
            {
                style.display = 0u;
            }
            else if (is_tag(semantic, node, "html") || is_tag(semantic, node, "body") ||
                is_tag(semantic, node, "h1") || is_tag(semantic, node, "h2") ||
                is_tag(semantic, node, "h3") || is_tag(semantic, node, "h4") ||
                is_tag(semantic, node, "h5") || is_tag(semantic, node, "h6") ||
                is_tag(semantic, node, "dl") || is_tag(semantic, node, "ul") ||
                is_tag(semantic, node, "ol") || is_tag(semantic, node, "dir") ||
                is_tag(semantic, node, "menu") || is_tag(semantic, node, "blockquote") ||
                is_tag(semantic, node, "address") || is_tag(semantic, node, "pre") ||
                is_tag(semantic, node, "xmp") || is_tag(semantic, node, "listing") ||
                is_tag(semantic, node, "plaintext") || is_tag(semantic, node, "p") ||
                is_tag(semantic, node, "dt") || is_tag(semantic, node, "dd") ||
                is_tag(semantic, node, "li") || is_tag(semantic, node, "form") ||
                is_tag(semantic, node, "div") || is_tag(semantic, node, "center") ||
                (semantic.html_profile() == ATHENA_HTML_PROFILE_HTML_4_01 &&
                    is_tag(semantic, node, "noscript")))
            {
                style.display = ATHENA_LAYOUT_DISPLAY_BLOCK;
            }
            if (is_tag(semantic, node, "p"))
            {
                style.margin[0] = (float)font_size;
                style.margin[2] = (float)font_size;
            }
            if (is_tag(semantic, node, "pre") || is_tag(semantic, node, "xmp") ||
                is_tag(semantic, node, "listing") || is_tag(semantic, node, "plaintext") ||
                is_tag(semantic, node, "textarea")) style.preserve_space = 1u;
            if (is_tag(semantic, node, "input"))
            {
                if (html20_hidden(semantic, node))
                {
                    style.display = 0u;
                    return style;
                }
                style.width.kind = 1u;
                style.height.kind = 1u;
                style.height.value = (float)font_size + 4.0f;
                if (html20_type(semantic, node, "checkbox") ||
                    html20_type(semantic, node, "radio"))
                {
                    style.width.value = (float)font_size;
                    style.height.value = (float)font_size;
                    style.background = html20_input_checked(semantic, node) ?
                        0x202020FFu : 0xA0A0A0FFu;
                }
                else
                {
                    style.width.value = html20_number(semantic, node, "size", 20.0f) *
                        (float)font_size * 0.5f;
                    style.background = 0xE0E0E0FFu;
                    if (html20_type(semantic, node, "submit") ||
                        html20_type(semantic, node, "reset"))
                    {
                        const uint16_t label = html20_selected_text(semantic, node);
                        style.width.value = label == ATHENA_INVALID_ID16 ?
                            style.width.value : (float)semantic.strings_[label].size *
                                (float)font_size * 0.5f + 8.0f;
                    }
                }
            }
            else if (is_tag(semantic, node, "select") || is_tag(semantic, node, "textarea"))
            {
                style.background = 0xE0E0E0FFu;
                style.height.kind = 1u;
                style.height.value = (float)font_size + 4.0f;
                style.width.kind = 1u;
                style.width.value = html20_number(semantic, node, "size", 20.0f) *
                    (float)font_size * 0.5f;
                if (is_tag(semantic, node, "textarea"))
                {
                    style.width.value = html20_number(semantic, node, "cols", 20.0f) *
                        (float)font_size * 0.5f;
                    style.height.value = html20_number(semantic, node, "rows", 1.0f) *
                        (float)font_size;
                }
                else
                {
                    const uint16_t label = html20_selected_text(semantic, node);
                    if (label != ATHENA_INVALID_ID16)
                        style.width.value = (float)semantic.strings_[label].size *
                            (float)font_size * 0.5f + 8.0f;
                }
            }
            if (semantic.html_profile() == ATHENA_HTML_PROFILE_HTML_3_2 ||
                semantic.html_profile() == ATHENA_HTML_PROFILE_HTML_4_01)
                html32_presentation(semantic, node, style, parent_width, parent_style);
            return style;
        }
        if (is_tag(semantic, node, "head") || is_tag(semantic, node, "meta") ||
            is_tag(semantic, node, "link"))
        {
            style.display = 0u;
        }
        else if (is_tag(semantic, node, "html") || is_tag(semantic, node, "body") ||
            is_tag(semantic, node, "div") || is_tag(semantic, node, "main") ||
            is_tag(semantic, node, "p"))
        {
            style.display = ATHENA_LAYOUT_DISPLAY_BLOCK;
        }
        else if (semantic.html_profile() == ATHENA_HTML_PROFILE_HTML_5_2 &&
            is_tag(semantic, node, "dialog"))
        {
            if (attribute(semantic, node, "open") == ATHENA_INVALID_ID16) style.display = 0u;
            else style.display = ATHENA_LAYOUT_DISPLAY_BLOCK;
        }
        if (is_tag(semantic, node, "body"))
        {
            for (uint16_t index = 0u; index < 4u; ++index)
            {
                style.margin[index] = 8.0f;
            }
        }
        if (is_tag(semantic, node, "p"))
        {
            style.margin[0] = (float)font_size;
            style.margin[2] = (float)font_size;
        }
        if ((html50_controls_ != 0u) && (semantic.html_profile() == ATHENA_HTML_PROFILE_HTML_5_0))
        {
            if (is_tag(semantic, node, "input"))
            {
                if (html20_hidden(semantic, node))
                {
                    style.display = 0u;
                    return style;
                }
                style.height.kind = 1u;
                style.height.value = (float)font_size + 4.0f;
                if (html20_type(semantic, node, "checkbox") ||
                    html20_type(semantic, node, "radio"))
                {
                    style.width.kind = 1u;
                    style.width.value = (float)font_size;
                    style.height.value = (float)font_size;
                    style.background = html20_input_checked(semantic, node) ?
                        0x202020FFu : 0xA0A0A0FFu;
                }
                else if (!html20_type(semantic, node, "image"))
                {
                    style.width.kind = 1u;
                    style.width.value = html20_number(semantic, node, "size", 20.0f) *
                        (float)font_size * 0.5f;
                    style.background = 0xE0E0E0FFu;
                    if (html20_type(semantic, node, "submit") ||
                        html20_type(semantic, node, "reset") ||
                        html20_type(semantic, node, "button"))
                    {
                        const uint16_t label = html20_selected_text(semantic, node);
                        if (label != ATHENA_INVALID_ID16)
                            style.width.value = (float)semantic.strings_[label].size *
                                (float)font_size * 0.5f + 8.0f;
                    }
                }
            }
            else if (is_tag(semantic, node, "select") || is_tag(semantic, node, "textarea") ||
                is_tag(semantic, node, "button"))
            {
                style.background = 0xE0E0E0FFu;
                style.height.kind = 1u;
                style.height.value = (float)font_size + 4.0f;
                style.width.kind = 1u;
                style.width.value = html20_number(semantic, node, "size", 20.0f) *
                    (float)font_size * 0.5f;
                if (is_tag(semantic, node, "textarea"))
                {
                    style.preserve_space = 1u;
                    style.width.value = html20_number(semantic, node, "cols", 20.0f) *
                        (float)font_size * 0.5f;
                    style.height.value = html20_number(semantic, node, "rows", 1.0f) *
                        (float)font_size;
                }
                else
                {
                    const uint16_t label = html20_selected_text(semantic, node);
                    if (label != ATHENA_INVALID_ID16)
                        style.width.value = (float)semantic.strings_[label].size *
                            (float)font_size * 0.5f + 8.0f;
                }
            }
        }
        if (css1_white_space_ != 0u && is_tag(semantic, node, "pre"))
        {
            style.preserve_space = 1u;
            style.nowrap = 1u;
        }
        if (css1_list_style_ != 0u && is_tag(semantic, node, "ol"))
            style.list_type = ATHENA_CSS1_LIST_DECIMAL;
        return style;
    }

    athena_status_t layout_builder::html1_image(const semantic_builder& semantic,
        const source_collection& sources, const athena_dom_node_t& node,
        computed_style& style, uint16_t* resource_index) ATHENA_NOEXCEPT
    {
        *resource_index = ATHENA_INVALID_ID16;
        const uint16_t source_string = attribute(semantic, node, "src");
        if (source_string == ATHENA_INVALID_ID16) return ATHENA_STATUS_SUCCESS;
        if (style.background_image != ATHENA_INVALID_ID16)
            return ATHENA_STATUS_UNSUPPORTED_FEATURE;
        const athena_interned_string_t& path = semantic.strings_[source_string];
        const uint8_t* path_bytes = semantic.bytes(path);
        for (uint16_t index = 0u; index < sources.items.size(); ++index)
        {
            const source_file& source = sources.items[index];
            if ((source.kind != ATHENA_SOURCE_KIND_RESOURCE) ||
                (source.path_size != path.size) ||
                (memcmp(source.logical_path, path_bytes, path.size) != 0)) continue;
            bool valid = source.bytes != 0 && source.byte_size == 4u;
#if ATHENA_BMP_ENABLED
            if ((source.bytes != 0) && (source.byte_size == 58u) &&
                (source.bytes[0] == (uint8_t)'B') && (source.bytes[1] == (uint8_t)'M') &&
                (source.bytes[18] == 1u) && (source.bytes[19] == 0u) &&
                (source.bytes[20] == 0u) && (source.bytes[21] == 0u) &&
                (source.bytes[22] == 1u) && (source.bytes[23] == 0u) &&
                (source.bytes[24] == 0u) && (source.bytes[25] == 0u) &&
                (source.bytes[28] == 24u) && (source.bytes[29] == 0u)) valid = true;
#endif
            if (!valid) return ATHENA_STATUS_UNSUPPORTED_FEATURE;
            if (style.width.kind == 0u)
            {
                style.width.kind = 1u;
                style.width.value = 1.0f;
            }
            if (style.height.kind == 0u)
            {
                style.height.kind = 1u;
                style.height.value = 1.0f;
            }
            *resource_index = index;
            return ATHENA_STATUS_SUCCESS;
        }
        return ATHENA_STATUS_UNSUPPORTED_FORMAT;
    }

    uint16_t layout_builder::css1_image_resource(const source_collection& sources,
        const semantic_builder& semantic, uint16_t string_id,
        athena_status_t& status) ATHENA_NOEXCEPT
    {
        status = ATHENA_STATUS_SUCCESS;
        if (string_id == ATHENA_INVALID_ID16)
        {
            status = ATHENA_STATUS_UNSUPPORTED_FORMAT;
            return ATHENA_INVALID_ID16;
        }
        const athena_interned_string_t& string = semantic.strings_[string_id];
        const uint8_t* data = semantic.pool_.data() + string.offset;
        uint32_t begin = 0u;
        uint32_t end = string.size;
        while ((begin < end) && layout_space(data[begin])) ++begin;
        while ((end > begin) && layout_space(data[end - 1u])) --end;
        if ((end - begin < 5u) || (memcmp(data + begin, "url(", 4u) != 0) ||
            (data[end - 1u] != (uint8_t)')'))
        {
            status = ATHENA_STATUS_UNSUPPORTED_FORMAT;
            return ATHENA_INVALID_ID16;
        }
        begin += 4u;
        --end;
        while ((begin < end) && layout_space(data[begin])) ++begin;
        while ((end > begin) && layout_space(data[end - 1u])) --end;
        if ((end - begin >= 2u) &&
            ((data[begin] == (uint8_t)'\'' && data[end - 1u] == (uint8_t)'\'') ||
             (data[begin] == (uint8_t)'"' && data[end - 1u] == (uint8_t)'"')))
        {
            ++begin;
            --end;
        }
        while ((begin < end) && layout_space(data[begin])) ++begin;
        while ((end > begin) && layout_space(data[end - 1u])) --end;
        if (begin == end)
        {
            status = ATHENA_STATUS_UNSUPPORTED_FORMAT;
            return ATHENA_INVALID_ID16;
        }
        for (uint16_t index = 0u; index < sources.items.size(); ++index)
        {
            const source_file& source = sources.items[index];
            if ((source.kind == ATHENA_SOURCE_KIND_RESOURCE) &&
                (source.path_size == end - begin) &&
                (memcmp(source.logical_path, data + begin, end - begin) == 0))
            {
                return index;
            }
        }
        status = ATHENA_STATUS_UNSUPPORTED_FORMAT;
        return ATHENA_INVALID_ID16;
    }

    bool layout_number(const uint8_t* data, uint32_t size, float& output)
        ATHENA_NOEXCEPT
    {
        if ((data == 0) || (size == 0u))
        {
            return false;
        }
        float value = 0.0f;
        float scale = 1.0f;
        bool dot = false;
        bool digit = false;
        for (uint32_t index = 0u; index < size; ++index)
        {
            const uint8_t c = data[index];
            if ((c >= (uint8_t)'0') && (c <= (uint8_t)'9'))
            {
                const uint8_t number = (uint8_t)(c - (uint8_t)'0');
                if (dot)
                {
                    scale *= 0.1f;
                    value += (float)number * scale;
                }
                else
                {
                    value = value * 10.0f + (float)number;
                }
                digit = true;
            }
            else if ((c == (uint8_t)'.') && !dot)
            {
                dot = true;
            }
            else
            {
                return false;
            }
        }
        if (!digit || (value != value) || (value < 0.0f) || (value > 1000000.0f))
        {
            return false;
        }
        output = value;
        return true;
    }

    athena_status_t layout_dimension_bytes(const uint8_t* data, uint32_t size,
        bool percent_allowed, layout_builder::dimension& output) ATHENA_NOEXCEPT
    {
        if ((size == 4u) && (memcmp(data, "auto", 4u) == 0))
        {
            output.kind = 0u;
            output.value = 0.0f;
            return ATHENA_STATUS_SUCCESS;
        }
        uint8_t kind = 0u;
        uint32_t number_size = size;
        if (layout_number(data, number_size, output.value) && output.value == 0.0f)
        {
            output.kind = 1u;
            return ATHENA_STATUS_SUCCESS;
        }
        if ((number_size >= 2u) && (data[number_size - 2u] == (uint8_t)'p') &&
            (data[number_size - 1u] == (uint8_t)'x'))
        {
            kind = 1u;
            number_size -= 2u;
        }
        else if (percent_allowed && (number_size != 0u) &&
            (data[number_size - 1u] == (uint8_t)'%'))
        {
            kind = 2u;
            --number_size;
        }
        else
        {
            return ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }
        if ((kind == 0u) || !layout_number(data, number_size, output.value))
        {
            return ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }
        output.kind = kind;
        return ATHENA_STATUS_SUCCESS;
    }

    athena_status_t layout_builder::parse_dimension(const semantic_builder& semantic,
        uint16_t string_id, bool percent_allowed, dimension& output)
        ATHENA_NOEXCEPT
    {
        if (string_id == ATHENA_INVALID_ID16)
        {
            return ATHENA_STATUS_INVALID_ARGUMENT;
        }
        const athena_interned_string_t& string = semantic.strings_[string_id];
        return layout_dimension_bytes(semantic.pool_.data() + string.offset,
            string.size, percent_allowed, output);
    }

    bool layout_space(uint8_t value) ATHENA_NOEXCEPT
    {
        return (value == (uint8_t)' ') || (value == (uint8_t)'\t') ||
            (value == (uint8_t)'\r') || (value == (uint8_t)'\n') ||
            (value == (uint8_t)'\f');
    }

    athena_status_t layout_builder::parse_box(const semantic_builder& semantic,
        uint16_t string_id, float* output) ATHENA_NOEXCEPT
    {
        const athena_interned_string_t& string = semantic.strings_[string_id];
        const uint8_t* data = semantic.pool_.data() + string.offset;
        dimension values[4];
        uint16_t count = 0u;
        uint32_t cursor = 0u;
        while (cursor < string.size)
        {
            while ((cursor < string.size) && layout_space(data[cursor]))
            {
                ++cursor;
            }
            if (cursor == string.size)
            {
                break;
            }
            if (count == 4u)
            {
                return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
            const uint32_t begin = cursor;
            while ((cursor < string.size) && !layout_space(data[cursor]))
            {
                ++cursor;
            }
            if (layout_dimension_bytes(data + begin, cursor - begin, false,
                    values[count]) != ATHENA_STATUS_SUCCESS ||
                (values[count].kind != 1u))
            {
                return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
            ++count;
        }
        if (count == 0u)
        {
            return ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }
        output[0] = values[0].value;
        output[1] = values[count > 1u ? 1u : 0u].value;
        output[2] = values[count > 2u ? 2u : 0u].value;
        output[3] = values[count > 3u ? 3u : (count > 1u ? 1u : 0u)].value;
        return ATHENA_STATUS_SUCCESS;
    }

    athena_status_t layout_builder::parse_color(const semantic_builder& semantic,
        uint16_t string_id, uint32_t& output) ATHENA_NOEXCEPT
    {
        if (string_equal(semantic, string_id, "transparent")) output = 0x00000000u;
        else if (string_equal(semantic, string_id, "black")) output = 0xFF000000u;
        else if (string_equal(semantic, string_id, "white")) output = 0xFFFFFFFFu;
        else if (string_equal(semantic, string_id, "red")) output = 0xFF0000FFu;
        else if (string_equal(semantic, string_id, "green")) output = 0xFF00FF00u;
        else if (string_equal(semantic, string_id, "blue")) output = 0xFFFF0000u;
        else if (string_equal(semantic, string_id, "gray")) output = 0xFF808080u;
        else if (string_equal(semantic, string_id, "yellow")) output = 0xFFFFFF00u;
        else
        {
            const athena_interned_string_t& string = semantic.strings_[string_id];
            if ((string.size != 4u) && (string.size != 5u) &&
                (string.size != 7u) && (string.size != 9u))
            {
                return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
            const uint8_t* data = semantic.pool_.data() + string.offset;
            if (data[0] != (uint8_t)'#')
            {
                return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
            uint8_t components[4] = {0u, 0u, 0u, 255u};
            if (string.size == 5u)
            {
                components[3] = 0u;
            }
            const uint16_t count = (uint16_t)(string.size - 1u);
            for (uint16_t index = 0u; index < count; ++index)
            {
                const uint8_t c = data[index + 1u];
                uint8_t value = 0u;
                if (c >= (uint8_t)'0' && c <= (uint8_t)'9') value = (uint8_t)(c - (uint8_t)'0');
                else if (c >= (uint8_t)'a' && c <= (uint8_t)'f') value = (uint8_t)(c - (uint8_t)'a' + 10u);
                else if (c >= (uint8_t)'A' && c <= (uint8_t)'F') value = (uint8_t)(c - (uint8_t)'A' + 10u);
                else return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                const uint16_t component = (uint16_t)(index / 2u);
                if ((string.size == 4u) || (string.size == 5u))
                {
                    if (index >= 4u) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    components[index] = (uint8_t)(value * 17u);
                }
                else
                {
                    components[component] = (uint8_t)(components[component] * 16u + value);
                }
            }
            output = ((uint32_t)components[0] << 24u) |
                ((uint32_t)components[1] << 16u) |
                ((uint32_t)components[2] << 8u) | components[3];
        }
        return ATHENA_STATUS_SUCCESS;
    }

    athena_status_t layout_builder::css1_color_value(const semantic_builder& semantic,
        uint16_t string_id, bool allow_transparent, uint32_t& output) ATHENA_NOEXCEPT
    {
        struct named_color { const char* name; uint32_t rgba; };
        static const named_color names[] = {
            {"aqua", 0x00FFFFFFu}, {"black", 0x000000FFu}, {"blue", 0x0000FFFFu},
            {"fuchsia", 0xFF00FFFFu}, {"gray", 0x808080FFu}, {"green", 0x008000FFu},
            {"lime", 0x00FF00FFu}, {"maroon", 0x800000FFu}, {"navy", 0x000080FFu},
            {"olive", 0x808000FFu}, {"purple", 0x800080FFu}, {"red", 0xFF0000FFu},
            {"silver", 0xC0C0C0FFu}, {"teal", 0x008080FFu}, {"white", 0xFFFFFFFFu},
            {"yellow", 0xFFFF00FFu}
        };
        const athena_interned_string_t& text = semantic.strings_[string_id];
        const uint8_t* data = semantic.pool_.data() + text.offset;
        if (allow_transparent && semantic_builder::equal_literal(data, text.size,
            "transparent", 11u, true))
        {
            output = 0u;
            return ATHENA_STATUS_SUCCESS;
        }
        for (uint16_t index = 0u; index < sizeof(names) / sizeof(names[0]); ++index)
            if (semantic_builder::equal_literal(data, text.size, names[index].name,
                (uint32_t)strlen(names[index].name), true))
            {
                output = names[index].rgba;
                return ATHENA_STATUS_SUCCESS;
            }
        if (text.size != 0u && data[0] == (uint8_t)'#')
        {
            if (text.size != 4u && text.size != 7u) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            return parse_color(semantic, string_id, output);
        }
        if (text.size < 6u || !semantic_builder::equal_literal(data, 4u, "rgb(", 4u, true) ||
            data[text.size - 1u] != (uint8_t)')') return ATHENA_STATUS_UNSUPPORTED_FORMAT;
        uint8_t components[3] = {0u, 0u, 0u};
        uint32_t cursor = 4u;
        for (uint8_t channel = 0u; channel < 3u; ++channel)
        {
            while (cursor < text.size && layout_space(data[cursor])) ++cursor;
            const uint32_t begin = cursor;
            while (cursor < text.size && data[cursor] != (uint8_t)',' &&
                data[cursor] != (uint8_t)')') ++cursor;
            uint32_t end = cursor;
            while (end > begin && layout_space(data[end - 1u])) --end;
            if (end == begin) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            const bool percent = data[end - 1u] == (uint8_t)'%';
            if (percent)
            {
                --end;
                if (end == begin || layout_space(data[end - 1u]))
                    return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
            if (!percent)
                for (uint32_t index = begin; index < end; ++index)
                {
                    const uint8_t value = data[index];
                    if ((value >= (uint8_t)'0' && value <= (uint8_t)'9') ||
                        ((value == (uint8_t)'+' || value == (uint8_t)'-') && index == begin))
                        continue;
                    return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                }
            uint32_t number_begin = begin;
            bool negative = false;
            if (data[number_begin] == (uint8_t)'+' || data[number_begin] == (uint8_t)'-')
            {
                negative = data[number_begin] == (uint8_t)'-';
                ++number_begin;
            }
            float number = 0.0f;
            if (number_begin == end || !layout_number(data + number_begin,
                end - number_begin, number)) return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            if (negative) number = -number;
            const float maximum = percent ? 100.0f : 255.0f;
            if (number < 0.0f) number = 0.0f;
            if (number > maximum) number = maximum;
            const float scaled = percent ? number * 255.0f / 100.0f : number;
            components[channel] = (uint8_t)(scaled + 0.5f);
            while (cursor < text.size && layout_space(data[cursor])) ++cursor;
            if (channel != 2u)
            {
                if (cursor >= text.size || data[cursor] != (uint8_t)',')
                    return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                ++cursor;
            }
            else if (cursor != text.size - 1u || data[cursor] != (uint8_t)')')
                return ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }
        output = ((uint32_t)components[0] << 24u) | ((uint32_t)components[1] << 16u) |
            ((uint32_t)components[2] << 8u) | 255u;
        return ATHENA_STATUS_SUCCESS;
    }

    bool layout_builder::css1_font_size_data(const uint8_t* data, uint32_t size,
        uint16_t parent_size_q4, float parent_size_exact, uint16_t& size_q4,
        float& size_exact) ATHENA_NOEXCEPT
    {
        size_exact = parent_size_exact;
        if (semantic_builder::equal_literal(data, size, "inherit", 7u)) return true;
        struct keyword { const char* name; uint16_t size; };
        static const keyword keywords[] = {
            {"xx-small", 144u}, {"x-small", 160u}, {"small", 208u}, {"medium", 256u},
            {"large", 288u}, {"x-large", 384u}, {"xx-large", 512u}
        };
        for (uint16_t index = 0u; index < sizeof(keywords) / sizeof(keywords[0]); ++index)
            if (semantic_builder::equal_literal(data, size, keywords[index].name,
                (uint32_t)strlen(keywords[index].name)))
            {
                size_q4 = keywords[index].size;
                size_exact = (float)size_q4 / 16.0f;
                return true;
            }
        static const uint16_t scale[] = {144u, 160u, 208u, 256u, 288u, 384u, 512u};
        if (semantic_builder::equal_literal(data, size, "larger", 6u))
        {
            size_q4 = 512u;
            for (uint16_t index = 0u; index < 7u; ++index)
                if (parent_size_q4 < scale[index])
                {
                    size_q4 = scale[index];
                    break;
                }
            size_exact = (float)size_q4 / 16.0f;
            return true;
        }
        if (semantic_builder::equal_literal(data, size, "smaller", 7u))
        {
            size_q4 = 144u;
            for (uint16_t index = 7u; index != 0u; --index)
                if (parent_size_q4 > scale[index - 1u])
                {
                    size_q4 = scale[index - 1u];
                    break;
                }
            size_exact = (float)size_q4 / 16.0f;
            return true;
        }
        static const char* const units[] = {"px", "pt", "pc", "mm", "cm", "in", "em", "ex", "%"};
        uint8_t unit = 255u;
        uint32_t number_size = size;
        for (uint8_t index = 0u; index < 9u; ++index)
        {
            const uint32_t suffix = index == 8u ? 1u : 2u;
            if (number_size >= suffix && memcmp(data + number_size - suffix, units[index], suffix) == 0)
            {
                unit = index;
                number_size -= suffix;
                break;
            }
        }
        if (unit == 255u)
        {
            float zero = 0.0f;
            if (number_size != 0u && layout_number(data, number_size, zero) && zero == 0.0f)
            {
                size_q4 = 0u;
                size_exact = 0.0f;
                return true;
            }
            return false;
        }
        if (number_size == 0u) return false;
        float number = 0.0f;
        if (!layout_number(data, number_size, number)) return false;
        float factor = 16.0f;
        if (unit == 1u) factor = 96.0f / 72.0f * 16.0f;
        else if (unit == 2u) factor = 256.0f;
        else if (unit == 3u) factor = 96.0f / 25.4f * 16.0f;
        else if (unit == 4u) factor = 96.0f / 2.54f * 16.0f;
        else if (unit == 5u) factor = 1536.0f;
        else if (unit == 6u) factor = parent_size_exact * 16.0f;
        else if (unit == 7u) factor = parent_size_exact * 8.0f;
        else if (unit == 8u) factor = parent_size_exact * 0.16f;
        const float value = number * factor;
        if (!(value >= 0.0f) || value >= 65535.5f) return false;
        size_q4 = (uint16_t)(value + 0.5f);
        size_exact = value / 16.0f;
        return true;
    }

    bool layout_builder::css1_font_size_value(const semantic_builder& semantic,
        uint16_t string_id, const computed_style& style, uint16_t& size_q4,
        float& size_exact) ATHENA_NOEXCEPT
    {
        const athena_interned_string_t& text = semantic.strings_[string_id];
        return css1_font_size_data(semantic.pool_.data() + text.offset, text.size,
            style.parent_font_size_q4, style.parent_font_size_exact, size_q4, size_exact);
    }

    void layout_builder::css1_line_height_refresh(computed_style& style) ATHENA_NOEXCEPT
    {
        float value = style.line_height_q4;
        if (style.line_height_kind == ATHENA_CSS1_LINE_HEIGHT_NORMAL)
            value = style.font_size_exact * 16.0f;
        else if (style.line_height_kind == ATHENA_CSS1_LINE_HEIGHT_NUMBER ||
            style.line_height_relative != 0u)
            value = style.font_size_exact * style.line_height_ratio * 16.0f;
        if (!(value >= 0.0f)) value = 0.0f;
        if (value > 65535.0f) value = 65535.0f;
        style.line_height_q4 = (uint16_t)(value + 0.5f);
    }

    bool layout_builder::css1_line_height_data(const uint8_t* data, uint32_t size,
        const computed_style& style, computed_style& output) ATHENA_NOEXCEPT
    {
        if (semantic_builder::equal_literal(data, size, "normal", 6u))
        {
            output.line_height_kind = (uint8_t)ATHENA_CSS1_LINE_HEIGHT_NORMAL;
            output.line_height_number_q8 = 0u;
            output.line_height_ratio = 1.0f;
            output.line_height_relative = 0u;
            css1_line_height_refresh(output);
            return true;
        }
        float number = 0.0f;
        if (layout_number(data, size, number))
        {
            const float scaled = number * 256.0f;
            const float used = style.font_size_exact * number * 16.0f;
            if (!(scaled >= 0.0f) || scaled >= 65535.5f ||
                !(used >= 0.0f) || used >= 65535.5f) return false;
            output.line_height_kind = (uint8_t)ATHENA_CSS1_LINE_HEIGHT_NUMBER;
            output.line_height_number_q8 = (uint16_t)(scaled + 0.5f);
            output.line_height_ratio = number;
            output.line_height_relative = 0u;
            css1_line_height_refresh(output);
            return true;
        }
        static const char* const units[] = {"px", "pt", "pc", "mm", "cm", "in", "em", "ex", "%"};
        uint8_t unit = 255u;
        for (uint8_t index = 0u; index < 9u; ++index)
        {
            const uint32_t suffix = index == 8u ? 1u : 2u;
            if (size >= suffix && memcmp(data + size - suffix, units[index], suffix) == 0)
            {
                unit = index;
                break;
            }
        }
        if (unit == 255u) return false;
        uint16_t height_q4 = 0u;
        float height_exact = 0.0f;
        if (!css1_font_size_data(data, size, style.font_size_q4, style.font_size_exact,
            height_q4, height_exact)) return false;
        output.line_height_kind = (uint8_t)ATHENA_CSS1_LINE_HEIGHT_LENGTH;
        output.line_height_number_q8 = 0u;
        output.line_height_q4 = height_q4;
        output.line_height_ratio = 0.0f;
        output.line_height_relative = 0u;
        if (unit >= 6u)
        {
            const uint32_t suffix = unit == 8u ? 1u : 2u;
            if (!layout_number(data, size - suffix, number)) return false;
            output.line_height_ratio = unit == 7u ? number * 0.5f :
                (unit == 8u ? number / 100.0f : number);
            output.line_height_relative = 1u;
            css1_line_height_refresh(output);
        }
        return true;
    }

    uint8_t layout_builder::css1_background_position_atom(const uint8_t* data, uint32_t size,
        const computed_style& style, int16_t& value, uint16_t& percent) ATHENA_NOEXCEPT
    {
        if (semantic_builder::equal_literal(data, size, "center", 6u, true))
        {
            value = 800;
            percent = 1u;
            return 3u;
        }
        if (semantic_builder::equal_literal(data, size, "left", 4u, true) ||
            semantic_builder::equal_literal(data, size, "right", 5u, true))
        {
            value = semantic_builder::equal_literal(data, size, "left", 4u, true) ? 0 : 1600;
            percent = 1u;
            return 1u;
        }
        if (semantic_builder::equal_literal(data, size, "top", 3u, true) ||
            semantic_builder::equal_literal(data, size, "bottom", 6u, true))
        {
            value = semantic_builder::equal_literal(data, size, "top", 3u, true) ? 0 : 1600;
            percent = 1u;
            return 2u;
        }
        uint32_t begin = 0u;
        bool negative = false;
        if (begin < size && (data[begin] == (uint8_t)'+' || data[begin] == (uint8_t)'-'))
        {
            negative = data[begin] == (uint8_t)'-';
            ++begin;
        }
        if (begin == size) return 0u;
        if (data[size - 1u] == (uint8_t)'%')
        {
            float number = 0.0f;
            if (size - begin <= 1u || !layout_number(data + begin, size - begin - 1u, number))
                return 0u;
            const float scaled = (negative ? -number : number) * 16.0f;
            if (scaled < -32768.0f || scaled > 32767.0f) return 0u;
            value = (int16_t)(scaled >= 0.0f ? scaled + 0.5f : scaled - 0.5f);
            percent = 1u;
            return 4u;
        }
        static const char* const units[] = {"px", "pt", "pc", "mm", "cm", "in", "em", "ex"};
        bool has_unit = false;
        for (uint8_t index = 0u; index < 8u; ++index)
            if (size - begin >= 2u && memcmp(data + size - 2u, units[index], 2u) == 0)
            {
                has_unit = true;
                break;
            }
        uint16_t length = 0u;
        float exact = 0.0f;
        if (!has_unit)
        {
            float zero = 0.0f;
            if (!layout_number(data + begin, size - begin, zero) || zero != 0.0f) return 0u;
        }
        else if (!css1_font_size_data(data + begin, size - begin, style.font_size_q4,
            style.font_size_exact, length, exact)) return 0u;
        if (length > 32768u) return 0u;
        const int32_t signed_length = negative ? -(int32_t)length : (int32_t)length;
        if (signed_length < -32768 || signed_length > 32767) return 0u;
        value = (int16_t)signed_length;
        percent = 0u;
        return 4u;
    }

    bool layout_builder::css1_background_position_pair(const uint8_t* first, uint32_t first_size,
        const uint8_t* second, uint32_t second_size, const computed_style& style,
        int16_t& x, int16_t& y, uint16_t& flags) ATHENA_NOEXCEPT
    {
        uint8_t types[2];
        int16_t values[2];
        uint16_t percentages[2];
        const uint8_t* inputs[2] = {first, second};
        const uint32_t sizes[2] = {first_size, second_size};
        for (uint8_t index = 0u; index < 2u; ++index)
        {
            values[index] = 0;
            percentages[index] = 0u;
            types[index] = css1_background_position_atom(inputs[index], sizes[index],
                style, values[index], percentages[index]);
            if (types[index] == 0u) return false;
        }
        x = 0;
        y = 800;
        flags = ATHENA_CSS1_BACKGROUND_POSITION_X_PERCENT |
            ATHENA_CSS1_BACKGROUND_POSITION_Y_PERCENT;
        if (types[0] == 2u)
        {
            if (types[1] == 2u) return false;
            y = values[0];
            x = values[1];
            if (types[1] == 3u) x = 800;
        }
        else
        {
            if (types[1] == 1u) return false;
            x = values[0];
            y = values[1];
            if (types[0] == 3u) x = 800;
            if (types[1] == 3u) y = 800;
        }
        if (types[0] == 4u && percentages[0] == 0u)
        {
            if (types[0] == 2u) flags &= (uint16_t)~ATHENA_CSS1_BACKGROUND_POSITION_Y_PERCENT;
            else flags &= (uint16_t)~ATHENA_CSS1_BACKGROUND_POSITION_X_PERCENT;
        }
        if (types[1] == 4u && percentages[1] == 0u)
        {
            if (types[0] == 2u) flags &= (uint16_t)~ATHENA_CSS1_BACKGROUND_POSITION_X_PERCENT;
            else flags &= (uint16_t)~ATHENA_CSS1_BACKGROUND_POSITION_Y_PERCENT;
        }
        return true;
    }

    bool layout_builder::css1_background_position_value(const uint8_t* data, uint32_t size,
        const computed_style& style, int16_t& x, int16_t& y, uint16_t& flags) ATHENA_NOEXCEPT
    {
        uint8_t types[2];
        int16_t values[2];
        uint16_t percentages[2];
        uint32_t begins[2];
        uint32_t sizes[2];
        uint32_t cursor = 0u;
        uint8_t count = 0u;
        while (cursor < size)
        {
            while (cursor < size && layout_space(data[cursor])) ++cursor;
            if (cursor == size) break;
            if (count == 2u) return false;
            const uint32_t begin = cursor;
            while (cursor < size && !layout_space(data[cursor])) ++cursor;
            begins[count] = begin;
            sizes[count] = cursor - begin;
            values[count] = 0;
            percentages[count] = 0u;
            types[count] = css1_background_position_atom(data + begin, cursor - begin,
                style, values[count], percentages[count]);
            if (types[count] == 0u) return false;
            ++count;
        }
        if (count == 0u) return false;
        x = 0;
        y = 800;
        flags = ATHENA_CSS1_BACKGROUND_POSITION_X_PERCENT |
            ATHENA_CSS1_BACKGROUND_POSITION_Y_PERCENT;
        if (count == 1u)
        {
            if (types[0] == 2u)
            {
                x = 800;
                y = values[0];
            }
            else
            {
                x = values[0];
                if (types[0] == 3u) y = 800;
            }
            if (types[0] == 4u && percentages[0] == 0u)
                flags &= (uint16_t)~ATHENA_CSS1_BACKGROUND_POSITION_X_PERCENT;
            return true;
        }
        return css1_background_position_pair(data + begins[0], sizes[0],
            data + begins[1], sizes[1], style, x, y, flags);
    }

    bool layout_builder::css1_background_shorthand(const semantic_builder& semantic,
        const athena_css_declaration_t& declaration, const computed_style& style,
        computed_style& expanded) ATHENA_NOEXCEPT
    {
        struct token { uint32_t begin; uint32_t size; };
        const athena_interned_string_t& text = semantic.strings_[declaration.value_id];
        const uint8_t* data = semantic.pool_.data() + text.offset;
        token tokens[8];
        uint8_t count = 0u;
        uint32_t cursor = 0u;
        while (cursor < text.size)
        {
            while (cursor < text.size && layout_space(data[cursor])) ++cursor;
            if (cursor == text.size) break;
            if (count == 8u) return false;
            const uint32_t begin = cursor;
            uint8_t quote = 0u;
            uint16_t depth = 0u;
            while (cursor < text.size)
            {
                const uint8_t value = data[cursor];
                if (quote != 0u)
                {
                    if (value == quote) quote = 0u;
                }
                else if (value == (uint8_t)'\'' || value == (uint8_t)'"') quote = value;
                else if (value == (uint8_t)'(') ++depth;
                else if (value == (uint8_t)')')
                {
                    if (depth == 0u) return false;
                    --depth;
                }
                else if (depth == 0u && layout_space(value)) break;
                ++cursor;
            }
            if (quote != 0u || depth != 0u) return false;
            tokens[count].begin = begin;
            tokens[count].size = cursor - begin;
            ++count;
        }
        if (count == 0u) return false;
        expanded = style;
        expanded.background = 0u;
        expanded.background_image = ATHENA_INVALID_ID16;
        expanded.background_repeat = ATHENA_CSS1_BACKGROUND_REPEAT_X |
            ATHENA_CSS1_BACKGROUND_REPEAT_Y;
        expanded.background_position_flags = ATHENA_CSS1_BACKGROUND_POSITION_X_PERCENT |
            ATHENA_CSS1_BACKGROUND_POSITION_Y_PERCENT;
        expanded.background_position_x_q4 = 0;
        expanded.background_position_y_q4 = 0;
        uint8_t seen = 0u;
        uint8_t position_count = 0u;
        token positions[2];
        for (uint8_t index = 0u; index < count; ++index)
        {
            const uint8_t* token_data = data + tokens[index].begin;
            const uint32_t token_size = tokens[index].size;
            if (semantic_builder::equal_literal(token_data, token_size, "none", 4u, true))
            {
                if ((seen & 2u) != 0u) return false;
                seen |= 2u;
                expanded.background_image = ATHENA_INVALID_ID16;
                continue;
            }
            if (token_size >= 5u && semantic_builder::equal_literal(token_data, 4u,
                "url(", 4u, true) && token_data[token_size - 1u] == (uint8_t)')')
            {
                if ((seen & 2u) != 0u) return false;
                seen |= 2u;
                expanded.background_image = find_bytes(semantic, token_data, token_size, false);
                if (expanded.background_image == ATHENA_INVALID_ID16) return false;
                continue;
            }
            if (semantic_builder::equal_literal(token_data, token_size, "repeat", 6u, true) ||
                semantic_builder::equal_literal(token_data, token_size, "repeat-x", 8u, true) ||
                semantic_builder::equal_literal(token_data, token_size, "repeat-y", 8u, true) ||
                semantic_builder::equal_literal(token_data, token_size, "no-repeat", 9u, true))
            {
                if ((seen & 4u) != 0u) return false;
                seen |= 4u;
                if (token_size == 9u) expanded.background_repeat = 0u;
                else if (token_size == 6u)
                    expanded.background_repeat = ATHENA_CSS1_BACKGROUND_REPEAT_X |
                        ATHENA_CSS1_BACKGROUND_REPEAT_Y;
                else expanded.background_repeat = token_data[7] == (uint8_t)'x' ?
                    (uint16_t)ATHENA_CSS1_BACKGROUND_REPEAT_X :
                    (uint16_t)ATHENA_CSS1_BACKGROUND_REPEAT_Y;
                continue;
            }
            if (semantic_builder::equal_literal(token_data, token_size, "fixed", 5u, true) ||
                semantic_builder::equal_literal(token_data, token_size, "scroll", 6u, true))
            {
                if ((seen & 8u) != 0u) return false;
                seen |= 8u;
                if (token_size == 5u)
                    expanded.background_position_flags |= ATHENA_CSS1_BACKGROUND_ATTACHMENT_FIXED;
                else expanded.background_position_flags &=
                    (uint16_t)~ATHENA_CSS1_BACKGROUND_ATTACHMENT_FIXED;
                continue;
            }
            const uint16_t string_id = find_bytes(semantic, token_data, token_size, false);
            if (string_id != ATHENA_INVALID_ID16)
            {
                uint32_t color = 0u;
                if (css1_color_value(semantic, string_id, true, color) == ATHENA_STATUS_SUCCESS)
                {
                    if ((seen & 1u) != 0u) return false;
                    seen |= 1u;
                    expanded.background = color;
                    continue;
                }
            }
            if (position_count == 2u) return false;
            positions[position_count].begin = tokens[index].begin;
            positions[position_count].size = tokens[index].size;
            ++position_count;
        }
        const uint16_t attachment = expanded.background_position_flags &
            ATHENA_CSS1_BACKGROUND_ATTACHMENT_FIXED;
        if (position_count == 1u)
        {
            if (!css1_background_position_value(data + positions[0].begin,
                positions[0].size, style, expanded.background_position_x_q4,
                expanded.background_position_y_q4, expanded.background_position_flags)) return false;
        }
        else if (position_count == 2u)
        {
            if (!css1_background_position_pair(data + positions[0].begin,
                positions[0].size, data + positions[1].begin, positions[1].size, style,
                expanded.background_position_x_q4, expanded.background_position_y_q4,
                expanded.background_position_flags)) return false;
        }
        expanded.background_position_flags |= attachment;
        return true;
    }

    bool layout_builder::css1_decoration_data(const semantic_builder& semantic,
        uint16_t string_id, uint16_t parent, uint16_t& flags) ATHENA_NOEXCEPT
    {
        const athena_interned_string_t& text = semantic.strings_[string_id];
        const uint8_t* data = semantic.pool_.data() + text.offset;
        if (semantic_builder::equal_literal(data, text.size, "inherit", 7u, true))
        {
            flags = parent;
            return true;
        }
        if (semantic_builder::equal_literal(data, text.size, "none", 4u, true))
        {
            flags = 0u;
            return true;
        }
        uint32_t cursor = 0u;
        uint16_t result = 0u;
        uint8_t count = 0u;
        while (cursor < text.size)
        {
            while (cursor < text.size && layout_space(data[cursor])) ++cursor;
            if (cursor == text.size) break;
            const uint32_t begin = cursor;
            while (cursor < text.size && !layout_space(data[cursor])) ++cursor;
            const uint32_t size = cursor - begin;
            uint16_t flag = 0u;
            if (semantic_builder::equal_literal(data + begin, size, "underline", 9u, true))
                flag = ATHENA_CSS1_TEXT_DECORATION_UNDERLINE;
            else if (semantic_builder::equal_literal(data + begin, size, "overline", 8u, true))
                flag = ATHENA_CSS1_TEXT_DECORATION_OVERLINE;
            else if (semantic_builder::equal_literal(data + begin, size, "line-through", 12u, true))
                flag = ATHENA_CSS1_TEXT_DECORATION_LINE_THROUGH;
            else if (semantic_builder::equal_literal(data + begin, size, "blink", 5u, true))
                flag = ATHENA_CSS1_TEXT_DECORATION_BLINK;
            else return false;
            if ((result & flag) != 0u || count == 4u) return false;
            result = (uint16_t)(result | flag);
            ++count;
        }
        if (count == 0u) return false;
        flags = result;
        return true;
    }

    bool layout_builder::css1_transform_data(const semantic_builder& semantic,
        uint16_t string_id, uint16_t parent, uint16_t& flags) ATHENA_NOEXCEPT
    {
        const athena_interned_string_t& text = semantic.strings_[string_id];
        const uint8_t* data = semantic.pool_.data() + text.offset;
        if (semantic_builder::equal_literal(data, text.size, "inherit", 7u, true))
            flags = parent;
        else if (semantic_builder::equal_literal(data, text.size, "none", 4u, true))
            flags = ATHENA_CSS1_TEXT_TRANSFORM_NONE;
        else if (semantic_builder::equal_literal(data, text.size, "capitalize", 10u, true))
            flags = ATHENA_CSS1_TEXT_TRANSFORM_CAPITALIZE;
        else if (semantic_builder::equal_literal(data, text.size, "uppercase", 9u, true))
            flags = ATHENA_CSS1_TEXT_TRANSFORM_UPPERCASE;
        else if (semantic_builder::equal_literal(data, text.size, "lowercase", 9u, true))
            flags = ATHENA_CSS1_TEXT_TRANSFORM_LOWERCASE;
        else return false;
        return true;
    }

    uint32_t layout_builder::css1_transform_codepoint(uint32_t codepoint, uint16_t flags,
        uint8_t word_start) ATHENA_NOEXCEPT
    {
        if (flags == ATHENA_CSS1_TEXT_TRANSFORM_UPPERCASE ||
            (flags == ATHENA_CSS1_TEXT_TRANSFORM_CAPITALIZE && word_start != 0u))
        {
            if (codepoint >= 0x61u && codepoint <= 0x7Au) return codepoint - 0x20u;
            if ((codepoint >= 0xE0u && codepoint <= 0xF6u) ||
                (codepoint >= 0xF8u && codepoint <= 0xFEu)) return codepoint - 0x20u;
            if (codepoint == 0xFFu) return 0x178u;
            if ((codepoint >= 0x3B1u && codepoint <= 0x3C1u) ||
                (codepoint >= 0x3C3u && codepoint <= 0x3CBu)) return codepoint - 0x20u;
            if (codepoint == 0x3C2u) return 0x3A3u;
            if ((codepoint >= 0x430u && codepoint <= 0x44Fu) ||
                (codepoint >= 0x450u && codepoint <= 0x45Fu)) return codepoint - 0x20u;
        }
        else if (flags == ATHENA_CSS1_TEXT_TRANSFORM_LOWERCASE)
        {
            if (codepoint >= 0x41u && codepoint <= 0x5Au) return codepoint + 0x20u;
            if ((codepoint >= 0xC0u && codepoint <= 0xD6u) ||
                (codepoint >= 0xD8u && codepoint <= 0xDEu)) return codepoint + 0x20u;
            if (codepoint == 0x178u) return 0xFFu;
            if ((codepoint >= 0x391u && codepoint <= 0x3A1u) ||
                (codepoint >= 0x3A3u && codepoint <= 0x3ABu)) return codepoint + 0x20u;
            if ((codepoint >= 0x400u && codepoint <= 0x40Fu) ||
                (codepoint >= 0x410u && codepoint <= 0x42Fu)) return codepoint + 0x20u;
        }
        return codepoint;
    }

    bool layout_builder::css1_align_data(const semantic_builder& semantic,
        uint16_t string_id, uint8_t parent, uint8_t& align) ATHENA_NOEXCEPT
    {
        const athena_interned_string_t& text = semantic.strings_[string_id];
        const uint8_t* data = semantic.pool_.data() + text.offset;
        if (semantic_builder::equal_literal(data, text.size, "inherit", 7u, true))
            align = parent;
        else if (semantic_builder::equal_literal(data, text.size, "left", 4u, true))
            align = (uint8_t)ATHENA_CSS1_TEXT_ALIGN_LEFT;
        else if (semantic_builder::equal_literal(data, text.size, "center", 6u, true))
            align = (uint8_t)ATHENA_CSS1_TEXT_ALIGN_CENTER;
        else if (semantic_builder::equal_literal(data, text.size, "right", 5u, true))
            align = (uint8_t)ATHENA_CSS1_TEXT_ALIGN_RIGHT;
        else if (semantic_builder::equal_literal(data, text.size, "justify", 7u, true))
            align = (uint8_t)ATHENA_CSS1_TEXT_ALIGN_JUSTIFY;
        else return false;
        return true;
    }

    bool layout_builder::css1_indent_data(const semantic_builder& semantic,
        const athena_css_declaration_t& declaration, const computed_style& style,
        int16_t& value, uint16_t& flags) ATHENA_NOEXCEPT
    {
        if (string_equal(semantic, declaration.value_id, "inherit"))
        {
            value = style.parent_text_indent_q4;
            flags = style.parent_text_indent_flags;
            return true;
        }
        const athena_interned_string_t& text = semantic.strings_[declaration.value_id];
        uint16_t percent = 0u;
        if (css1_background_position_atom(semantic.pool_.data() + text.offset,
            text.size, style, value, percent) != 4u) return false;
        flags = percent != 0u ? (uint16_t)ATHENA_CSS1_TEXT_INDENT_PERCENT : 0u;
        return true;
    }

    bool layout_builder::css1_vertical_align_data(const semantic_builder& semantic,
        const athena_css_declaration_t& declaration, const computed_style& style,
        int16_t& value, uint16_t& kind) ATHENA_NOEXCEPT
    {
        const athena_interned_string_t& text = semantic.strings_[declaration.value_id];
        const uint8_t* data = semantic.pool_.data() + text.offset;
        value = 0;
        if (semantic_builder::equal_literal(data, text.size, "inherit", 7u, true))
        {
            value = style.parent_vertical_align_q4;
            kind = style.parent_vertical_align_kind;
            return true;
        }
        kind = ATHENA_CSS1_VERTICAL_ALIGN_BASELINE;
        if (semantic_builder::equal_literal(data, text.size, "baseline", 8u, true)) return true;
        if (semantic_builder::equal_literal(data, text.size, "sub", 3u, true))
            kind = ATHENA_CSS1_VERTICAL_ALIGN_SUB;
        else if (semantic_builder::equal_literal(data, text.size, "super", 5u, true))
            kind = ATHENA_CSS1_VERTICAL_ALIGN_SUPER;
        else if (semantic_builder::equal_literal(data, text.size, "text-top", 8u, true))
            kind = ATHENA_CSS1_VERTICAL_ALIGN_TEXT_TOP;
        else if (semantic_builder::equal_literal(data, text.size, "text-bottom", 11u, true))
            kind = ATHENA_CSS1_VERTICAL_ALIGN_TEXT_BOTTOM;
        else if (semantic_builder::equal_literal(data, text.size, "middle", 6u, true))
            kind = ATHENA_CSS1_VERTICAL_ALIGN_MIDDLE;
        else if (semantic_builder::equal_literal(data, text.size, "top", 3u, true))
            kind = ATHENA_CSS1_VERTICAL_ALIGN_TOP;
        else if (semantic_builder::equal_literal(data, text.size, "bottom", 6u, true))
            kind = ATHENA_CSS1_VERTICAL_ALIGN_BOTTOM;
        else
        {
            uint16_t percent = 0u;
            if (css1_background_position_atom(data, text.size, style, value, percent) != 4u)
                return false;
            kind = ATHENA_CSS1_VERTICAL_ALIGN_LENGTH;
            if (percent != 0u) kind |= ATHENA_CSS1_VERTICAL_ALIGN_PERCENT;
        }
        return true;
    }

    float layout_builder::css1_vertical_raise(const computed_style& style) ATHENA_NOEXCEPT
    {
        const uint16_t kind = style.vertical_align_kind & ATHENA_CSS1_VERTICAL_ALIGN_KIND_MASK;
        const float size = style.font_size_exact / 16.0f;
        if (kind == ATHENA_CSS1_VERTICAL_ALIGN_LENGTH)
        {
            if ((style.vertical_align_kind & ATHENA_CSS1_VERTICAL_ALIGN_PERCENT) != 0u)
                return ((float)style.line_height_q4 / 16.0f) *
                    ((float)style.vertical_align_q4 / 1600.0f);
            return (float)style.vertical_align_q4 / 16.0f;
        }
        if (kind == ATHENA_CSS1_VERTICAL_ALIGN_SUB) return size * (-67.0f / 16.0f);
        if (kind == ATHENA_CSS1_VERTICAL_ALIGN_SUPER) return size * (405.0f / 64.0f);
        if (kind == ATHENA_CSS1_VERTICAL_ALIGN_TEXT_BOTTOM) return size;
        if (kind == ATHENA_CSS1_VERTICAL_ALIGN_MIDDLE) return size * (-69.0f / 64.0f);
        return 0.0f;
    }

    bool layout_builder::css1_margin_data(const semantic_builder& semantic, uint16_t string_id,
        const computed_style& style, int16_t* values, uint8_t& flags) ATHENA_NOEXCEPT
    {
        if (string_equal(semantic, string_id, "inherit"))
        {
            for (uint8_t side = 0u; side < 4u; ++side) values[side] = style.parent_margin_q4[side];
            flags = style.parent_margin_flags;
            return true;
        }
        const athena_interned_string_t& text = semantic.strings_[string_id];
        const uint8_t* data = semantic.pool_.data() + text.offset;
        int16_t parsed[4];
        uint8_t kinds[4];
        uint8_t count = 0u;
        uint32_t cursor = 0u;
        while (cursor < text.size)
        {
            while (cursor < text.size && layout_space(data[cursor])) ++cursor;
            if (cursor == text.size) break;
            if (count == 4u) return false;
            const uint32_t begin = cursor;
            while (cursor < text.size && !layout_space(data[cursor])) ++cursor;
            const uint32_t size = cursor - begin;
            if (semantic_builder::equal_literal(data + begin, size, "auto", 4u, true))
            {
                parsed[count] = 0;
                kinds[count] = 2u;
            }
            else
            {
                uint16_t percent = 0u;
                if (css1_background_position_atom(data + begin, size, style,
                    parsed[count], percent) != 4u) return false;
                kinds[count] = percent != 0u ? 1u : 0u;
            }
            ++count;
        }
        if (count == 0u) return false;
        const uint8_t indices[4] = {0u, (uint8_t)(count > 1u ? 1u : 0u),
            (uint8_t)(count > 2u ? 2u : 0u),
            (uint8_t)(count > 3u ? 3u : (count > 1u ? 1u : 0u))};
        flags = 0u;
        for (uint8_t side = 0u; side < 4u; ++side)
        {
            values[side] = parsed[indices[side]];
            if (kinds[indices[side]] == 1u) flags |= (uint8_t)(1u << side);
            else if (kinds[indices[side]] == 2u) flags |= (uint8_t)(1u << (side + 4u));
        }
        return true;
    }

    float layout_builder::css1_margin_side(const computed_style& style, uint8_t side,
        float parent_width) ATHENA_NOEXCEPT
    {
        const uint8_t percent = (uint8_t)(1u << side);
        const uint8_t automatic = (uint8_t)(1u << (side + 4u));
        if ((style.margin_flags & automatic) != 0u) return 0.0f;
        if ((style.margin_flags & percent) != 0u)
            return parent_width * ((float)style.margin_q4[side] / 1600.0f);
        return (float)style.margin_q4[side] / 16.0f;
    }

    bool layout_builder::css1_padding_data(const semantic_builder& semantic, uint16_t string_id,
        const computed_style& style, int16_t* values, uint8_t& flags) ATHENA_NOEXCEPT
    {
        if (string_equal(semantic, string_id, "inherit"))
        {
            for (uint8_t side = 0u; side < 4u; ++side) values[side] = style.parent_padding_q4[side];
            flags = style.parent_padding_flags;
            return true;
        }
        if (!css1_margin_data(semantic, string_id, style, values, flags) ||
            (flags & ATHENA_CSS1_MARGIN_AUTO_MASK) != 0u) return false;
        for (uint8_t side = 0u; side < 4u; ++side)
            if (values[side] < 0) return false;
        return true;
    }

    float layout_builder::css1_padding_side(const computed_style& style, uint8_t side,
        float parent_width) ATHENA_NOEXCEPT
    {
        if ((style.padding_flags & (uint8_t)(1u << side)) != 0u)
            return parent_width * ((float)style.padding_q4[side] / 1600.0f);
        return (float)style.padding_q4[side] / 16.0f;
    }

    bool layout_builder::css1_border_width_atom(const uint8_t* data, uint32_t size,
        const computed_style& style, uint16_t& output) ATHENA_NOEXCEPT
    {
        if (semantic_builder::equal_literal(data, size, "thin", 4u, true)) output = 16u;
        else if (semantic_builder::equal_literal(data, size, "medium", 6u, true)) output = 48u;
        else if (semantic_builder::equal_literal(data, size, "thick", 5u, true)) output = 80u;
        else
        {
            int16_t value = 0;
            uint16_t percent = 0u;
            if (css1_background_position_atom(data, size, style, value, percent) != 4u ||
                percent != 0u || value < 0) return false;
            output = (uint16_t)value;
        }
        return true;
    }

    bool layout_builder::css1_border_width_data(const semantic_builder& semantic, uint16_t string_id,
        const computed_style& style, uint16_t* values) ATHENA_NOEXCEPT
    {
        if (string_equal(semantic, string_id, "inherit"))
        {
            for (uint8_t side = 0u; side < 4u; ++side) values[side] = style.parent_border_width_q4[side];
            return true;
        }
        const athena_interned_string_t& text = semantic.strings_[string_id];
        const uint8_t* data = semantic.pool_.data() + text.offset;
        uint16_t parsed[4];
        uint8_t count = 0u;
        uint32_t cursor = 0u;
        while (cursor < text.size)
        {
            while (cursor < text.size && layout_space(data[cursor])) ++cursor;
            if (cursor == text.size) break;
            if (count == 4u) return false;
            const uint32_t begin = cursor;
            while (cursor < text.size && !layout_space(data[cursor])) ++cursor;
            if (!css1_border_width_atom(data + begin, cursor - begin, style, parsed[count])) return false;
            ++count;
        }
        if (count == 0u) return false;
        const uint8_t indices[4] = {0u, (uint8_t)(count > 1u ? 1u : 0u),
            (uint8_t)(count > 2u ? 2u : 0u),
            (uint8_t)(count > 3u ? 3u : (count > 1u ? 1u : 0u))};
        for (uint8_t side = 0u; side < 4u; ++side) values[side] = parsed[indices[side]];
        return true;
    }

    bool layout_builder::css1_border_style_atom(const uint8_t* data, uint32_t size,
        uint8_t& value) ATHENA_NOEXCEPT
    {
        struct style_name { const char* name; uint8_t style; };
        static const style_name names[] = {
            {"none", ATHENA_CSS1_BORDER_STYLE_NONE}, {"hidden", ATHENA_CSS1_BORDER_STYLE_HIDDEN},
            {"dotted", ATHENA_CSS1_BORDER_STYLE_DOTTED}, {"dashed", ATHENA_CSS1_BORDER_STYLE_DASHED},
            {"solid", ATHENA_CSS1_BORDER_STYLE_SOLID}, {"double", ATHENA_CSS1_BORDER_STYLE_DOUBLE},
            {"groove", ATHENA_CSS1_BORDER_STYLE_GROOVE}, {"ridge", ATHENA_CSS1_BORDER_STYLE_RIDGE},
            {"inset", ATHENA_CSS1_BORDER_STYLE_INSET}, {"outset", ATHENA_CSS1_BORDER_STYLE_OUTSET}
        };
        for (uint8_t index = 0u; index < sizeof(names) / sizeof(names[0]); ++index)
            if (semantic_builder::equal_literal(data, size, names[index].name,
                (uint32_t)strlen(names[index].name), true))
            {
                value = names[index].style;
                return true;
            }
        return false;
    }

    bool layout_builder::css1_border_style_data(const semantic_builder& semantic, uint16_t string_id,
        const computed_style& style, uint8_t* styles) ATHENA_NOEXCEPT
    {
        if (string_equal(semantic, string_id, "inherit"))
        {
            for (uint8_t side = 0u; side < 4u; ++side) styles[side] = style.parent_border_styles[side];
            return true;
        }
        const athena_interned_string_t& text = semantic.strings_[string_id];
        const uint8_t* data = semantic.pool_.data() + text.offset;
        uint8_t parsed[4];
        uint8_t count = 0u;
        uint32_t cursor = 0u;
        while (cursor < text.size)
        {
            while (cursor < text.size && layout_space(data[cursor])) ++cursor;
            if (cursor == text.size) break;
            if (count == 4u) return false;
            const uint32_t begin = cursor;
            while (cursor < text.size && !layout_space(data[cursor])) ++cursor;
            if (!css1_border_style_atom(data + begin, cursor - begin, parsed[count])) return false;
            ++count;
        }
        if (count == 0u) return false;
        const uint8_t indices[4] = {0u, (uint8_t)(count > 1u ? 1u : 0u),
            (uint8_t)(count > 2u ? 2u : 0u),
            (uint8_t)(count > 3u ? 3u : (count > 1u ? 1u : 0u))};
        for (uint8_t side = 0u; side < 4u; ++side) styles[side] = parsed[indices[side]];
        return true;
    }

    float layout_builder::css1_border_side(const computed_style& style, uint8_t side) ATHENA_NOEXCEPT
    {
        const uint8_t visible = style.css1_border_style_profile != 0u ?
            (uint8_t)(style.border_styles[side] > ATHENA_CSS1_BORDER_STYLE_HIDDEN) :
            (uint8_t)((style.border_solid_flags & (uint8_t)(1u << side)) != 0u);
        return visible != 0u ? (float)(style.border_width_q4[side] / 16u) : 0.0f;
    }

    bool layout_builder::css1_border_color_atom(const uint8_t* data, uint32_t size,
        const computed_style& style, uint32_t& color) ATHENA_NOEXCEPT
    {
        if (semantic_builder::equal_literal(data, size, "currentcolor", 12u, true))
        {
            color = style.color;
            return true;
        }
        if (semantic_builder::equal_literal(data, size, "transparent", 11u, true))
        {
            color = 0u;
            return true;
        }
        struct named_color { const char* name; uint32_t rgba; };
        static const named_color names[] = {
            {"aqua", 0x00FFFFFFu}, {"black", 0x000000FFu}, {"blue", 0x0000FFFFu},
            {"fuchsia", 0xFF00FFFFu}, {"gray", 0x808080FFu}, {"green", 0x008000FFu},
            {"lime", 0x00FF00FFu}, {"maroon", 0x800000FFu}, {"navy", 0x000080FFu},
            {"olive", 0x808000FFu}, {"purple", 0x800080FFu}, {"red", 0xFF0000FFu},
            {"silver", 0xC0C0C0FFu}, {"teal", 0x008080FFu}, {"white", 0xFFFFFFFFu},
            {"yellow", 0xFFFF00FFu}
        };
        for (uint16_t index = 0u; index < sizeof(names) / sizeof(names[0]); ++index)
            if (semantic_builder::equal_literal(data, size, names[index].name,
                (uint32_t)strlen(names[index].name), true))
            {
                color = names[index].rgba;
                return true;
            }
        if (size != 0u && data[0] == (uint8_t)'#')
        {
            if (size != 4u && size != 7u) return false;
            uint8_t components[3] = {0u, 0u, 0u};
            for (uint32_t index = 1u; index < size; ++index)
            {
                const uint8_t c = data[index];
                uint8_t value = 0u;
                if (c >= (uint8_t)'0' && c <= (uint8_t)'9') value = (uint8_t)(c - (uint8_t)'0');
                else if (c >= (uint8_t)'a' && c <= (uint8_t)'f') value = (uint8_t)(c - (uint8_t)'a' + 10u);
                else if (c >= (uint8_t)'A' && c <= (uint8_t)'F') value = (uint8_t)(c - (uint8_t)'A' + 10u);
                else return false;
                if (size == 4u) components[index - 1u] = (uint8_t)(value * 17u);
                else components[(index - 1u) / 2u] =
                    (uint8_t)(components[(index - 1u) / 2u] * 16u + value);
            }
            color = ((uint32_t)components[0] << 24u) | ((uint32_t)components[1] << 16u) |
                ((uint32_t)components[2] << 8u) | 255u;
            return true;
        }
        if (size < 6u || !semantic_builder::equal_literal(data, 4u, "rgb(", 4u, true) ||
            data[size - 1u] != (uint8_t)')') return false;
        uint8_t components[3] = {0u, 0u, 0u};
        uint32_t cursor = 4u;
        for (uint8_t channel = 0u; channel < 3u; ++channel)
        {
            while (cursor < size && layout_space(data[cursor])) ++cursor;
            const uint32_t begin = cursor;
            while (cursor < size && data[cursor] != (uint8_t)',' && data[cursor] != (uint8_t)')') ++cursor;
            uint32_t end = cursor;
            while (end > begin && layout_space(data[end - 1u])) --end;
            if (end == begin) return false;
            const bool percent = data[end - 1u] == (uint8_t)'%';
            if (percent)
            {
                --end;
                if (end == begin || layout_space(data[end - 1u])) return false;
            }
            if (!percent)
                for (uint32_t index = begin; index < end; ++index)
                {
                    const uint8_t value = data[index];
                    if ((value >= (uint8_t)'0' && value <= (uint8_t)'9') ||
                        ((value == (uint8_t)'+' || value == (uint8_t)'-') && index == begin)) continue;
                    return false;
                }
            uint32_t number_begin = begin;
            bool negative = false;
            if (data[number_begin] == (uint8_t)'+' || data[number_begin] == (uint8_t)'-')
            {
                negative = data[number_begin] == (uint8_t)'-';
                ++number_begin;
            }
            float number = 0.0f;
            if (number_begin == end || !layout_number(data + number_begin,
                end - number_begin, number)) return false;
            if (negative) number = -number;
            const float maximum = percent ? 100.0f : 255.0f;
            if (number < 0.0f) number = 0.0f;
            if (number > maximum) number = maximum;
            const float scaled = percent ? number * 255.0f / 100.0f : number;
            components[channel] = (uint8_t)(scaled + 0.5f);
            while (cursor < size && layout_space(data[cursor])) ++cursor;
            if (channel != 2u)
            {
                if (cursor >= size || data[cursor] != (uint8_t)',') return false;
                ++cursor;
            }
            else if (cursor != size - 1u || data[cursor] != (uint8_t)')') return false;
        }
        color = ((uint32_t)components[0] << 24u) | ((uint32_t)components[1] << 16u) |
            ((uint32_t)components[2] << 8u) | 255u;
        return true;
    }

    bool layout_builder::css1_border_color_data(const semantic_builder& semantic, uint16_t string_id,
        const computed_style& style, uint32_t* colors) ATHENA_NOEXCEPT
    {
        if (string_equal(semantic, string_id, "inherit"))
        {
            for (uint8_t side = 0u; side < 4u; ++side) colors[side] = style.parent_border_colors[side];
            return true;
        }
        const athena_interned_string_t& text = semantic.strings_[string_id];
        const uint8_t* data = semantic.pool_.data() + text.offset;
        uint32_t parsed[4];
        uint8_t count = 0u;
        uint32_t cursor = 0u;
        while (cursor < text.size)
        {
            while (cursor < text.size && layout_space(data[cursor])) ++cursor;
            if (cursor == text.size) break;
            if (count == 4u) return false;
            const uint32_t begin = cursor;
            while (cursor < text.size && !layout_space(data[cursor])) ++cursor;
            const uint32_t size = cursor - begin;
            if (semantic_builder::equal_literal(data + begin, size, "currentcolor", 12u, true))
                parsed[count] = style.color;
            else if (!css1_border_color_atom(data + begin, size, style, parsed[count])) return false;
            ++count;
        }
        if (count == 0u) return false;
        const uint8_t indices[4] = {0u, (uint8_t)(count > 1u ? 1u : 0u),
            (uint8_t)(count > 2u ? 2u : 0u),
            (uint8_t)(count > 3u ? 3u : (count > 1u ? 1u : 0u))};
        for (uint8_t side = 0u; side < 4u; ++side) colors[side] = parsed[indices[side]];
        return true;
    }

    bool layout_builder::css1_border_shorthand_data(const semantic_builder& semantic,
        uint16_t string_id, const computed_style& style, uint16_t* widths,
        uint8_t* styles, uint32_t* colors, uint8_t& color_flags) ATHENA_NOEXCEPT
    {
        if (string_equal(semantic, string_id, "inherit"))
        {
            for (uint8_t side = 0u; side < 4u; ++side)
            {
                widths[side] = style.parent_border_width_q4[side];
                styles[side] = style.parent_border_styles[side];
                colors[side] = style.parent_border_colors[side];
            }
            color_flags = style.parent_border_color_flags;
            return true;
        }
        for (uint8_t side = 0u; side < 4u; ++side)
        {
            widths[side] = 48u;
            styles[side] = (uint8_t)ATHENA_CSS1_BORDER_STYLE_NONE;
            colors[side] = style.color;
        }
        color_flags = 0u;
        const athena_interned_string_t& text = semantic.strings_[string_id];
        const uint8_t* data = semantic.pool_.data() + text.offset;
        uint8_t seen = 0u;
        uint8_t count = 0u;
        uint32_t cursor = 0u;
        while (cursor < text.size)
        {
            while (cursor < text.size && layout_space(data[cursor])) ++cursor;
            if (cursor == text.size) break;
            if (++count > 3u) return false;
            const uint32_t begin = cursor;
            while (cursor < text.size && !layout_space(data[cursor])) ++cursor;
            const uint32_t size = cursor - begin;
            uint8_t parsed_style = 0u;
            uint16_t parsed_width = 0u;
            uint32_t parsed_color = 0u;
            if ((seen & 2u) == 0u && css1_border_style_atom(data + begin, size, parsed_style))
            {
                for (uint8_t side = 0u; side < 4u; ++side) styles[side] = parsed_style;
                seen |= 2u;
                continue;
            }
            if ((seen & 1u) == 0u && css1_border_width_atom(data + begin, size, style, parsed_width))
            {
                for (uint8_t side = 0u; side < 4u; ++side) widths[side] = parsed_width;
                seen |= 1u;
                continue;
            }
            const bool current = semantic_builder::equal_literal(data + begin, size,
                "currentcolor", 12u, true);
            if ((seen & 4u) == 0u && (current || css1_border_color_atom(data + begin, size,
                style, parsed_color)))
            {
                for (uint8_t side = 0u; side < 4u; ++side)
                    colors[side] = current ? style.color : parsed_color;
                color_flags = current ? 0u : (uint8_t)ATHENA_CSS1_BORDER_SOLID_MASK;
                seen |= 4u;
                continue;
            }
            return false;
        }
        return count != 0u;
    }

    bool layout_builder::css1_list_type_atom(const uint8_t* data, uint32_t size,
        uint8_t& type) ATHENA_NOEXCEPT
    {
        if (semantic_builder::equal_literal(data, size, "disc", 4u, true))
            type = ATHENA_CSS1_LIST_DISC;
        else if (semantic_builder::equal_literal(data, size, "circle", 6u, true))
            type = ATHENA_CSS1_LIST_CIRCLE;
        else if (semantic_builder::equal_literal(data, size, "square", 6u, true))
            type = ATHENA_CSS1_LIST_SQUARE;
        else if (semantic_builder::equal_literal(data, size, "decimal", 7u, true))
            type = ATHENA_CSS1_LIST_DECIMAL;
        else if (semantic_builder::equal_literal(data, size, "lower-roman", 11u, true))
            type = ATHENA_CSS1_LIST_LOWER_ROMAN;
        else if (semantic_builder::equal_literal(data, size, "upper-roman", 11u, true))
            type = ATHENA_CSS1_LIST_UPPER_ROMAN;
        else if (semantic_builder::equal_literal(data, size, "lower-alpha", 11u, true))
            type = ATHENA_CSS1_LIST_LOWER_ALPHA;
        else if (semantic_builder::equal_literal(data, size, "upper-alpha", 11u, true))
            type = ATHENA_CSS1_LIST_UPPER_ALPHA;
        else if (semantic_builder::equal_literal(data, size, "none", 4u, true))
            type = ATHENA_CSS1_LIST_NONE;
        else return false;
        return true;
    }

    bool layout_builder::css1_list_shorthand(const semantic_builder& semantic,
        const athena_css_declaration_t& declaration, const computed_style& style,
        computed_style& expanded) ATHENA_NOEXCEPT
    {
        expanded = style;
        if (string_equal(semantic, declaration.value_id, "inherit"))
        {
            expanded.list_type = style.parent_list_type;
            expanded.list_position = style.parent_list_position;
            expanded.list_image = style.parent_list_image;
            expanded.list_image_resource = style.parent_list_image_resource;
            return true;
        }
        struct token { uint32_t begin; uint32_t size; };
        const athena_interned_string_t& text = semantic.strings_[declaration.value_id];
        const uint8_t* data = semantic.pool_.data() + text.offset;
        token tokens[3];
        uint8_t count = 0u;
        uint32_t cursor = 0u;
        while (cursor < text.size)
        {
            while (cursor < text.size && layout_space(data[cursor])) ++cursor;
            if (cursor == text.size) break;
            if (count == 3u) return false;
            const uint32_t begin = cursor;
            uint8_t quote = 0u;
            uint16_t depth = 0u;
            while (cursor < text.size)
            {
                const uint8_t value = data[cursor];
                if (quote != 0u)
                {
                    if (value == quote) quote = 0u;
                }
                else if (value == (uint8_t)'\'' || value == (uint8_t)'"') quote = value;
                else if (value == (uint8_t)'(') ++depth;
                else if (value == (uint8_t)')')
                {
                    if (depth == 0u) return false;
                    --depth;
                }
                else if (depth == 0u && layout_space(value)) break;
                ++cursor;
            }
            if (quote != 0u || depth != 0u) return false;
            tokens[count].begin = begin;
            tokens[count].size = cursor - begin;
            ++count;
        }
        if (count == 0u) return false;
        expanded.list_type = ATHENA_CSS1_LIST_DISC;
        expanded.list_position = ATHENA_CSS1_LIST_OUTSIDE;
        expanded.list_image = ATHENA_INVALID_ID16;
        expanded.list_image_resource = ATHENA_INVALID_ID16;
        uint8_t seen = 0u;
        uint8_t none_count = 0u;
        for (uint8_t index = 0u; index < count; ++index)
        {
            const uint8_t* token_data = data + tokens[index].begin;
            const uint32_t token_size = tokens[index].size;
            if (semantic_builder::equal_literal(token_data, token_size, "none", 4u, true))
            {
                ++none_count;
                continue;
            }
            if (token_size >= 5u && semantic_builder::equal_literal(token_data, 4u,
                "url(", 4u, true) && token_data[token_size - 1u] == (uint8_t)')')
            {
                if ((seen & 2u) != 0u) return false;
                seen |= 2u;
                expanded.list_image = find_bytes(semantic, token_data, token_size, false);
                if (expanded.list_image == ATHENA_INVALID_ID16) return false;
                continue;
            }
            uint8_t type = 0u;
            if (css1_list_type_atom(token_data, token_size, type))
            {
                if ((seen & 1u) != 0u) return false;
                seen |= 1u;
                expanded.list_type = type;
                continue;
            }
            if (semantic_builder::equal_literal(token_data, token_size, "inside", 6u, true) ||
                semantic_builder::equal_literal(token_data, token_size, "outside", 7u, true))
            {
                if ((seen & 4u) != 0u) return false;
                seen |= 4u;
                expanded.list_position = (uint8_t)(token_size == 6u ? ATHENA_CSS1_LIST_INSIDE :
                    ATHENA_CSS1_LIST_OUTSIDE);
                continue;
            }
            return false;
        }
        if (none_count > 2u || (none_count == 2u && (seen & 3u) != 0u) ||
            (none_count != 0u && (seen & 3u) == 3u)) return false;
        if (none_count != 0u)
        {
            if ((seen & 3u) == 0u)
            {
                expanded.list_type = ATHENA_CSS1_LIST_NONE;
                expanded.list_image = ATHENA_INVALID_ID16;
            }
            else if ((seen & 1u) == 0u)
                expanded.list_type = ATHENA_CSS1_LIST_NONE;
            else expanded.list_image = ATHENA_INVALID_ID16;
        }
        return true;
    }

    bool layout_builder::css1_box_dimension_data(const uint8_t* data, uint32_t size,
        bool percent_allowed, const computed_style& style, dimension& output) ATHENA_NOEXCEPT
    {
        if (semantic_builder::equal_literal(data, size, "auto", 4u, true))
        {
            output.kind = 0u;
            output.value = 0.0f;
            return true;
        }
        if (semantic_builder::equal_literal(data, size, "inherit", 7u, true)) return false;
        if (size != 0u && data[size - 1u] == (uint8_t)'%')
        {
            if (!percent_allowed || size == 1u) return false;
            float number = 0.0f;
            if (!layout_number(data, size - 1u, number)) return false;
            output.kind = 2u;
            output.value = number;
            return true;
        }
        uint16_t value_q4 = 0u;
        float value_exact = 0.0f;
        if (!css1_font_size_data(data, size, style.font_size_q4,
            style.font_size_exact, value_q4, value_exact)) return false;
        output.kind = 1u;
        output.value = (float)value_q4 / 16.0f;
        return true;
    }

    athena_status_t layout_builder::apply_declaration(
        const semantic_builder& semantic, const athena_css_declaration_t& declaration,
        computed_style& style, priority* priorities) ATHENA_NOEXCEPT
    {
        uint16_t property = 10u;
        if (string_equal(semantic, declaration.property_name_id, "display")) property = 0u;
        else if (string_equal(semantic, declaration.property_name_id, "color")) property = 1u;
        else if (string_equal(semantic, declaration.property_name_id, "background-color") ||
            string_equal(semantic, declaration.property_name_id, "background")) property = 2u;
        else if (string_equal(semantic, declaration.property_name_id, "width"))
            property = style.css1_box_size_profile != 0u ? 64u : 3u;
        else if (string_equal(semantic, declaration.property_name_id, "height"))
            property = style.css1_box_size_profile != 0u ? 65u : 4u;
        else if (string_equal(semantic, declaration.property_name_id, "padding")) property = 5u;
        else if (string_equal(semantic, declaration.property_name_id, "margin")) property = 6u;
        else if (string_equal(semantic, declaration.property_name_id, "font-size")) property = 7u;
        else if (string_equal(semantic, declaration.property_name_id, "background-image")) property = 8u;
        else if (string_equal(semantic, declaration.property_name_id, "overflow")) property = 9u;
        else if (string_equal(semantic, declaration.property_name_id, "position")) property = 11u;
        else if (string_equal(semantic, declaration.property_name_id, "font-family")) property = 14u;
        else if (string_equal(semantic, declaration.property_name_id, "font-weight")) property = 15u;
        else if (string_equal(semantic, declaration.property_name_id, "font-style")) property = 16u;
        else if (string_equal(semantic, declaration.property_name_id, "font-variant")) property = 17u;
        else if (style.css1_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "font")) property = 18u;
        else if (style.css1_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "line-height")) property = 19u;
        else if (style.css1_background_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "background-repeat")) property = 20u;
        else if (style.css1_background_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "background-position")) property = 21u;
        else if (style.css1_background_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "background-attachment")) property = 22u;
        else if (style.css1_spacing_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "word-spacing")) property = 23u;
        else if (style.css1_spacing_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "letter-spacing")) property = 24u;
        else if (style.css1_decoration_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "text-decoration")) property = 25u;
        else if (style.css1_transform_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "text-transform")) property = 26u;
        else if (style.css1_align_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "text-align")) property = 27u;
        else if (style.css1_indent_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "text-indent")) property = 28u;
        else if (style.css1_vertical_align_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "vertical-align")) property = 29u;
        else if (style.css1_margin_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "margin-top")) property = 30u;
        else if (style.css1_margin_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "margin-right")) property = 31u;
        else if (style.css1_margin_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "margin-bottom")) property = 32u;
        else if (style.css1_margin_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "margin-left")) property = 33u;
        else if (style.css1_padding_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "padding-top")) property = 34u;
        else if (style.css1_padding_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "padding-right")) property = 35u;
        else if (style.css1_padding_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "padding-bottom")) property = 36u;
        else if (style.css1_padding_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "padding-left")) property = 37u;
        else if ((style.css1_border_profile != 0u || style.css1_border_style_profile != 0u) &&
            string_equal(semantic, declaration.property_name_id, "border-style")) property = 38u;
        else if (style.css1_border_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "border-width")) property = 39u;
        else if (style.css1_border_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "border-top-width")) property = 40u;
        else if (style.css1_border_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "border-right-width")) property = 41u;
        else if (style.css1_border_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "border-bottom-width")) property = 42u;
        else if (style.css1_border_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "border-left-width")) property = 43u;
        else if (style.css1_border_color_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "border-color")) property = 44u;
        else if (style.css1_border_color_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "border-top-color")) property = 45u;
        else if (style.css1_border_color_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "border-right-color")) property = 46u;
        else if (style.css1_border_color_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "border-bottom-color")) property = 47u;
        else if (style.css1_border_color_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "border-left-color")) property = 48u;
        else if (style.css1_border_style_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "border-top-style")) property = 49u;
        else if (style.css1_border_style_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "border-right-style")) property = 50u;
        else if (style.css1_border_style_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "border-bottom-style")) property = 51u;
        else if (style.css1_border_style_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "border-left-style")) property = 52u;
        else if (style.css1_border_shorthand_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "border")) property = 53u;
        else if (style.css1_border_shorthand_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "border-top")) property = 54u;
        else if (style.css1_border_shorthand_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "border-right")) property = 55u;
        else if (style.css1_border_shorthand_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "border-bottom")) property = 56u;
        else if (style.css1_border_shorthand_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "border-left")) property = 57u;
        else if (style.css1_float_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "float")) property = 58u;
        else if (style.css1_float_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "clear")) property = 59u;
        else if (style.css1_list_style_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "list-style-type")) property = 60u;
        else if (style.css1_list_style_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "list-style-image")) property = 61u;
        else if (style.css1_list_style_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "list-style-position")) property = 62u;
        else if (style.css1_list_style_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "list-style")) property = 63u;
        else if (style.css1_white_space_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "white-space")) property = 66u;
        else if (string_equal(semantic, declaration.property_name_id, "left")) property = 12u;
        else if (string_equal(semantic, declaration.property_name_id, "top")) property = 13u;
        if (property == 10u)
        {
            return ATHENA_STATUS_SUCCESS;
        }
        if (property == 15u && !string_equal(semantic, declaration.value_id, "normal") &&
            !string_equal(semantic, declaration.value_id, "bold") &&
            !string_equal(semantic, declaration.value_id, "bolder") &&
            !string_equal(semantic, declaration.value_id, "lighter") &&
            !string_equal(semantic, declaration.value_id, "inherit"))
        {
            const athena_interned_string_t& text = semantic.strings_[declaration.value_id];
            if (text.size == 0u || text.size > 3u) return ATHENA_STATUS_SUCCESS;
            uint16_t weight = 0u;
            for (uint16_t index = 0u; index < text.size; ++index)
            {
                const uint8_t value = semantic.pool_.data()[text.offset + index];
                if (value < (uint8_t)'0' || value > (uint8_t)'9') return ATHENA_STATUS_SUCCESS;
                weight = (uint16_t)(weight * 10u + value - (uint8_t)'0');
            }
            if (weight < 100u || weight > 900u) return ATHENA_STATUS_SUCCESS;
        }
        uint16_t next_size_q4 = style.parent_font_size_q4;
        float next_size_exact = style.parent_font_size_exact;
        if (property == 7u && style.css1_profile != 0u &&
            !css1_font_size_value(semantic, declaration.value_id, style, next_size_q4,
                next_size_exact))
        {
            return ATHENA_STATUS_SUCCESS;
        }
        const athena_css_rule_t& rule = semantic.rules_[declaration.rule_index];
        const priority next = rule_priority(semantic, rule, declaration);
        if (property == 18u)
        {
            const athena_interned_string_t& text = semantic.strings_[declaration.value_id];
            const uint8_t* data = semantic.pool_.data() + text.offset;
            css1_font_shorthand_parts parts;
            uint16_t size_q4 = style.parent_font_size_q4;
            float size_exact = style.parent_font_size_exact;
            if (!semantic_builder::css1_font_shorthand(data, text.size, parts) ||
                !css1_font_size_data(data + parts.size_begin, parts.size_size,
                    style.parent_font_size_q4, style.parent_font_size_exact, size_q4,
                    size_exact)) return ATHENA_STATUS_SUCCESS;
            const uint16_t family = find_bytes(semantic, data + parts.family_begin,
                parts.family_size, false);
            if (family == ATHENA_INVALID_ID16) return ATHENA_STATUS_SUCCESS;
            computed_style expanded = style;
            expanded.font_style = parts.style;
            expanded.font_variant = parts.variant;
            expanded.font_weight = parts.weight;
            if (parts.relative_weight == 1u)
                expanded.font_weight = style.parent_font_weight >= 900u ? 900u :
                    (uint16_t)(style.parent_font_weight + 100u);
            else if (parts.relative_weight == 2u)
                expanded.font_weight = style.parent_font_weight <= 100u ? 100u :
                    (uint16_t)(style.parent_font_weight - 100u);
            expanded.font_size_q4 = size_q4;
            expanded.font_size_exact = size_exact;
            expanded.font_size = (uint16_t)((size_q4 + 8u) / 16u);
            expanded.font_family_id = family;
            expanded.line_height_kind = (uint8_t)ATHENA_CSS1_LINE_HEIGHT_NORMAL;
            expanded.line_height_number_q8 = 0u;
            expanded.line_height_ratio = 1.0f;
            expanded.line_height_relative = 0u;
            if (parts.has_line_height != 0u && !css1_line_height_data(
                data + parts.line_height_begin, parts.line_height_size, expanded, expanded))
                return ATHENA_STATUS_SUCCESS;
            css1_line_height_refresh(expanded);
            if (better(next, priorities[16]))
            {
                style.font_style = expanded.font_style;
                priorities[16] = next;
            }
            if (better(next, priorities[17]))
            {
                style.font_variant = expanded.font_variant;
                priorities[17] = next;
            }
            if (better(next, priorities[15]))
            {
                style.font_weight = expanded.font_weight;
                priorities[15] = next;
            }
            if (better(next, priorities[7]))
            {
                style.font_size_q4 = expanded.font_size_q4;
                style.font_size_exact = expanded.font_size_exact;
                style.font_size = expanded.font_size;
                priorities[7] = next;
            }
            if (better(next, priorities[14]))
            {
                style.font_family_id = expanded.font_family_id;
                priorities[14] = next;
            }
            if (better(next, priorities[19]))
            {
                style.line_height_kind = expanded.line_height_kind;
                style.line_height_q4 = expanded.line_height_q4;
                style.line_height_number_q8 = expanded.line_height_number_q8;
                style.line_height_ratio = expanded.line_height_ratio;
                style.line_height_relative = expanded.line_height_relative;
                priorities[19] = next;
            }
            css1_line_height_refresh(style);
            return ATHENA_STATUS_SUCCESS;
        }
        if (property == 2u && style.css1_background_profile != 0u &&
            string_equal(semantic, declaration.property_name_id, "background"))
        {
            computed_style expanded;
            if (!css1_background_shorthand(semantic, declaration, style, expanded))
                return ATHENA_STATUS_SUCCESS;
            if (better(next, priorities[2]))
            {
                style.background = expanded.background;
                priorities[2] = next;
            }
            if (better(next, priorities[8]))
            {
                style.background_image = expanded.background_image;
                priorities[8] = next;
            }
            if (better(next, priorities[20]))
            {
                style.background_repeat = expanded.background_repeat;
                priorities[20] = next;
            }
            if (better(next, priorities[21]))
            {
                style.background_position_x_q4 = expanded.background_position_x_q4;
                style.background_position_y_q4 = expanded.background_position_y_q4;
                style.background_position_flags = (style.background_position_flags &
                    ATHENA_CSS1_BACKGROUND_ATTACHMENT_FIXED) |
                    (expanded.background_position_flags &
                    (ATHENA_CSS1_BACKGROUND_POSITION_X_PERCENT |
                    ATHENA_CSS1_BACKGROUND_POSITION_Y_PERCENT));
                priorities[21] = next;
            }
            if (better(next, priorities[22]))
            {
                style.background_position_flags = (style.background_position_flags &
                    (uint16_t)~ATHENA_CSS1_BACKGROUND_ATTACHMENT_FIXED) |
                    (expanded.background_position_flags & ATHENA_CSS1_BACKGROUND_ATTACHMENT_FIXED);
                priorities[22] = next;
            }
            return ATHENA_STATUS_SUCCESS;
        }
        if (property == 63u)
        {
            computed_style expanded;
            if (!css1_list_shorthand(semantic, declaration, style, expanded))
                return ATHENA_STATUS_SUCCESS;
            if (better(next, priorities[60]))
            {
                style.list_type = expanded.list_type;
                priorities[60] = next;
            }
            if (better(next, priorities[61]))
            {
                style.list_image = expanded.list_image;
                style.list_image_resource = expanded.list_image_resource;
                priorities[61] = next;
            }
            if (better(next, priorities[62]))
            {
                style.list_position = expanded.list_position;
                priorities[62] = next;
            }
            return ATHENA_STATUS_SUCCESS;
        }
        if (!better(next, priorities[property]))
        {
            return ATHENA_STATUS_SUCCESS;
        }
        athena_status_t status = ATHENA_STATUS_SUCCESS;
        if (property == 16u)
        {
            if (string_equal(semantic, declaration.value_id, "italic"))
                style.font_style = ATHENA_CSS1_FONT_STYLE_ITALIC;
            else if (string_equal(semantic, declaration.value_id, "oblique"))
                style.font_style = ATHENA_CSS1_FONT_STYLE_OBLIQUE;
            else if (string_equal(semantic, declaration.value_id, "normal"))
                style.font_style = ATHENA_CSS1_FONT_STYLE_NORMAL;
        }
        else if (property == 17u)
        {
            if (string_equal(semantic, declaration.value_id, "small-caps"))
                style.font_variant = ATHENA_CSS1_FONT_VARIANT_SMALL_CAPS;
            else if (string_equal(semantic, declaration.value_id, "normal"))
                style.font_variant = ATHENA_CSS1_FONT_VARIANT_NORMAL;
        }
        else if (property == 14u)
        {
            if (!string_equal(semantic, declaration.value_id, "inherit"))
                style.font_family_id = declaration.value_id;
        }
        else if (property == 15u)
        {
            if (string_equal(semantic, declaration.value_id, "inherit"))
                style.font_weight = style.parent_font_weight;
            else if (string_equal(semantic, declaration.value_id, "normal")) style.font_weight = 400u;
            else if (string_equal(semantic, declaration.value_id, "bold")) style.font_weight = 700u;
            else if (string_equal(semantic, declaration.value_id, "bolder"))
                style.font_weight = style.parent_font_weight >= 900u ? 900u :
                    (uint16_t)(style.parent_font_weight + 100u);
            else if (string_equal(semantic, declaration.value_id, "lighter"))
                style.font_weight = style.parent_font_weight <= 100u ? 100u :
                    (uint16_t)(style.parent_font_weight - 100u);
            else
            {
                const athena_interned_string_t& text = semantic.strings_[declaration.value_id];
                style.font_weight = 0u;
                for (uint16_t index = 0u; index < text.size; ++index)
                    style.font_weight = (uint16_t)(style.font_weight * 10u +
                        semantic.pool_.data()[text.offset + index] - (uint8_t)'0');
            }
        }
        else if (property == 11u)
        {
            if (string_equal(semantic, declaration.value_id, "absolute"))
                style.position_absolute = 1u;
            else if (string_equal(semantic, declaration.value_id, "static") ||
                string_equal(semantic, declaration.value_id, "relative"))
                style.position_absolute = 0u;
            else
                status = ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }
        else if (property == 12u || property == 13u)
        {
            dimension offset;
            status = parse_dimension(semantic, declaration.value_id, false, offset);
            if (status == ATHENA_STATUS_SUCCESS)
            {
                const float value = offset.kind == 0u ? 0.0f : offset.value;
                if (property == 12u) style.offset_x = value;
                else style.offset_y = value;
            }
        }
        else if (property == 0u)
        {
            if (style.css1_display_profile != 0u && string_equal(semantic, declaration.value_id, "inherit"))
                style.display = style.parent_display;
            else if (string_equal(semantic, declaration.value_id, "block"))
                style.display = ATHENA_LAYOUT_DISPLAY_BLOCK;
            else if (string_equal(semantic, declaration.value_id, "inline"))
                style.display = ATHENA_LAYOUT_DISPLAY_INLINE;
            else if (style.css1_display_profile != 0u &&
                string_equal(semantic, declaration.value_id, "list-item"))
                style.display = ATHENA_LAYOUT_DISPLAY_LIST_ITEM;
            else if (string_equal(semantic, declaration.value_id, "none"))
                style.display = 0u;
            else if (style.css1_display_profile == 0u)
                status = ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }
        else if (property == 1u)
        {
            if (style.css1_color_profile != 0u)
            {
                if (string_equal(semantic, declaration.value_id, "inherit"))
                    style.color = style.parent_color;
                else if (css1_color_value(semantic, declaration.value_id, false,
                    style.color) != ATHENA_STATUS_SUCCESS) return ATHENA_STATUS_SUCCESS;
            }
            else
            {
                status = parse_color(semantic, declaration.value_id, style.color);
            }
            style.color_rule = declaration.rule_index;
            style.color_declaration = (uint16_t)(&declaration - semantic.declarations_.data());
            style.color_ids = next.ids;
            style.color_classes = next.classes;
            style.color_tags = next.tags;
            style.color_flags = next.important != 0u ?
                (uint16_t)ATHENA_CSS1_CASCADE_IMPORTANT : 0u;
        }
        else if (property == 2u)
        {
            if (style.css1_color_profile != 0u &&
                string_equal(semantic, declaration.property_name_id, "background-color"))
            {
                if (string_equal(semantic, declaration.value_id, "inherit"))
                    style.background = style.parent_background;
                else if (css1_color_value(semantic, declaration.value_id, true,
                    style.background) != ATHENA_STATUS_SUCCESS) return ATHENA_STATUS_SUCCESS;
            }
            else
            {
                status = parse_color(semantic, declaration.value_id, style.background);
                if ((status == ATHENA_STATUS_SUCCESS) &&
                    string_equal(semantic, declaration.property_name_id, "background"))
                {
                    style.background_image = ATHENA_INVALID_ID16;
                }
            }
        }
        else if (property == 64u || property == 65u)
        {
            if (string_equal(semantic, declaration.value_id, "inherit"))
            {
                if (property == 64u) style.width = style.parent_width;
                else style.height = style.parent_height;
            }
            else
            {
                const athena_interned_string_t& text = semantic.strings_[declaration.value_id];
                dimension value;
                if (!css1_box_dimension_data(semantic.bytes(text), text.size,
                    property == 64u, style, value)) return ATHENA_STATUS_SUCCESS;
                if (property == 64u) style.width = value;
                else style.height = value;
            }
        }
        else if (property == 66u)
        {
            if (string_equal(semantic, declaration.value_id, "inherit"))
            {
                style.preserve_space = style.parent_preserve_space;
                style.nowrap = style.parent_nowrap;
            }
            else if (string_equal(semantic, declaration.value_id, "normal"))
            {
                style.preserve_space = 0u;
                style.nowrap = 0u;
            }
            else if (string_equal(semantic, declaration.value_id, "pre"))
            {
                style.preserve_space = 1u;
                style.nowrap = 1u;
            }
            else if (string_equal(semantic, declaration.value_id, "nowrap"))
            {
                style.preserve_space = 0u;
                style.nowrap = 1u;
            }
            else return ATHENA_STATUS_SUCCESS;
        }
        else if (property == 3u)
        {
            status = parse_dimension(semantic, declaration.value_id, true, style.width);
        }
        else if (property == 4u)
        {
            status = parse_dimension(semantic, declaration.value_id, false, style.height);
        }
        else if (property == 5u && style.css1_padding_profile == 0u)
        {
            status = parse_box(semantic, declaration.value_id, style.padding);
        }
        else if (property == 6u && style.css1_margin_profile == 0u)
        {
            status = parse_box(semantic, declaration.value_id, style.margin);
        }
        else if (property == 7u)
        {
            if (style.css1_profile != 0u)
            {
                style.font_size_q4 = next_size_q4;
                style.font_size_exact = next_size_exact;
                style.font_size = (uint16_t)((next_size_q4 + 8u) / 16u);
                css1_line_height_refresh(style);
            }
            else
            {
                dimension font;
                status = parse_dimension(semantic, declaration.value_id, false, font);
                if ((status == ATHENA_STATUS_SUCCESS) &&
                    ((font.kind != 1u) || (font.value <= 0.0f) || (font.value > 256.0f)))
                {
                    status = ATHENA_STATUS_UNSUPPORTED_FORMAT;
                }
                if (status == ATHENA_STATUS_SUCCESS)
                {
                    style.font_size = (uint16_t)(font.value + 0.5f);
                    style.font_size_q4 = (uint16_t)(style.font_size * 16u);
                    style.font_size_exact = (float)style.font_size;
                    css1_line_height_refresh(style);
                }
            }
        }
        else if (property == 44u)
        {
            uint32_t colors[4];
            if (!css1_border_color_data(semantic, declaration.value_id, style, colors))
                return ATHENA_STATUS_SUCCESS;
            for (uint8_t side = 0u; side < 4u; ++side)
            {
                if (!better(next, priorities[45u + side])) continue;
                style.border_colors[side] = colors[side];
                style.border_color_flags |= (uint8_t)(1u << side);
                priorities[45u + side] = next;
            }
            return ATHENA_STATUS_SUCCESS;
        }
        else if (property >= 45u && property <= 48u)
        {
            uint32_t colors[4];
            if (!css1_border_color_data(semantic, declaration.value_id, style, colors))
                return ATHENA_STATUS_SUCCESS;
            const uint8_t side = (uint8_t)(property - 45u);
            style.border_colors[side] = colors[side];
            style.border_color_flags |= (uint8_t)(1u << side);
        }
        else if (property == 38u)
        {
            if (style.css1_border_style_profile == 0u)
            {
                if (string_equal(semantic, declaration.value_id, "inherit"))
                    style.border_solid_flags = style.parent_border_solid_flags;
                else if (string_equal(semantic, declaration.value_id, "solid"))
                    style.border_solid_flags = ATHENA_CSS1_BORDER_SOLID_MASK;
                else if (string_equal(semantic, declaration.value_id, "none"))
                    style.border_solid_flags = 0u;
                return ATHENA_STATUS_SUCCESS;
            }
            uint8_t styles[4];
            if (!css1_border_style_data(semantic, declaration.value_id, style, styles))
                return ATHENA_STATUS_SUCCESS;
            for (uint8_t side = 0u; side < 4u; ++side)
            {
                if (!better(next, priorities[49u + side])) continue;
                style.border_styles[side] = styles[side];
                priorities[49u + side] = next;
            }
            return ATHENA_STATUS_SUCCESS;
        }
        else if (property >= 49u && property <= 52u)
        {
            uint8_t styles[4];
            if (!css1_border_style_data(semantic, declaration.value_id, style, styles))
                return ATHENA_STATUS_SUCCESS;
            style.border_styles[property - 49u] = styles[property - 49u];
        }
        else if (property >= 53u && property <= 57u)
        {
            uint16_t widths[4];
            uint8_t styles[4];
            uint32_t colors[4];
            uint8_t color_flags = 0u;
            if (!css1_border_shorthand_data(semantic, declaration.value_id, style,
                widths, styles, colors, color_flags)) return ATHENA_STATUS_SUCCESS;
            const uint8_t first = property == 53u ? 0u : (uint8_t)(property - 54u);
            const uint8_t last = property == 53u ? 3u : first;
            for (uint8_t side = first; side <= last; ++side)
            {
                if (better(next, priorities[40u + side]))
                {
                    style.border_width_q4[side] = widths[side];
                    priorities[40u + side] = next;
                }
                if (better(next, priorities[45u + side]))
                {
                    const uint8_t mask = (uint8_t)(1u << side);
                    style.border_colors[side] = colors[side];
                    style.border_color_flags = (uint8_t)((style.border_color_flags &
                        (uint8_t)~mask) | (color_flags & mask));
                    priorities[45u + side] = next;
                }
                if (better(next, priorities[49u + side]))
                {
                    style.border_styles[side] = styles[side];
                    priorities[49u + side] = next;
                }
            }
            return ATHENA_STATUS_SUCCESS;
        }
        else if (property == 60u || property == 61u || property == 62u)
        {
            if (string_equal(semantic, declaration.value_id, "inherit"))
            {
                if (property == 60u) style.list_type = style.parent_list_type;
                else if (property == 61u)
                {
                    style.list_image = style.parent_list_image;
                    style.list_image_resource = style.parent_list_image_resource;
                }
                else style.list_position = style.parent_list_position;
            }
            else if (property == 60u)
            {
                const athena_interned_string_t& text = semantic.strings_[declaration.value_id];
                uint8_t type = 0u;
                if (!css1_list_type_atom(semantic.bytes(text), text.size, type))
                    return ATHENA_STATUS_SUCCESS;
                style.list_type = type;
            }
            else if (property == 61u)
            {
                if (string_equal(semantic, declaration.value_id, "none"))
                {
                    style.list_image = ATHENA_INVALID_ID16;
                    style.list_image_resource = ATHENA_INVALID_ID16;
                }
                else
                {
                    const athena_interned_string_t& text = semantic.strings_[declaration.value_id];
                    const uint8_t* data = semantic.bytes(text);
                    if (text.size < 5u || !semantic_builder::equal_literal(data, 4u,
                        "url(", 4u, true) || data[text.size - 1u] != (uint8_t)')')
                        return ATHENA_STATUS_SUCCESS;
                    style.list_image = declaration.value_id;
                    style.list_image_resource = ATHENA_INVALID_ID16;
                }
            }
            else if (string_equal(semantic, declaration.value_id, "inside"))
                style.list_position = ATHENA_CSS1_LIST_INSIDE;
            else if (string_equal(semantic, declaration.value_id, "outside"))
                style.list_position = ATHENA_CSS1_LIST_OUTSIDE;
            else return ATHENA_STATUS_SUCCESS;
        }
        else if (property == 58u || property == 59u)
        {
            const uint8_t clear = property == 59u ? 1u : 0u;
            if (string_equal(semantic, declaration.value_id, "inherit"))
            {
                if (clear != 0u) style.clear_mode = style.parent_clear;
                else style.float_mode = style.parent_float;
            }
            else if (string_equal(semantic, declaration.value_id, "left"))
            {
                if (clear != 0u) style.clear_mode = 1u;
                else style.float_mode = 1u;
            }
            else if (string_equal(semantic, declaration.value_id, "right"))
            {
                if (clear != 0u) style.clear_mode = 2u;
                else style.float_mode = 2u;
            }
            else if (clear != 0u && string_equal(semantic, declaration.value_id, "both"))
                style.clear_mode = 3u;
            else if (string_equal(semantic, declaration.value_id, "none"))
            {
                if (clear != 0u) style.clear_mode = 0u;
                else style.float_mode = 0u;
            }
        }
        else if (property == 39u)
        {
            uint16_t values[4];
            if (!css1_border_width_data(semantic, declaration.value_id, style, values))
                return ATHENA_STATUS_SUCCESS;
            for (uint8_t side = 0u; side < 4u; ++side)
            {
                if (!better(next, priorities[40u + side])) continue;
                style.border_width_q4[side] = values[side];
                priorities[40u + side] = next;
            }
            return ATHENA_STATUS_SUCCESS;
        }
        else if (property >= 40u && property <= 43u)
        {
            uint16_t values[4];
            if (!css1_border_width_data(semantic, declaration.value_id, style, values))
                return ATHENA_STATUS_SUCCESS;
            style.border_width_q4[property - 40u] = values[property - 40u];
        }
        else if (property == 5u && style.css1_padding_profile != 0u)
        {
            int16_t values[4];
            uint8_t flags = 0u;
            if (!css1_padding_data(semantic, declaration.value_id, style, values, flags))
                return ATHENA_STATUS_SUCCESS;
            for (uint8_t side = 0u; side < 4u; ++side)
            {
                if (!better(next, priorities[34u + side])) continue;
                const uint8_t mask = (uint8_t)(1u << side);
                style.padding_q4[side] = values[side];
                style.padding_flags = (uint8_t)((style.padding_flags & (uint8_t)~mask) |
                    (flags & mask));
                priorities[34u + side] = next;
            }
            return ATHENA_STATUS_SUCCESS;
        }
        else if (property >= 34u && property <= 37u)
        {
            int16_t values[4];
            uint8_t flags = 0u;
            if (!css1_padding_data(semantic, declaration.value_id, style, values, flags))
                return ATHENA_STATUS_SUCCESS;
            const uint8_t side = (uint8_t)(property - 34u);
            const uint8_t mask = (uint8_t)(1u << side);
            style.padding_q4[side] = values[side];
            style.padding_flags = (uint8_t)((style.padding_flags & (uint8_t)~mask) |
                (flags & mask));
        }
        else if (property == 6u && style.css1_margin_profile != 0u)
        {
            int16_t values[4];
            uint8_t flags = 0u;
            if (!css1_margin_data(semantic, declaration.value_id, style, values, flags))
                return ATHENA_STATUS_SUCCESS;
            for (uint8_t side = 0u; side < 4u; ++side)
            {
                if (!better(next, priorities[30u + side])) continue;
                const uint8_t mask = (uint8_t)((1u << side) | (1u << (side + 4u)));
                style.margin_q4[side] = values[side];
                style.margin_flags = (uint8_t)((style.margin_flags & (uint8_t)~mask) |
                    (flags & mask));
                priorities[30u + side] = next;
            }
            return ATHENA_STATUS_SUCCESS;
        }
        else if (property >= 30u && property <= 33u)
        {
            int16_t values[4];
            uint8_t flags = 0u;
            if (!css1_margin_data(semantic, declaration.value_id, style, values, flags))
                return ATHENA_STATUS_SUCCESS;
            const uint8_t side = (uint8_t)(property - 30u);
            const uint8_t mask = (uint8_t)((1u << side) | (1u << (side + 4u)));
            style.margin_q4[side] = values[side];
            style.margin_flags = (uint8_t)((style.margin_flags & (uint8_t)~mask) |
                (flags & mask));
        }
        else if (property == 29u)
        {
            int16_t value = 0;
            uint16_t kind = 0u;
            if (!css1_vertical_align_data(semantic, declaration, style, value, kind))
                return ATHENA_STATUS_SUCCESS;
            style.vertical_align_q4 = value;
            style.vertical_align_kind = kind;
        }
        else if (property == 28u)
        {
            int16_t value = 0;
            uint16_t flags = 0u;
            if (!css1_indent_data(semantic, declaration, style, value, flags))
                return ATHENA_STATUS_SUCCESS;
            style.text_indent_q4 = value;
            style.text_indent_flags = flags;
        }
        else if (property == 27u)
        {
            uint8_t align = 0u;
            if (!css1_align_data(semantic, declaration.value_id,
                style.parent_text_align, align)) return ATHENA_STATUS_SUCCESS;
            style.text_align = align;
        }
        else if (property == 26u)
        {
            uint16_t flags = 0u;
            if (!css1_transform_data(semantic, declaration.value_id,
                style.parent_text_transform, flags)) return ATHENA_STATUS_SUCCESS;
            style.text_transform = flags;
        }
        else if (property == 25u)
        {
            uint16_t flags = 0u;
            if (!css1_decoration_data(semantic, declaration.value_id,
                style.parent_text_decoration, flags)) return ATHENA_STATUS_SUCCESS;
            style.text_decoration = flags;
        }
        else if (property == 23u || property == 24u)
        {
            int16_t value = 0;
            if (string_equal(semantic, declaration.value_id, "normal"))
                value = 0;
            else if (string_equal(semantic, declaration.value_id, "inherit"))
                value = property == 23u ? style.parent_word_spacing_q4 :
                    style.parent_letter_spacing_q4;
            else
            {
                const athena_interned_string_t& text = semantic.strings_[declaration.value_id];
                uint16_t percent = 0u;
                if (css1_background_position_atom(semantic.pool_.data() + text.offset,
                    text.size, style, value, percent) != 4u || percent != 0u)
                    return ATHENA_STATUS_SUCCESS;
            }
            if (property == 23u) style.word_spacing_q4 = value;
            else style.letter_spacing_q4 = value;
        }
        else if (property == 19u)
        {
            computed_style expanded = style;
            if (string_equal(semantic, declaration.value_id, "inherit"))
            {
                expanded.line_height_kind = style.parent_line_height_kind;
                expanded.line_height_q4 = style.parent_line_height_q4;
                expanded.line_height_number_q8 = style.parent_line_height_number_q8;
                expanded.line_height_ratio = style.parent_line_height_ratio;
                expanded.line_height_relative = 0u;
            }
            else
            {
                const athena_interned_string_t& text = semantic.strings_[declaration.value_id];
                if (!css1_line_height_data(semantic.pool_.data() + text.offset, text.size,
                    style, expanded)) return ATHENA_STATUS_SUCCESS;
            }
            css1_line_height_refresh(expanded);
            style.line_height_kind = expanded.line_height_kind;
            style.line_height_q4 = expanded.line_height_q4;
            style.line_height_number_q8 = expanded.line_height_number_q8;
            style.line_height_ratio = expanded.line_height_ratio;
            style.line_height_relative = expanded.line_height_relative;
        }
        else if (property == 21u)
        {
            const athena_interned_string_t& text = semantic.strings_[declaration.value_id];
            int16_t x = 0;
            int16_t y = 0;
            uint16_t flags = 0u;
            if (!css1_background_position_value(semantic.pool_.data() + text.offset, text.size,
                style, x, y, flags)) return ATHENA_STATUS_SUCCESS;
            style.background_position_x_q4 = x;
            style.background_position_y_q4 = y;
            style.background_position_flags = (style.background_position_flags &
                ATHENA_CSS1_BACKGROUND_ATTACHMENT_FIXED) | flags;
        }
        else if (property == 22u)
        {
            if (string_equal(semantic, declaration.value_id, "fixed"))
                style.background_position_flags |= ATHENA_CSS1_BACKGROUND_ATTACHMENT_FIXED;
            else if (string_equal(semantic, declaration.value_id, "scroll"))
                style.background_position_flags &= (uint16_t)~ATHENA_CSS1_BACKGROUND_ATTACHMENT_FIXED;
            else return ATHENA_STATUS_SUCCESS;
        }
        else if (property == 20u)
        {
            if (string_equal(semantic, declaration.value_id, "no-repeat"))
                style.background_repeat = 0u;
            else if (string_equal(semantic, declaration.value_id, "repeat"))
                style.background_repeat = ATHENA_CSS1_BACKGROUND_REPEAT_X |
                    ATHENA_CSS1_BACKGROUND_REPEAT_Y;
            else if (string_equal(semantic, declaration.value_id, "repeat-x"))
                style.background_repeat = ATHENA_CSS1_BACKGROUND_REPEAT_X;
            else if (string_equal(semantic, declaration.value_id, "repeat-y"))
                style.background_repeat = ATHENA_CSS1_BACKGROUND_REPEAT_Y;
            else return ATHENA_STATUS_SUCCESS;
        }
        else if (property == 8u)
        {
            style.background_image = string_equal(semantic, declaration.value_id,
                "none") ? ATHENA_INVALID_ID16 : declaration.value_id;
        }
        else
        {
            if (string_equal(semantic, declaration.value_id, "hidden"))
                style.overflow_hidden = 1u;
            else if (string_equal(semantic, declaration.value_id, "visible"))
                style.overflow_hidden = 0u;
            else
                status = ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }
        if (status == ATHENA_STATUS_SUCCESS)
        {
            priorities[property] = next;
        }
        return status;
    }

    athena_status_t layout_builder::apply_rules(const semantic_builder& semantic,
        uint16_t node_index, athena::vector<uint16_t>& candidates,
        computed_style& style, priority* priorities) ATHENA_NOEXCEPT
    {
        for (uint16_t index = 0u; index < candidates.size(); ++index)
        {
            const athena_css_rule_t& rule = semantic.rules_[candidates[index]];
            if ((rule.flags & ATHENA_CSS_RULE_SUPPRESSED) != 0u) continue;
            const bool matched = match_rule(semantic, rule, node_index);
            if (!matched)
            {
                continue;
            }
            for (uint16_t declaration_index = rule.first_declaration;
                 declaration_index < rule.first_declaration + rule.declaration_count;
                 ++declaration_index)
            {
                const athena_status_t status = apply_declaration(semantic,
                    semantic.declarations_[declaration_index], style, priorities);
                if (status != ATHENA_STATUS_SUCCESS)
                {
                    return status;
                }
            }
        }
        return ATHENA_STATUS_SUCCESS;
    }

    float layout_builder::width_of(const computed_style& style, float parent_width)
        ATHENA_NOEXCEPT
    {
        if (style.width.kind == 1u)
        {
            return style.width.value + ((style.css1_margin_profile != 0u ||
                style.css1_padding_profile != 0u || style.css1_border_profile != 0u) ?
                (style.css1_padding_profile != 0u ?
                    css1_padding_side(style, 1u, parent_width) + css1_padding_side(style, 3u, parent_width) :
                    style.padding[1] + style.padding[3]) : 0.0f);
        }
        if (style.width.kind == 2u)
        {
            return parent_width * style.width.value * 0.01f +
                ((style.css1_margin_profile != 0u || style.css1_padding_profile != 0u ||
                    style.css1_border_profile != 0u) ? (style.css1_padding_profile != 0u ?
                        css1_padding_side(style, 1u, parent_width) +
                            css1_padding_side(style, 3u, parent_width) :
                        style.padding[1] + style.padding[3]) : 0.0f);
        }
        const float width = parent_width - (style.css1_margin_profile != 0u ?
            css1_margin_side(style, 1u, parent_width) + css1_margin_side(style, 3u, parent_width) :
            style.margin[1] + style.margin[3]) - (style.css1_border_profile != 0u ?
                css1_border_side(style, 1u) + css1_border_side(style, 3u) : 0.0f);
        return width > 0.0f ? width : 0.0f;
    }

    float layout_builder::height_of(const computed_style& style, float parent_width) ATHENA_NOEXCEPT
    {
        return style.height.kind == 1u ? style.height.value +
            (style.css1_padding_profile != 0u ? css1_padding_side(style, 0u, parent_width) +
                css1_padding_side(style, 2u, parent_width) : 0.0f) : 0.0f;
    }

    static bool css1_block_mode(uint8_t display) ATHENA_NOEXCEPT
    {
        return display == ATHENA_LAYOUT_DISPLAY_BLOCK || display == ATHENA_LAYOUT_DISPLAY_LIST_ITEM;
    }

    float layout_builder::css1_float_auto_width(const semantic_builder& semantic,
        const athena_dom_node_t& node, const computed_style& style) ATHENA_NOEXCEPT
    {
        const uint16_t first = (uint16_t)(&node - semantic.nodes_.data());
        float count = 0.0f;
        for (uint16_t index = first; index < node.subtree_end; ++index)
        {
            const athena_dom_node_t& child = semantic.nodes_[index];
            if ((child.flags & ATHENA_DOM_NODE_KIND_MASK) != ATHENA_DOM_NODE_TEXT) continue;
            const athena_interned_string_t& text = semantic.strings_[child.text_id];
            for (uint16_t byte = 0u; byte < text.size; ++byte)
                if ((semantic.pool_.data()[text.offset + byte] & 0xC0u) != 0x80u) count += 1.0f;
        }
        return count * ((float)style.font_size * 0.5f);
    }

    athena_status_t layout_builder::start_box(const semantic_builder& semantic,
        const athena_dom_node_t& node, const computed_style& style,
        uint16_t node_index) ATHENA_NOEXCEPT
    {
        (void)semantic;
        if ((style.display == 0u) || (depth_ >= 256u) || (boxes_.size() == 65535u))
        {
            return ATHENA_STATUS_OUT_OF_MEMORY;
        }
        frame& parent = frames_[depth_ - 1u];
        if ((style.clear_mode & 1u) != 0u && parent.float_left > parent.flow_left)
        {
            if (parent.float_left_bottom > parent.cursor_y) parent.cursor_y = parent.float_left_bottom;
            parent.left = parent.flow_left;
            parent.cursor_x = parent.left;
            parent.float_left = parent.flow_left;
            parent.float_left_bottom = 0.0f;
            parent.pending_space = 0u;
        }
        if ((style.clear_mode & 2u) != 0u && parent.float_right < parent.flow_right)
        {
            if (parent.float_right_bottom > parent.cursor_y) parent.cursor_y = parent.float_right_bottom;
            parent.right = parent.flow_right;
            parent.cursor_x = parent.left;
            parent.float_right = parent.flow_right;
            parent.float_right_bottom = 0.0f;
            parent.pending_space = 0u;
        }
        const bool block = (css1_block_mode(style.display) || style.float_mode != 0u) &&
            (html50_controls_ == 0u || style.position_absolute == 0u);
        const float containing_width = parent.flow_right - parent.flow_left;
        if (block && (parent.cursor_x > parent.left))
        {
            const athena_status_t status = new_line(0u);
            if (status != ATHENA_STATUS_SUCCESS) return status;
        }
        else if (!block && (parent.pending_space != 0u) &&
            (parent.cursor_x > parent.left) && (texts_.size() != 0u))
        {
            const athena_status_t space_status = append_glyph(0x20u,
                parent.style.font_size, ATHENA_LAYOUT_GLYPH_WHITESPACE);
            if (space_status != ATHENA_STATUS_SUCCESS)
            {
                return space_status;
            }
        }
        parent.pending_space = 0u;
        athena_layout_box_t box;
        memset(&box, 0, sizeof(box));
        float margins[4];
        for (uint8_t side = 0u; side < 4u; ++side)
            margins[side] = style.css1_margin_profile != 0u ?
                css1_margin_side(style, side, containing_width) : style.margin[side];
        if (style.css1_margin_profile != 0u && !block) margins[0] = margins[2] = 0.0f;
        float padding[4];
        for (uint8_t side = 0u; side < 4u; ++side)
            padding[side] = style.css1_padding_profile != 0u ?
                css1_padding_side(style, side, containing_width) : style.padding[side];
        float border[4];
        for (uint8_t side = 0u; side < 4u; ++side)
            border[side] = style.css1_border_profile != 0u ? css1_border_side(style, side) : 0.0f;
        float margin_top = margins[0];
        if (block && style.css1_margin_profile != 0u)
        {
            const float previous = parent.previous_margin_bottom;
            const float collapsed = previous >= 0.0f && margin_top >= 0.0f ?
                (previous > margin_top ? previous : margin_top) :
                previous < 0.0f && margin_top < 0.0f ?
                    (previous < margin_top ? previous : margin_top) : previous + margin_top;
            margin_top = collapsed - previous;
        }
        else if (block && (margin_top > parent.previous_margin_bottom))
        {
            margin_top -= parent.previous_margin_bottom;
        }
        else if (block)
        {
            margin_top = 0.0f;
        }
        if ((html50_controls_ != 0u) && (style.position_absolute != 0u))
        {
            box.x = style.offset_x + margins[3];
            box.y = style.offset_y + margin_top;
        }
        else
        {
            box.x = (block ? parent.flow_left : parent.cursor_x) + margins[3];
            box.y = parent.cursor_y + margin_top;
        }
        box.width = width_of(style, containing_width) + border[1] + border[3];
        if (style.float_mode != 0u && style.width.kind == 0u)
            box.width = css1_float_auto_width(semantic, node, style) +
                padding[1] + padding[3] + border[1] + border[3];
        if (block && style.css1_margin_profile != 0u && style.width.kind != 0u &&
            (style.margin_flags & (ATHENA_CSS1_MARGIN_LEFT_AUTO | ATHENA_CSS1_MARGIN_RIGHT_AUTO)) != 0u)
        {
            const float remaining = containing_width - box.width - margins[1] - margins[3];
            if (remaining > 0.0f)
            {
                const uint8_t count = (uint8_t)(((style.margin_flags & ATHENA_CSS1_MARGIN_LEFT_AUTO) != 0u ? 1u : 0u) +
                    ((style.margin_flags & ATHENA_CSS1_MARGIN_RIGHT_AUTO) != 0u ? 1u : 0u));
                const float share = remaining / (float)count;
                if ((style.margin_flags & ATHENA_CSS1_MARGIN_LEFT_AUTO) != 0u) margins[3] = share;
                if ((style.margin_flags & ATHENA_CSS1_MARGIN_RIGHT_AUTO) != 0u) margins[1] = share;
            }
            if ((style.margin_flags & ATHENA_CSS1_MARGIN_LEFT_AUTO) != 0u) box.x += margins[3];
        }
        if (style.float_mode == 2u)
            box.x = parent.right - box.width - margins[1];
        else if (style.float_mode == 1u)
            box.x = parent.left + margins[3];
        box.height = height_of(style, containing_width) + border[0] + border[2];
        const html32_geometry* geometry = html32_geometry_find(node_index);
        if (geometry != 0 && (geometry->flags & 1u) != 0u)
            box.y = boxes_[parent.box_index].y + boxes_[parent.box_index].height - box.height;
        else if (geometry != 0 && (geometry->flags & 4u) != 0u)
            box.y += geometry->content_offset_y;
        memcpy(box.padding, padding, sizeof(box.padding));
        memcpy(box.margin, margins, sizeof(box.margin));
        box.background = style.background;
        box.color = style.color;
        box.node_index = node_index;
        box.parent = node.parent == ATHENA_INVALID_ID16 ? ATHENA_INVALID_ID16 :
            box_map_[node.parent];
        box.first_text = texts_.size();
        box.flags = (uint16_t)(style.display |
            (style.float_mode == 1u ? (uint16_t)ATHENA_LAYOUT_FLOAT_LEFT :
                style.float_mode == 2u ? (uint16_t)ATHENA_LAYOUT_FLOAT_RIGHT : (uint16_t)0u) |
            (style.clear_mode == 1u ? (uint16_t)ATHENA_LAYOUT_CLEAR_LEFT :
                style.clear_mode == 2u ? (uint16_t)ATHENA_LAYOUT_CLEAR_RIGHT :
                style.clear_mode == 3u ? (uint16_t)ATHENA_LAYOUT_CLEAR_BOTH : (uint16_t)0u));
        box.font_size = style.font_size;
        frame next;
        next.style = style;
        memcpy(next.style.padding, padding, sizeof(next.style.padding));
        memcpy(next.style.margin, margins, sizeof(next.style.margin));
        next.vertical_raise = 0.0f;
        next.vertical_box = 0u;
        if (!block && style.css1_vertical_align_profile != 0u)
        {
            const uint16_t kind = style.vertical_align_kind & ATHENA_CSS1_VERTICAL_ALIGN_KIND_MASK;
            if (kind == ATHENA_CSS1_VERTICAL_ALIGN_TOP || kind == ATHENA_CSS1_VERTICAL_ALIGN_BOTTOM)
                next.vertical_box = kind == ATHENA_CSS1_VERTICAL_ALIGN_TOP ? 1u : 2u;
            else
                next.vertical_box = parent.vertical_box;
            if (next.vertical_box == 0u)
                next.vertical_raise = parent.vertical_raise + css1_vertical_raise(style);
            const uint16_t line = line_depth();
            if (line != 0u)
            {
                vertical_line_add(frames_[line], next.vertical_box == 0u ? next.vertical_raise : 0.0f,
                    (float)style.line_height_q4 / 16.0f);
                box.y = frames_[line].cursor_y - next.vertical_raise + margin_top;
            }
        }
        if (!block && (style.css1_padding_profile != 0u || style.css1_border_profile != 0u))
            box.y -= padding[0] + border[0];
        next.box_index = boxes_.size();
        next.flow_left = box.x + box.padding[3] + border[3];
        next.flow_right = box.x + box.width - box.padding[1] - border[1];
        next.left = next.flow_left;
        next.right = next.flow_right;
        if (style.css1_float_profile != 0u && style.float_mode == 0u)
        {
            if (parent.left > next.left) next.left = parent.left;
            if (parent.right < next.right) next.right = parent.right;
            if (next.right < next.left) next.right = next.left;
        }
        next.float_left = next.flow_left;
        next.float_right = next.flow_right;
        next.float_left_bottom = box.y;
        next.float_right_bottom = box.y;
        next.cursor_x = next.left;
        if (block && style.css1_indent_profile != 0u)
        {
            if ((style.text_indent_flags & ATHENA_CSS1_TEXT_INDENT_PERCENT) != 0u)
                next.cursor_x += (next.right - next.left) *
                    ((float)style.text_indent_q4 / 1600.0f);
            else
                next.cursor_x += (float)style.text_indent_q4 / 16.0f;
        }
        next.cursor_y = box.y + box.padding[0] + border[0] + style.content_offset_y;
        next.line_height = (float)style.line_height_q4 / 16.0f;
        next.line_base_height = next.line_height;
        next.line_above = 0.0f;
        next.line_below = 0.0f;
        next.previous_margin_bottom = 0.0f;
        next.pending_space = 0u;
        next.line_first_glyph = glyphs_.size();
        box_map_[node_index] = next.box_index;
        athena_status_t status = boxes_.push_back(box);
        if (status == ATHENA_STATUS_SUCCESS)
        {
            frames_[depth_++] = next;
        }
        if ((status == ATHENA_STATUS_SUCCESS) &&
            (style.background_image != ATHENA_INVALID_ID16))
        {
            image_request request;
            request.box_index = next.box_index;
            request.string_id = style.background_image;
            request.resource_index = ATHENA_INVALID_ID16;
            request.flags = 0u;
            status = image_requests_.push_back(request);
        }
        if ((status == ATHENA_STATUS_SUCCESS) && ((style.overflow_hidden != 0u) ||
            (style.css1_background_profile != 0u &&
                style.background_image != ATHENA_INVALID_ID16)))
        {
            status = clip_requests_.push_back(next.box_index);
        }
        return status;
    }

    athena_status_t layout_builder::close_box(const computed_style& style)
        ATHENA_NOEXCEPT
    {
        if (depth_ <= 1u)
        {
            return ATHENA_STATUS_INVALID_STATE;
        }
        frame& current = frames_[depth_ - 1u];
        const athena_status_t align_status = align_line(current, 0u);
        if (align_status != ATHENA_STATUS_SUCCESS) return align_status;
        const computed_style& current_style = current.style;
        (void)style;
        athena_layout_box_t& box = boxes_[current.box_index];
        if (current_style.height.kind == 0u)
        {
            const float trailing_line = (current.cursor_x > current.left) ?
                current.line_height - (current_style.css1_vertical_align_profile != 0u ?
                    current.line_above : 0.0f) : 0.0f;
            const float trailing_margin = (depth_ > 2u &&
                current_style.css1_margin_profile == 0u) ? current.previous_margin_bottom : 0.0f;
            const float content_height = current.cursor_y - box.y + trailing_line -
                trailing_margin + box.padding[2] + (current_style.css1_border_profile != 0u ?
                    css1_border_side(current_style, 2u) : 0.0f);
            const float minimum = (css1_block_mode(current_style.display) ?
                box.padding[0] + box.padding[2] : (float)box.font_size +
                box.padding[0] + box.padding[2]) + (current_style.css1_border_profile != 0u ?
                    css1_border_side(current_style, 0u) + css1_border_side(current_style, 2u) : 0.0f);
            box.height = content_height > minimum ? content_height : minimum;
        }
        if ((current_style.display == ATHENA_LAYOUT_DISPLAY_INLINE) &&
            (current_style.width.kind == 0u))
        {
            box.width = current.cursor_x - box.x + box.padding[1] +
                (current_style.css1_border_profile != 0u ? css1_border_side(current_style, 1u) : 0.0f);
            if (box.width < 0.0f)
            {
                box.width = 0.0f;
            }
        }
        box.text_count = (uint16_t)(texts_.size() - box.first_text);
        box.subtree_end = boxes_.size();
        --depth_;
        frame& parent = frames_[depth_ - 1u];
        if (current_style.float_mode != 0u)
        {
            const float bottom = box.y + box.height + box.margin[2];
            if (current_style.float_mode == 1u)
            {
                const float right = box.x + box.width + box.margin[1];
                if (right > parent.float_left) parent.float_left = right;
                if (bottom > parent.float_left_bottom) parent.float_left_bottom = bottom;
                if (parent.left < parent.float_left) parent.left = parent.float_left;
                if (parent.cursor_x < parent.left) parent.cursor_x = parent.left;
            }
            else
            {
                if (box.x < parent.float_right) parent.float_right = box.x;
                if (bottom > parent.float_right_bottom) parent.float_right_bottom = bottom;
                if (parent.right > parent.float_right) parent.right = parent.float_right;
            }
            parent.previous_margin_bottom = 0.0f;
            return ATHENA_STATUS_SUCCESS;
        }
        if (current_style.css1_float_profile != 0u)
        {
            if (current.float_left > current.flow_left)
            {
                if (current.float_left > parent.float_left) parent.float_left = current.float_left;
                if (current.float_left_bottom > parent.float_left_bottom)
                    parent.float_left_bottom = current.float_left_bottom;
            }
            if (current.float_right < current.flow_right)
            {
                if (current.float_right < parent.float_right) parent.float_right = current.float_right;
                if (current.float_right_bottom > parent.float_right_bottom)
                    parent.float_right_bottom = current.float_right_bottom;
            }
        }
        if ((html50_controls_ != 0u) && (current_style.position_absolute != 0u))
            return ATHENA_STATUS_SUCCESS;
        const html32_geometry* geometry = html32_geometry_find(box.node_index);
        if (geometry != 0 && (geometry->flags & 4u) != 0u)
        {
            parent.cursor_x = parent.left;
            parent.cursor_y = box.y - geometry->content_offset_y + box.height + box.margin[2];
            parent.previous_margin_bottom = current_style.margin[2];
            parent.line_height = (float)current_style.line_height_q4 / 16.0f;
            return ATHENA_STATUS_SUCCESS;
        }
        if (geometry != 0 && (geometry->flags & 1u) != 0u)
        {
            parent.cursor_x = parent.left;
            parent.cursor_y = boxes_[parent.box_index].y + parent.style.padding[0];
            parent.previous_margin_bottom = 0.0f;
            return ATHENA_STATUS_SUCCESS;
        }
        if (geometry != 0 && geometry->column != 0u)
        {
            parent.cursor_x = parent.left;
            parent.cursor_y = boxes_[parent.box_index].y;
            parent.previous_margin_bottom = 0.0f;
            return ATHENA_STATUS_SUCCESS;
        }
        parent.previous_margin_bottom =
            css1_block_mode(current_style.display) ? current_style.margin[2] : 0.0f;
        if (css1_block_mode(current_style.display))
        {
            parent.cursor_x = parent.left;
            parent.cursor_y = box.y + box.height + box.margin[2];
            parent.line_height = (float)current_style.line_height_q4 / 16.0f;
            parent.line_first_glyph = glyphs_.size();
        }
        else
        {
            parent.cursor_x = box.x + box.width + box.margin[1];
            parent.pending_space = current.pending_space;
            const float line_height = (float)current_style.line_height_q4 / 16.0f;
            if (line_height > parent.line_height)
            {
                parent.line_height = line_height;
            }
        }
        return ATHENA_STATUS_SUCCESS;
    }

    uint16_t layout_builder::line_depth() const ATHENA_NOEXCEPT
    {
        uint16_t level = depth_;
        while (level > 1u)
        {
            --level;
            if (css1_block_mode(frames_[level].style.display)) return level;
        }
        return 0u;
    }

    void layout_builder::vertical_line_add(frame& line, float raise, float own_height)
        ATHENA_NOEXCEPT
    {
        if (line.line_base_height < own_height) line.line_base_height = own_height;
        if (raise > line.line_above)
        {
            const float shift = raise - line.line_above;
            const uint16_t first = line.line_first_glyph;
            for (uint16_t index = first; index < glyphs_.size(); ++index) glyphs_[index].y += shift;
            for (uint16_t index = 0u; index < texts_.size(); ++index)
                if (texts_[index].first_glyph >= first) texts_[index].y += shift;
            line.cursor_y += shift;
            line.line_above = raise;
        }
        if (-raise > line.line_below) line.line_below = -raise;
        line.line_height = line.line_base_height + line.line_above + line.line_below;
    }

    void layout_builder::vertical_line_finish(frame& line) ATHENA_NOEXCEPT
    {
        const float top = line.cursor_y - line.line_above;
        const uint16_t count = glyphs_.size();
        for (uint16_t index = line.line_first_glyph; index < count; ++index)
        {
            const vertical_glyph& placement = vertical_glyphs_[index];
            if (placement.kind == 0u) continue;
            athena_layout_glyph_t& glyph = glyphs_[index];
            const float y = placement.kind == 1u ? top : top + line.line_height -
                (float)placement.line_height_q4 / 16.0f;
            const float shift = y - glyph.y;
            glyph.y = y;
            if (index == texts_[glyph.text_index].first_glyph) texts_[glyph.text_index].y += shift;
        }
    }

    athena_status_t layout_builder::align_line(frame& current, uint8_t justify)
        ATHENA_NOEXCEPT
    {
        if (current.style.css1_vertical_align_profile != 0u &&
            css1_block_mode(current.style.display)) vertical_line_finish(current);
        if (current.style.css1_align_profile == 0u || current.style.text_align == 0u ||
            !css1_block_mode(current.style.display) || current.cursor_x <= current.left)
            return ATHENA_STATUS_SUCCESS;
        const uint16_t first = current.line_first_glyph;
        const uint16_t count = glyphs_.size();
        if (first >= count) return ATHENA_STATUS_SUCCESS;
        uint16_t last_nonspace = count;
        float line_end = current.cursor_x;
        while (last_nonspace > first &&
            (glyphs_[last_nonspace - 1u].flags & ATHENA_LAYOUT_GLYPH_WHITESPACE) != 0u)
        {
            --last_nonspace;
            line_end = glyphs_[last_nonspace].x;
        }
        const float line_width = line_end - current.left;
        const float remaining = current.right - current.left - line_width;
        if (!(remaining > 0.0f)) return ATHENA_STATUS_SUCCESS;
        if (current.style.text_align == 1u || current.style.text_align == 2u)
        {
            const float shift = current.style.text_align == 1u ? remaining * 0.5f : remaining;
            for (uint16_t index = first; index < count; ++index) glyphs_[index].x += shift;
            for (uint16_t index = 0u; index < texts_.size(); ++index)
                if (texts_[index].first_glyph >= first && texts_[index].first_glyph < count)
                    texts_[index].x += shift;
            current.cursor_x += shift;
            return ATHENA_STATUS_SUCCESS;
        }
        if (current.style.text_align != 3u || justify == 0u) return ATHENA_STATUS_SUCCESS;
        uint16_t spaces = 0u;
        for (uint16_t index = first; index < last_nonspace; ++index)
            if ((glyphs_[index].flags & ATHENA_LAYOUT_GLYPH_WHITESPACE) != 0u) ++spaces;
        if (spaces == 0u) return ATHENA_STATUS_SUCCESS;
        const float extra = remaining / (float)spaces;
        uint16_t text_index = 0u;
        while (text_index < texts_.size() && texts_[text_index].first_glyph < first) ++text_index;
        float shift = 0.0f;
        for (uint16_t index = first; index < count; ++index)
        {
            while (text_index < texts_.size() && texts_[text_index].first_glyph == index)
            {
                athena_layout_text_t& text = texts_[text_index];
                text.x += shift;
                if ((glyphs_[index].flags & ATHENA_LAYOUT_GLYPH_WHITESPACE) != 0u &&
                    index < last_nonspace && text.glyph_count == 1u)
                {
                    const float scaled = (float)text.reserved + extra * 16.0f;
                    text.reserved = scaled >= 65535.0f ? 65535u :
                        scaled <= 0.0f ? 0u : (uint16_t)(scaled + 0.5f);
                }
                ++text_index;
            }
            glyphs_[index].x += shift;
            if (index < last_nonspace &&
                (glyphs_[index].flags & ATHENA_LAYOUT_GLYPH_WHITESPACE) != 0u)
                shift += extra;
        }
        current.cursor_x = current.right;
        return ATHENA_STATUS_SUCCESS;
    }

    athena_status_t layout_builder::new_line(uint8_t wrapped) ATHENA_NOEXCEPT
    {
        if (depth_ <= 1u)
        {
            return ATHENA_STATUS_INVALID_STATE;
        }
        uint16_t target = depth_ - 1u;
        if (frames_[target].style.css1_vertical_align_profile != 0u)
        {
            const uint16_t block = line_depth();
            if (block != 0u) target = block;
        }
        frame& current = frames_[target];
        const athena_status_t status = align_line(current, wrapped);
        if (status != ATHENA_STATUS_SUCCESS) return status;
        current.cursor_x = current.left;
        current.cursor_y += current.line_height;
        if (current.style.css1_vertical_align_profile != 0u)
        {
            current.line_height = (float)current.style.line_height_q4 / 16.0f;
            current.line_base_height = current.line_height;
            current.line_above = 0.0f;
            current.line_below = 0.0f;
        }
        current.pending_space = 0u;
        current.line_first_glyph = glyphs_.size();
        for (uint16_t level = target + 1u; level < depth_; ++level)
        {
            frame& nested = frames_[level];
            nested.cursor_x = current.left;
            nested.cursor_y = current.cursor_y;
            nested.pending_space = 0u;
            nested.line_first_glyph = glyphs_.size();
        }
        if (current.style.css1_vertical_align_profile != 0u)
            for (uint16_t level = target + 1u; level < depth_; ++level)
                if (frames_[level].style.display == ATHENA_LAYOUT_DISPLAY_INLINE)
                    vertical_line_add(current, frames_[level].vertical_box == 0u ?
                        frames_[level].vertical_raise : 0.0f,
                        (float)frames_[level].style.line_height_q4 / 16.0f);
        return ATHENA_STATUS_SUCCESS;
    }

    athena_status_t layout_builder::append_glyph(uint32_t codepoint,
        uint16_t font_size, uint16_t flags) ATHENA_NOEXCEPT
    {
        if ((depth_ <= 1u) || (texts_.size() == 0u) || (glyphs_.size() == 65535u))
        {
            return ATHENA_STATUS_OUT_OF_MEMORY;
        }
        frame& current = frames_[depth_ - 1u];
        const uint16_t vertical_line = current.style.css1_vertical_align_profile != 0u ?
            line_depth() : 0u;
        float advance = (float)font_size * 0.5f;
        if (current.style.css1_spacing_profile != 0u)
        {
            advance += (float)current.style.letter_spacing_q4 / 16.0f;
            if (codepoint == 0x20u || codepoint == 0x09u)
                advance += (float)current.style.word_spacing_q4 / 16.0f;
        }
        if (current.style.nowrap == 0u &&
            ((current.style.css1_align_profile == 0u && current.style.css1_indent_profile == 0u &&
                current.style.css1_vertical_align_profile == 0u) ||
            (flags & ATHENA_LAYOUT_GLYPH_WHITESPACE) == 0u) &&
            (current.cursor_x + advance > current.right) && (current.cursor_x > current.left))
        {
            const athena_status_t status = new_line();
            if (status != ATHENA_STATUS_SUCCESS)
            {
                return status;
            }
            flags = (uint16_t)(flags | ATHENA_LAYOUT_GLYPH_LINE_BREAK);
            if (current.style.css1_float_profile != 0u &&
                (flags & ATHENA_LAYOUT_GLYPH_WHITESPACE) != 0u)
            {
                athena_layout_text_t& text = texts_[texts_.size() - 1u];
                if (text.glyph_count == 0u) (void)texts_.resize(texts_.size() - 1u);
                return ATHENA_STATUS_SUCCESS;
            }
        }
        athena_layout_glyph_t glyph;
        glyph.x = current.cursor_x;
        glyph.y = vertical_line != 0u ? frames_[vertical_line].cursor_y - current.vertical_raise :
            current.cursor_y;
        glyph.codepoint = codepoint;
        glyph.text_index = (uint16_t)(texts_.size() - 1u);
        glyph.flags = codepoint > 126u ?
            (uint16_t)(flags | ATHENA_LAYOUT_GLYPH_FALLBACK) : flags;
        const athena_status_t status = glyphs_.push_back(glyph);
        if (status == ATHENA_STATUS_SUCCESS && vertical_line != 0u)
        {
            vertical_glyph placement;
            placement.line_height_q4 = current.style.line_height_q4;
            placement.kind = current.vertical_box;
            placement.reserved = 0u;
            const athena_status_t placement_status = vertical_glyphs_.push_back(placement);
            if (placement_status != ATHENA_STATUS_SUCCESS) return placement_status;
        }
        if (status == ATHENA_STATUS_SUCCESS)
        {
            athena_layout_text_t& text = texts_[texts_.size() - 1u];
            ++text.glyph_count;
            current.cursor_x += advance;
            if (current.style.css1_spacing_profile != 0u || current.style.css1_align_profile != 0u)
            {
                const float width = current.cursor_x - text.x;
                const float scaled = width * 16.0f;
                text.reserved = scaled <= 0.0f ? 0u : scaled >= 65535.0f ? 65535u :
                    (uint16_t)(scaled + 0.5f);
            }
        }
        return status;
    }

    athena_status_t layout_builder::append_run(const semantic_builder& semantic,
        const athena_dom_node_t& node, const computed_style& style,
        uint16_t node_index) ATHENA_NOEXCEPT
    {
        if ((depth_ <= 1u) || (texts_.size() == 65535u))
        {
            return ATHENA_STATUS_OUT_OF_MEMORY;
        }
        frame& current = frames_[depth_ - 1u];
        athena_layout_text_t text;
        memset(&text, 0, sizeof(text));
        text.x = current.cursor_x;
        const uint16_t vertical_line = current.style.css1_vertical_align_profile != 0u ?
            line_depth() : 0u;
        text.y = vertical_line != 0u ? frames_[vertical_line].cursor_y - current.vertical_raise :
            current.cursor_y;
        text.color = style.color;
        text.node_index = node_index != ATHENA_INVALID_ID16 ? node_index :
            (node.text_id == ATHENA_INVALID_ID16 ? 0u :
                (uint16_t)(&node - semantic.nodes_.data()));
        text.text_id = node.text_id;
        text.flags = node_index != ATHENA_INVALID_ID16 ?
            (uint16_t)ATHENA_LAYOUT_TEXT_CONTROL : 0u;
        text.first_glyph = glyphs_.size();
        text.font_size = style.font_size;
        return texts_.push_back(text);
    }

    athena_status_t layout_builder::append_marker(const semantic_builder& semantic,
        const athena_dom_node_t& node, const computed_style& style,
        uint16_t node_index, uint16_t ordinal) ATHENA_NOEXCEPT
    {
        frame& current = frames_[depth_ - 1u];
        const float advance = (float)style.font_size * 0.5f;
        const uint8_t inside = style.css1_list_style_profile != 0u &&
            style.list_position == ATHENA_CSS1_LIST_INSIDE ? 1u : 0u;
        if (style.css1_list_style_profile != 0u &&
            style.list_image_resource != ATHENA_INVALID_ID16)
        {
            list_image_request request;
            request.x = inside != 0u ? current.left : current.left - advance;
            request.y = current.cursor_y + (float)style.font_size - 2.0f;
            request.box_index = current.box_index;
            request.string_id = style.list_image;
            request.resource_index = style.list_image_resource;
            request.reserved = 0u;
            const athena_status_t status = list_image_requests_.push_back(request);
            if (status == ATHENA_STATUS_SUCCESS && inside != 0u) current.cursor_x += advance;
            return status;
        }
        const bool profile = style.css1_list_style_profile != 0u;
        const uint8_t type = profile ? style.list_type :
            (node.parent != ATHENA_INVALID_ID16 &&
                is_tag(semantic, semantic.nodes_[node.parent], "ol") ?
                (uint8_t)ATHENA_CSS1_LIST_DECIMAL : (uint8_t)ATHENA_CSS1_LIST_DISC);
        if (type == ATHENA_CSS1_LIST_NONE) return ATHENA_STATUS_SUCCESS;
        char digits[80];
        uint8_t digit_count = 0u;
        const bool ordered = type >= ATHENA_CSS1_LIST_DECIMAL &&
            type <= ATHENA_CSS1_LIST_UPPER_ALPHA;
        if (type == ATHENA_CSS1_LIST_DECIMAL)
        {
            if (ordinal == 0u) ordinal = 1u;
            do
            {
                digits[digit_count++] = (char)('0' + ordinal % 10u);
                ordinal = (uint16_t)(ordinal / 10u);
            } while (ordinal != 0u && digit_count < sizeof(digits));
        }
        else if (type == ATHENA_CSS1_LIST_LOWER_ALPHA || type == ATHENA_CSS1_LIST_UPPER_ALPHA)
        {
            const uint8_t first = type == ATHENA_CSS1_LIST_LOWER_ALPHA ? (uint8_t)'a' : (uint8_t)'A';
            if (ordinal == 0u) ordinal = 1u;
            do
            {
                --ordinal;
                digits[digit_count++] = (char)(first + ordinal % 26u);
                ordinal = (uint16_t)(ordinal / 26u);
            } while (ordinal != 0u && digit_count < sizeof(digits));
        }
        else if (type == ATHENA_CSS1_LIST_LOWER_ROMAN || type == ATHENA_CSS1_LIST_UPPER_ROMAN)
        {
            const uint16_t values[13] = {1000u, 900u, 500u, 400u, 100u, 90u,
                50u, 40u, 10u, 9u, 5u, 4u, 1u};
            const char symbols[13][2] = {{'m', 0}, {'c', 'm'}, {'d', 0}, {'c', 'd'},
                {'c', 0}, {'x', 'c'}, {'l', 0}, {'x', 'l'}, {'x', 0}, {'i', 'x'},
                {'v', 0}, {'i', 'v'}, {'i', 0}};
            if (ordinal == 0u) ordinal = 1u;
            for (uint8_t part = 0u; part < 13u; ++part)
            {
                while (ordinal >= values[part] && digit_count < sizeof(digits))
                {
                    const char first = type == ATHENA_CSS1_LIST_UPPER_ROMAN && symbols[part][0] >= 'a' ?
                        (char)(symbols[part][0] - 'a' + 'A') : symbols[part][0];
                    digits[digit_count++] = first;
                    if (symbols[part][1] != 0)
                    {
                        const char second = type == ATHENA_CSS1_LIST_UPPER_ROMAN ?
                            (char)(symbols[part][1] - 'a' + 'A') : symbols[part][1];
                        digits[digit_count++] = second;
                    }
                    ordinal = (uint16_t)(ordinal - values[part]);
                }
            }
        }
        const uint16_t count = ordered ? (uint16_t)(digit_count + 1u) : 1u;
        const float start = current.cursor_x;
        current.cursor_x = inside != 0u ? current.left : current.left - (float)count * advance;
        athena_status_t status = append_run(semantic, node, style, ATHENA_INVALID_ID16);
        if (status != ATHENA_STATUS_SUCCESS) return status;
        athena_layout_text_t& text = texts_[texts_.size() - 1u];
        text.node_index = node_index;
        text.text_id = ATHENA_INVALID_ID16;
        text.flags = ATHENA_LAYOUT_TEXT_LIST_MARKER;
        if (!ordered)
        {
            const uint32_t codepoint = type == ATHENA_CSS1_LIST_CIRCLE ? 0x25E6u :
                type == ATHENA_CSS1_LIST_SQUARE ? 0x25AAu : 0x2022u;
            status = append_glyph(codepoint, style.font_size, 0u);
        }
        else
        {
            if (type == ATHENA_CSS1_LIST_LOWER_ROMAN || type == ATHENA_CSS1_LIST_UPPER_ROMAN)
            {
                for (uint8_t index = 0u; index < digit_count; ++index)
                {
                    status = append_glyph((uint32_t)(uint8_t)digits[index], style.font_size, 0u);
                    if (status != ATHENA_STATUS_SUCCESS) break;
                }
            }
            else
            {
                for (uint8_t index = digit_count; index != 0u; --index)
                {
                    status = append_glyph((uint32_t)(uint8_t)digits[index - 1u], style.font_size, 0u);
                    if (status != ATHENA_STATUS_SUCCESS) break;
                }
            }
            if (status == ATHENA_STATUS_SUCCESS) status = append_glyph((uint32_t)'.',
                style.font_size, 0u);
        }
        if (status == ATHENA_STATUS_SUCCESS && inside != 0u)
            status = append_glyph(0x20u, style.font_size, ATHENA_LAYOUT_GLYPH_WHITESPACE);
        if (inside == 0u) current.cursor_x = start;
        return status;
    }

    athena_status_t layout_builder::append_word(const semantic_builder& semantic,
        const athena_dom_node_t& node, const computed_style& style,
        uint16_t node_index) ATHENA_NOEXCEPT
    {
        if (word_.size() == 0u)
        {
            return ATHENA_STATUS_SUCCESS;
        }
        frame& current = frames_[depth_ - 1u];
        const float glyph_advance = (float)style.font_size * 0.5f +
            (style.css1_spacing_profile != 0u ? (float)style.letter_spacing_q4 / 16.0f : 0.0f);
        const float word_width = (float)word_.size() * glyph_advance;
        if (style.css1_align_profile == 0u && style.text_align != 0u && current.cursor_x == current.left)
        {
            const float remaining = current.right - current.left - word_width;
            if (remaining > 0.0f)
                current.cursor_x += style.text_align == 1u ? remaining * 0.5f : remaining;
        }
        uint16_t first_glyph_flags = 0u;
        if (current.style.nowrap == 0u && (current.cursor_x + word_width > current.right) &&
            (current.cursor_x > current.left))
        {
            const athena_status_t status = new_line();
            if (status != ATHENA_STATUS_SUCCESS)
            {
                return status;
            }
            first_glyph_flags = ATHENA_LAYOUT_GLYPH_LINE_BREAK;
        }
        const athena_status_t run_status = append_run(semantic, node, style, node_index);
        if (run_status != ATHENA_STATUS_SUCCESS)
        {
            return run_status;
        }
        for (uint16_t index = 0u; index < word_.size(); ++index)
        {
            const athena_status_t status = append_glyph(css1_transform_codepoint(word_[index],
                style.css1_transform_profile != 0u ? style.text_transform : 0u,
                (uint8_t)(index == 0u)), style.font_size,
                index == 0u ? first_glyph_flags : 0u);
            if (status != ATHENA_STATUS_SUCCESS)
            {
                return status;
            }
        }
        (void)word_.resize(0u);
        return ATHENA_STATUS_SUCCESS;
    }

    bool layout_next_utf8(const uint8_t* data, uint32_t size, uint32_t& cursor,
        uint32_t& codepoint) ATHENA_NOEXCEPT
    {
        if (cursor >= size)
        {
            return false;
        }
        const uint8_t first = data[cursor++];
        if (first < 0x80u)
        {
            codepoint = first;
            return true;
        }
        uint16_t continuation = 0u;
        uint32_t value = 0u;
        uint32_t minimum = 0u;
        if ((first >= 0xC2u) && (first <= 0xDFu))
        {
            continuation = 1u;
            value = first & 0x1Fu;
            minimum = 0x80u;
        }
        else if ((first >= 0xE0u) && (first <= 0xEFu))
        {
            continuation = 2u;
            value = first & 0x0Fu;
            minimum = 0x800u;
        }
        else if ((first >= 0xF0u) && (first <= 0xF4u))
        {
            continuation = 3u;
            value = first & 0x07u;
            minimum = 0x10000u;
        }
        else
        {
            return false;
        }
        if (cursor + continuation > size)
        {
            return false;
        }
        for (uint16_t index = 0u; index < continuation; ++index)
        {
            const uint8_t next = data[cursor++];
            if ((next & 0xC0u) != 0x80u)
            {
                return false;
            }
            value = (value << 6u) | (next & 0x3Fu);
        }
        if ((value < minimum) || (value > 0x10FFFFu) ||
            ((value >= 0xD800u) && (value <= 0xDFFFu)))
        {
            return false;
        }
        codepoint = value;
        return true;
    }

    athena_status_t layout_builder::html20_control_text(const semantic_builder& semantic,
        const athena_dom_node_t& node, const computed_style& style) ATHENA_NOEXCEPT
    {
        if ((semantic.html_profile() != ATHENA_HTML_PROFILE_HTML_2_0 &&
            semantic.html_profile() != ATHENA_HTML_PROFILE_HTML_3_2 &&
            semantic.html_profile() != ATHENA_HTML_PROFILE_HTML_4_01 && html50_controls_ == 0u) ||
            (!is_tag(semantic, node, "input") && !is_tag(semantic, node, "select")))
            return ATHENA_STATUS_SUCCESS;
        const uint16_t text_id = html20_selected_text(semantic, node);
        if (text_id == ATHENA_INVALID_ID16) return ATHENA_STATUS_SUCCESS;
        const athena_interned_string_t& string = semantic.strings_[text_id];
        const uint8_t* data = semantic.bytes(string);
        athena_dom_node_t display = node;
        display.text_id = text_id;
        (void)word_.resize(0u);
        const bool password = is_tag(semantic, node, "input") &&
            html20_type(semantic, node, "password");
        const bool select = is_tag(semantic, node, "select");
        uint32_t cursor = 0u;
        while (cursor < string.size)
        {
            uint32_t codepoint = 0u;
            if (!layout_next_utf8(data, string.size, cursor, codepoint))
                return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            if (select && (codepoint == 0x20u || codepoint == 0x09u ||
                codepoint == 0x0Au || codepoint == 0x0Du || codepoint == 0x0Cu))
            {
                if (word_.size() == 0u || word_[word_.size() - 1u] == 0x20u) continue;
                codepoint = 0x20u;
            }
            if (word_.size() == 65535u) return ATHENA_STATUS_OUT_OF_MEMORY;
            const athena_status_t status = word_.push_back(password ? 0x2Au : codepoint);
            if (status != ATHENA_STATUS_SUCCESS) return status;
        }
        if (select && word_.size() != 0u && word_[word_.size() - 1u] == 0x20u)
            (void)word_.resize(word_.size() - 1u);
        return append_word(semantic, display, style,
            (uint16_t)(&node - semantic.nodes_.data()));
    }

    athena_status_t layout_builder::append_pre_word(const semantic_builder& semantic,
        const athena_dom_node_t& node, const computed_style& style)
        ATHENA_NOEXCEPT
    {
        if (word_.size() == 0u) return ATHENA_STATUS_SUCCESS;
        const athena_status_t run_status = append_run(semantic, node, style);
        if (run_status != ATHENA_STATUS_SUCCESS) return run_status;
        for (uint16_t index = 0u; index < word_.size(); ++index)
        {
            const athena_status_t status = append_glyph(css1_transform_codepoint(word_[index],
                style.css1_transform_profile != 0u ? style.text_transform : 0u,
                (uint8_t)(index == 0u)), style.font_size,
                (word_[index] == 0x20u || word_[index] == 0x09u) ?
                    (uint16_t)ATHENA_LAYOUT_GLYPH_WHITESPACE : 0u);
            if (status != ATHENA_STATUS_SUCCESS) return status;
        }
        (void)word_.resize(0u);
        return ATHENA_STATUS_SUCCESS;
    }

    athena_status_t layout_builder::append_text(const semantic_builder& semantic,
        const athena_dom_node_t& node, const computed_style& style)
        ATHENA_NOEXCEPT
    {
        const athena_interned_string_t& string = semantic.strings_[node.text_id];
        const uint8_t* data = semantic.pool_.data() + string.offset;
        uint32_t cursor = 0u;
        if (style.preserve_space == 1u)
        {
            while (cursor < string.size)
            {
                uint32_t codepoint = 0u;
                if (!layout_next_utf8(data, string.size, cursor, codepoint))
                    return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                if (codepoint == 0x0Au)
                {
                    const athena_status_t status = append_pre_word(semantic, node, style);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                    const athena_status_t line_status = new_line(0u);
                    if (line_status != ATHENA_STATUS_SUCCESS) return line_status;
                }
                else
                {
                    if (codepoint == 0x09u)
                    {
                        const frame& current = frames_[depth_ - 1u];
                        const float advance = (float)style.font_size * 0.5f;
                        const uint32_t column = (uint32_t)((current.cursor_x - current.left) /
                            advance) + word_.size();
                        const uint16_t count = (uint16_t)(8u - (column & 7u));
                        for (uint16_t index = 0u; index < count; ++index)
                        {
                            if (word_.size() == 65535u) return ATHENA_STATUS_OUT_OF_MEMORY;
                            const athena_status_t status = word_.push_back(0x20u);
                            if (status != ATHENA_STATUS_SUCCESS) return status;
                        }
                    }
                    else
                    {
                        if (word_.size() == 65535u) return ATHENA_STATUS_OUT_OF_MEMORY;
                        const athena_status_t status = word_.push_back(codepoint);
                        if (status != ATHENA_STATUS_SUCCESS) return status;
                    }
                }
            }
            return append_pre_word(semantic, node, style);
        }
        if (style.preserve_space == 2u)
        {
            while (cursor < string.size)
            {
                uint32_t codepoint = 0u;
                if (!layout_next_utf8(data, string.size, cursor, codepoint))
                    return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                if ((codepoint == 0x0Au) || (codepoint == 0x09u) ||
                    (codepoint == 0x0Du) || (codepoint == 0x0Cu))
                {
                    const athena_status_t status = append_word(semantic, node, style);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                    frame& current = frames_[depth_ - 1u];
                    if (current.cursor_x > current.left) current.pending_space = 1u;
                }
                else
                {
                    if (codepoint == 0x20u)
                    {
                        const athena_status_t word_status = append_word(semantic, node, style);
                        if (word_status != ATHENA_STATUS_SUCCESS) return word_status;
                        const athena_status_t run_status = append_run(semantic, node, style);
                        if (run_status != ATHENA_STATUS_SUCCESS) return run_status;
                        const athena_status_t glyph_status = append_glyph(0x20u,
                            style.font_size, ATHENA_LAYOUT_GLYPH_WHITESPACE);
                        if (glyph_status != ATHENA_STATUS_SUCCESS) return glyph_status;
                        frames_[depth_ - 1u].pending_space = 0u;
                    }
                    else
                    {
                        frame& current = frames_[depth_ - 1u];
                        if ((current.pending_space != 0u) && (current.cursor_x > current.left))
                        {
                            const athena_status_t run_status = append_run(semantic, node, style);
                            if (run_status != ATHENA_STATUS_SUCCESS) return run_status;
                            const athena_status_t glyph_status = append_glyph(0x20u,
                                style.font_size, ATHENA_LAYOUT_GLYPH_WHITESPACE);
                            if (glyph_status != ATHENA_STATUS_SUCCESS) return glyph_status;
                        }
                        current.pending_space = 0u;
                        if (word_.size() == 65535u) return ATHENA_STATUS_OUT_OF_MEMORY;
                        const athena_status_t status = word_.push_back(codepoint);
                        if (status != ATHENA_STATUS_SUCCESS) return status;
                    }
                }
            }
            return append_word(semantic, node, style);
        }
        while (cursor < string.size)
        {
            uint32_t codepoint = 0u;
            if (!layout_next_utf8(data, string.size, cursor, codepoint))
            {
                return ATHENA_STATUS_UNSUPPORTED_FORMAT;
            }
            const bool whitespace = (codepoint == 0x20u) || (codepoint == 0x09u) ||
                (codepoint == 0x0Au) || (codepoint == 0x0Du) || (codepoint == 0x0Cu);
            if (whitespace)
            {
                const athena_status_t status = append_word(semantic, node, style);
                if (status != ATHENA_STATUS_SUCCESS)
                {
                    return status;
                }
                frame& current = frames_[depth_ - 1u];
                if (current.cursor_x > current.left)
                {
                    current.pending_space = 1u;
                }
            }
            else
            {
                frame& current = frames_[depth_ - 1u];
                if (current.pending_space != 0u)
                {
                    if (current.cursor_x > current.left)
                    {
                        const athena_status_t run_status = append_run(semantic, node,
                            style);
                        if (run_status == ATHENA_STATUS_SUCCESS)
                        {
                            const athena_status_t glyph_status = append_glyph(0x20u,
                                style.font_size, ATHENA_LAYOUT_GLYPH_WHITESPACE);
                            if (glyph_status != ATHENA_STATUS_SUCCESS)
                            {
                                return glyph_status;
                            }
                        }
                        else
                        {
                            return run_status;
                        }
                    }
                    current.pending_space = 0u;
                }
                if (word_.size() == 65535u)
                {
                    return ATHENA_STATUS_OUT_OF_MEMORY;
                }
                const athena_status_t status = word_.push_back(codepoint);
                if (status != ATHENA_STATUS_SUCCESS)
                {
                    return status;
                }
            }
        }
        return append_word(semantic, node, style);
    }

    athena_status_t layout_builder::build(const semantic_builder& semantic,
        const source_collection& sources, uint16_t viewport_width,
        uint16_t viewport_height, uint16_t font_size) ATHENA_NOEXCEPT
    {
        if (!ready_ || (viewport_width == 0u) || (viewport_height == 0u) ||
            (font_size == 0u))
        {
            return ATHENA_STATUS_INVALID_ARGUMENT;
        }
        profile_.struct_version = (uint16_t)ATHENA_LAYOUT_IMAGE_VERSION;
        profile_.profile = (uint16_t)ATHENA_LAYOUT_PROFILE_BASIC;
        profile_.viewport_width = viewport_width;
        profile_.viewport_height = viewport_height;
        profile_.font_size = font_size;
        profile_.flags = 0u;
        profile_.reserved = 0u;
        athena_status_t status = box_map_.resize(semantic.nodes_.size());
        if (status != ATHENA_STATUS_SUCCESS)
        {
            return status;
        }
        for (uint16_t index = 0u; index < box_map_.size(); ++index)
        {
            box_map_[index] = ATHENA_INVALID_ID16;
        }
        depth_ = 1u;
        hidden_subtree_end_ = 0u;
        frames_[0].box_index = ATHENA_INVALID_ID16;
        frames_[0].left = 0.0f;
        frames_[0].right = (float)viewport_width;
        frames_[0].flow_left = 0.0f;
        frames_[0].flow_right = (float)viewport_width;
        frames_[0].float_left = 0.0f;
        frames_[0].float_right = (float)viewport_width;
        frames_[0].float_left_bottom = 0.0f;
        frames_[0].float_right_bottom = 0.0f;
        frames_[0].cursor_x = 0.0f;
        frames_[0].cursor_y = 0.0f;
        frames_[0].line_height = (float)font_size;
        frames_[0].line_base_height = (float)font_size;
        frames_[0].line_above = 0.0f;
        frames_[0].line_below = 0.0f;
        frames_[0].vertical_raise = 0.0f;
        frames_[0].vertical_box = 0u;
        frames_[0].previous_margin_bottom = 0.0f;
        frames_[0].pending_space = 0u;
        frames_[0].line_first_glyph = 0u;
        for (uint16_t index = 0u; index < semantic.nodes_.size(); ++index)
        {
            while ((depth_ > 1u) &&
                (index >= semantic.nodes_[boxes_[frames_[depth_ - 1u].box_index].node_index].subtree_end))
            {
                status = close_box(frames_[depth_ - 1u].style);
                if (status != ATHENA_STATUS_SUCCESS)
                {
                    return status;
                }
            }
            const athena_dom_node_t& node = semantic.nodes_[index];
            const uint16_t kind = node.flags & ATHENA_DOM_NODE_KIND_MASK;
            if (kind == ATHENA_DOM_NODE_ELEMENT)
            {
                if (semantic.html_profile() == ATHENA_HTML_PROFILE_HTML_3_2 &&
                    is_tag(semantic, node, "basefont"))
                {
                    int16_t size = semantic.html32_font_size(attribute(semantic, node, "size"));
                    if (size == 0) size = 3;
                    if (depth_ > 1u)
                        frames_[depth_ - 1u].style.font_size = html32_font_metric(
                            (int16_t)(size - 4), 16u);
                    continue;
                }
                if (semantic.html_profile() == ATHENA_HTML_PROFILE_HTML_3_2 &&
                    is_tag(semantic, node, "br"))
                {
                    status = new_line(0u);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                    continue;
                }
                const uint16_t inherited_font = (depth_ > 1u) ?
                    frames_[depth_ - 1u].style.font_size : font_size;
                if ((semantic.html_profile() == ATHENA_HTML_PROFILE_HTML_3_2 ||
                    semantic.html_profile() == ATHENA_HTML_PROFILE_HTML_4_01) &&
                    is_tag(semantic, node, "table"))
                {
                    status = html32_measure_table(semantic, index,
                        depth_ > 1u ? frames_[depth_ - 1u].right - frames_[depth_ - 1u].left :
                            (float)viewport_width, inherited_font);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
                computed_style style = default_style(semantic, node, inherited_font,
                    depth_ > 1u ? frames_[depth_ - 1u].right - frames_[depth_ - 1u].left :
                        (float)viewport_width,
                    depth_ > 1u ? &frames_[depth_ - 1u].style : 0);
                if (depth_ > 1u)
                {
                    style.color = frames_[depth_ - 1u].style.color;
                }
                style.css1_profile = css1_font_;
                style.css1_color_profile = css1_color_;
                style.css1_background_profile = css1_background_;
                style.css1_spacing_profile = css1_spacing_;
                style.css1_decoration_profile = css1_decoration_;
                style.css1_transform_profile = css1_transform_;
                style.css1_align_profile = css1_align_;
                style.css1_indent_profile = css1_indent_;
                style.css1_vertical_align_profile = css1_vertical_align_;
                style.css1_margin_profile = css1_margin_;
                style.css1_padding_profile = css1_padding_;
                style.css1_border_profile = css1_border_;
                style.css1_border_color_profile = css1_border_color_;
                style.css1_border_style_profile = css1_border_style_;
                style.css1_border_shorthand_profile = css1_border_shorthand_;
                style.css1_display_profile = css1_display_;
                style.css1_float_profile = css1_float_;
                style.css1_list_style_profile = css1_list_style_;
                style.css1_box_size_profile = css1_box_size_;
                style.css1_white_space_profile = css1_white_space_;
                if (style.css1_display_profile != 0u || style.css1_list_style_profile != 0u)
                {
                    if (is_tag(semantic, node, "ul") || is_tag(semantic, node, "ol"))
                    {
                        style.display = ATHENA_LAYOUT_DISPLAY_BLOCK;
                        style.padding[3] = 40.0f;
                        style.padding_q4[3] = 640;
                        style.margin[0] = 16.0f;
                        style.margin[2] = 16.0f;
                        style.margin_q4[0] = 256;
                        style.margin_q4[2] = 256;
                    }
                    else if (is_tag(semantic, node, "li"))
                    {
                        style.display = ATHENA_LAYOUT_DISPLAY_LIST_ITEM;
                    }
                }
                if (style.css1_color_profile != 0u)
                {
                    if (style.color == 0xFF000000u) style.color = 0x000000FFu;
                    if (style.parent_color == 0xFF000000u) style.parent_color = 0x000000FFu;
                }
                if (style.css1_profile == 0u)
                {
                    style.font_size_q4 = (uint16_t)(style.font_size * 16u);
                    style.font_size_exact = (float)style.font_size;
                    css1_line_height_refresh(style);
                }
                priority priorities[67];
                memset(priorities, 0, sizeof(priorities));
                status = gather_rules(semantic, index, candidates_);
                if (status == ATHENA_STATUS_SUCCESS)
                {
                    status = apply_rules(semantic, index, candidates_, style, priorities);
                }
                if (status != ATHENA_STATUS_SUCCESS)
                {
                    return status;
                }
                if (css1_list_style_ != 0u)
                {
                    if (style.list_image == ATHENA_INVALID_ID16)
                        style.list_image_resource = ATHENA_INVALID_ID16;
                    else
                    {
                        athena_status_t image_status = ATHENA_STATUS_SUCCESS;
                        style.list_image_resource = css1_image_resource(sources, semantic,
                            style.list_image, image_status);
                        if (image_status == ATHENA_STATUS_UNSUPPORTED_FORMAT)
                            style.list_image_resource = ATHENA_INVALID_ID16;
                        else if (image_status != ATHENA_STATUS_SUCCESS) return image_status;
                    }
                }
                if (style.css1_border_style_profile != 0u)
                {
                    style.border_solid_flags = 0u;
                    for (uint8_t side = 0u; side < 4u; ++side)
                        if (style.border_styles[side] > ATHENA_CSS1_BORDER_STYLE_HIDDEN)
                            style.border_solid_flags |= (uint8_t)(1u << side);
                }
                for (uint8_t side = 0u; side < 4u; ++side)
                    if ((style.border_color_flags & (uint8_t)(1u << side)) == 0u)
                        style.border_colors[side] = style.color;
                if (css1_font_ != 0u && semantic.css1_font_document())
                {
                    athena_css1_font_t font;
                    font.node_index = index;
                    font.family_id = style.font_family_id;
                    font.weight = style.font_weight;
                    font.reserved = (uint16_t)(style.font_style | style.font_variant);
                    status = fonts_.push_back(font);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                    athena_css1_font_size_t size;
                    size.node_index = index;
                    size.size_q4 = style.font_size_q4;
                    size.reserved[0] = 0u;
                    size.reserved[1] = 0u;
                    status = font_sizes_.push_back(size);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                    athena_css1_line_height_t line_height;
                    line_height.node_index = index;
                    line_height.height_q4 = style.line_height_q4;
                    line_height.number_q8 = style.line_height_number_q8;
                    line_height.flags = style.line_height_kind;
                    status = line_heights_.push_back(line_height);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
                if (css1_color_ != 0u && semantic.css1_color_document())
                {
                    athena_css1_color_t color;
                    color.node_index = index;
                    color.reserved = 0u;
                    color.color = style.color;
                    color.background = style.background;
                    status = colors_.push_back(color);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
                if (css1_background_ != 0u && semantic.css1_background_document())
                {
                    athena_css1_background_t background;
                    background.node_index = index;
                    background.image_id = style.background_image;
                    background.position_x_q4 = style.background_position_x_q4;
                    background.position_y_q4 = style.background_position_y_q4;
                    background.flags = (uint16_t)(style.background_repeat |
                        style.background_position_flags);
                    background.reserved = 0u;
                    status = backgrounds_.push_back(background);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
                if (css1_spacing_ != 0u && semantic.css1_spacing_document())
                {
                    athena_css1_text_spacing_t spacing;
                    spacing.node_index = index;
                    spacing.word_q4 = style.word_spacing_q4;
                    spacing.letter_q4 = style.letter_spacing_q4;
                    spacing.reserved = 0u;
                    status = spacings_.push_back(spacing);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
                if (css1_decoration_ != 0u && semantic.css1_decoration_document())
                {
                    athena_css1_text_decoration_t decoration;
                    decoration.node_index = index;
                    decoration.flags = style.text_decoration;
                    decoration.reserved[0] = 0u;
                    decoration.reserved[1] = 0u;
                    status = decorations_.push_back(decoration);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
                if (css1_transform_ != 0u && semantic.css1_transform_document())
                {
                    athena_css1_text_transform_t transform;
                    transform.node_index = index;
                    transform.flags = style.text_transform;
                    transform.reserved[0] = 0u;
                    transform.reserved[1] = 0u;
                    status = transforms_.push_back(transform);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
                if (css1_align_ != 0u && semantic.css1_align_document())
                {
                    athena_css1_text_align_t align;
                    align.node_index = index;
                    align.flags = style.text_align;
                    align.reserved[0] = 0u;
                    align.reserved[1] = 0u;
                    status = aligns_.push_back(align);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
                if (css1_indent_ != 0u && semantic.css1_indent_document())
                {
                    athena_css1_text_indent_t indent;
                    indent.node_index = index;
                    indent.indent_q4 = style.text_indent_q4;
                    indent.flags = style.text_indent_flags;
                    indent.reserved = 0u;
                    status = indents_.push_back(indent);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
                if (css1_vertical_align_ != 0u && semantic.css1_vertical_align_document())
                {
                    athena_css1_vertical_align_t vertical;
                    vertical.node_index = index;
                    vertical.offset_q4 = style.vertical_align_q4;
                    vertical.kind = style.vertical_align_kind;
                    vertical.reserved = 0u;
                    status = verticals_.push_back(vertical);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
                if (css1_margin_ != 0u && semantic.css1_margin_document())
                {
                    athena_css1_margin_t margin;
                    margin.node_index = index;
                    for (uint8_t side = 0u; side < 4u; ++side)
                        margin.values_q4[side] = style.margin_q4[side];
                    margin.flags = style.margin_flags;
                    margin.reserved = 0u;
                    status = margins_.push_back(margin);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
                if (css1_padding_ != 0u && semantic.css1_padding_document())
                {
                    athena_css1_padding_t padding;
                    padding.node_index = index;
                    for (uint8_t side = 0u; side < 4u; ++side)
                        padding.values_q4[side] = style.padding_q4[side];
                    padding.flags = style.padding_flags;
                    padding.reserved = 0u;
                    status = paddings_.push_back(padding);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
                if (css1_border_ != 0u && semantic.css1_border_document())
                {
                    athena_css1_border_width_t border;
                    border.node_index = index;
                    for (uint8_t side = 0u; side < 4u; ++side)
                        border.values_q4[side] = style.border_width_q4[side];
                    border.solid_flags = style.border_solid_flags;
                    border.reserved = 0u;
                    status = borders_.push_back(border);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
                if (css1_border_color_ != 0u && semantic.css1_border_color_document())
                {
                    athena_css1_border_color_t border_color;
                    border_color.node_index = index;
                    for (uint8_t side = 0u; side < 4u; ++side)
                        border_color.colors[side] = style.border_colors[side];
                    border_color.reserved = 0u;
                    status = border_colors_.push_back(border_color);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
                if (css1_border_style_ != 0u && semantic.css1_border_style_document())
                {
                    athena_css1_border_style_t border_style;
                    border_style.node_index = index;
                    for (uint8_t side = 0u; side < 4u; ++side)
                        border_style.styles[side] = style.border_styles[side];
                    border_style.reserved[0] = 0u;
                    border_style.reserved[1] = 0u;
                    status = border_styles_.push_back(border_style);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
                if (css1_display_ != 0u && semantic.css1_display_document())
                {
                    athena_css1_display_t display;
                    display.node_index = index;
                    display.display = style.display == 0u ? (uint8_t)ATHENA_CSS1_DISPLAY_NONE :
                        style.display == ATHENA_LAYOUT_DISPLAY_BLOCK ? (uint8_t)ATHENA_CSS1_DISPLAY_BLOCK :
                        style.display == ATHENA_LAYOUT_DISPLAY_INLINE ? (uint8_t)ATHENA_CSS1_DISPLAY_INLINE :
                        (uint8_t)ATHENA_CSS1_DISPLAY_LIST_ITEM;
                    display.reserved = 0u;
                    status = displays_.push_back(display);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
                if (css1_float_ != 0u && semantic.css1_float_document())
                {
                    athena_css1_float_t value;
                    value.node_index = index;
                    value.flags = (uint8_t)((style.float_mode == 1u ? (uint8_t)ATHENA_CSS1_FLOAT_LEFT :
                        style.float_mode == 2u ? (uint8_t)ATHENA_CSS1_FLOAT_RIGHT : (uint8_t)0u) |
                        (style.clear_mode == 1u ? (uint8_t)ATHENA_CSS1_CLEAR_LEFT :
                        style.clear_mode == 2u ? (uint8_t)ATHENA_CSS1_CLEAR_RIGHT :
                        style.clear_mode == 3u ? (uint8_t)ATHENA_CSS1_CLEAR_BOTH : (uint8_t)0u));
                    value.reserved = 0u;
                    status = floats_.push_back(value);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
                if (css1_list_style_ != 0u && semantic.css1_list_style_document())
                {
                    athena_css1_list_style_t value;
                    value.node_index = index;
                    value.image_id = style.list_image;
                    value.image_resource = style.list_image_resource;
                    value.type = style.list_type;
                    value.position = style.list_position;
                    status = list_styles_.push_back(value);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
                if (css1_box_size_ != 0u && semantic.css1_box_size_document())
                {
                    athena_css1_box_size_t value;
                    memset(&value, 0, sizeof(value));
                    value.node_index = index;
                    value.width_kind = style.width.kind;
                    value.height_kind = style.height.kind;
                    value.width_value = style.width.value;
                    value.height_value = style.height.value;
                    status = box_sizes_.push_back(value);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
                if (css1_white_space_ != 0u && semantic.css1_white_space_document())
                {
                    athena_css1_white_space_t value;
                    value.node_index = index;
                    value.mode = (uint8_t)(style.preserve_space == 1u ? ATHENA_CSS1_WHITE_SPACE_PRE :
                        style.nowrap != 0u ? ATHENA_CSS1_WHITE_SPACE_NOWRAP :
                        ATHENA_CSS1_WHITE_SPACE_NORMAL);
                    value.reserved = 0u;
                    status = white_spaces_.push_back(value);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
                if (css1_cascade_ != 0u && semantic.css1_cascade_document())
                {
                    athena_css1_cascade_t value;
                    value.node_index = index;
                    value.rule_index = style.color_rule;
                    value.declaration_index = style.color_declaration;
                    value.ids = style.color_ids;
                    value.classes = style.color_classes;
                    value.tags = style.color_tags;
                    value.flags = style.color_flags;
                    value.reserved = 0u;
                    status = cascades_.push_back(value);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
                if (hidden_subtree_end_ > index) continue;
                hidden_subtree_end_ = 0u;
                if (style.display == 0u)
                {
                    hidden_subtree_end_ = node.subtree_end;
                    if (css1_display_ == 0u) index = (uint16_t)(node.subtree_end - 1u);
                    continue;
                }
                uint16_t image_resource = ATHENA_INVALID_ID16;
                if (((semantic.html_profile() == ATHENA_HTML_PROFILE_HTML_1_0) &&
                    is_tag(semantic, node, "img")) ||
                    ((semantic.html_profile() == ATHENA_HTML_PROFILE_HTML_2_0 ||
                        semantic.html_profile() == ATHENA_HTML_PROFILE_HTML_3_2 ||
                        semantic.html_profile() == ATHENA_HTML_PROFILE_HTML_4_01 ||
                        html50_controls_ != 0u) &&
                        (is_tag(semantic, node, "img") ||
                            (is_tag(semantic, node, "input") &&
                                html20_type(semantic, node, "image")))))
                {
                    status = html1_image(semantic, sources, node, style, &image_resource);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
                status = start_box(semantic, node, style, index);
                if (status != ATHENA_STATUS_SUCCESS)
                {
                    return status;
                }
                if ((css1_display_ != 0u || css1_list_style_ != 0u) &&
                    style.display == ATHENA_LAYOUT_DISPLAY_LIST_ITEM)
                {
                    uint16_t ordinal = 1u;
                    const uint16_t parent = node.parent;
                    for (uint16_t previous = index; previous != 0u;)
                    {
                        --previous;
                        if (previous <= parent) break;
                        if (semantic.nodes_[previous].parent == parent &&
                            is_tag(semantic, semantic.nodes_[previous], "li")) ++ordinal;
                    }
                    status = append_marker(semantic, node, style, index, ordinal);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
                status = html20_control_text(semantic, node, style);
                if (status != ATHENA_STATUS_SUCCESS) return status;
                if (image_resource != ATHENA_INVALID_ID16)
                {
                    image_request request;
                    request.box_index = (uint16_t)(boxes_.size() - 1u);
                    request.string_id = attribute(semantic, node, "src");
                    request.resource_index = image_resource;
                    request.flags = 1u;
                    status = image_requests_.push_back(request);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
            }
            else if (kind == ATHENA_DOM_NODE_TEXT)
            {
                if (box_map_[node.parent] == ATHENA_INVALID_ID16)
                {
                    continue;
                }
                const athena_layout_box_t& parent = boxes_[box_map_[node.parent]];
                computed_style style;
                memset(&style, 0, sizeof(style));
                style.color = parent.color;
                style.font_size = parent.font_size;
                style.css1_spacing_profile = css1_spacing_;
                style.word_spacing_q4 = frames_[depth_ - 1u].style.word_spacing_q4;
                style.letter_spacing_q4 = frames_[depth_ - 1u].style.letter_spacing_q4;
                style.css1_transform_profile = css1_transform_;
                style.text_transform = frames_[depth_ - 1u].style.text_transform;
                style.css1_align_profile = css1_align_;
                if (css1_white_space_ != 0u)
                {
                    style.preserve_space = frames_[depth_ - 1u].style.preserve_space;
                    style.nowrap = frames_[depth_ - 1u].style.nowrap;
                }
                if (html50_controls_ != 0u)
                    style.preserve_space = frames_[depth_ - 1u].style.preserve_space;
                if (semantic.html_profile() == ATHENA_HTML_PROFILE_HTML_1_0 ||
                    semantic.html_profile() == ATHENA_HTML_PROFILE_HTML_2_0 ||
                    semantic.html_profile() == ATHENA_HTML_PROFILE_HTML_3_2)
                {
                    style.preserve_space = 2u;
                    uint16_t ancestor = node.parent;
                    uint16_t level = 0u;
                    while ((ancestor != ATHENA_INVALID_ID16) && (level < 256u))
                    {
                        const athena_dom_node_t& item = semantic.nodes_[ancestor];
                        if (is_tag(semantic, item, "pre") || is_tag(semantic, item, "xmp") ||
                            is_tag(semantic, item, "listing") ||
                            is_tag(semantic, item, "plaintext") ||
                            ((semantic.html_profile() == ATHENA_HTML_PROFILE_HTML_2_0 ||
                                semantic.html_profile() == ATHENA_HTML_PROFILE_HTML_3_2) &&
                                is_tag(semantic, item, "textarea")))
                        {
                            style.preserve_space = 1u;
                            break;
                        }
                        ancestor = item.parent;
                        ++level;
                    }
                    if (semantic.html_profile() == ATHENA_HTML_PROFILE_HTML_1_0)
                    {
                        uint16_t sibling = node.previous_sibling;
                        while ((style.preserve_space == 2u) &&
                            (sibling != ATHENA_INVALID_ID16))
                        {
                            if (is_tag(semantic, semantic.nodes_[sibling], "plaintext"))
                            {
                                style.preserve_space = 1u;
                                break;
                            }
                            sibling = semantic.nodes_[sibling].previous_sibling;
                        }
                    }
                }
                if (semantic.html_profile() == ATHENA_HTML_PROFILE_HTML_3_2)
                {
                    style.text_align = frames_[depth_ - 1u].style.text_align;
                    style.nowrap = frames_[depth_ - 1u].style.nowrap;
                }
                status = append_text(semantic, node, style);
                if (status != ATHENA_STATUS_SUCCESS)
                {
                    return status;
                }
            }
        }
        while (depth_ > 1u)
        {
            status = close_box(frames_[depth_ - 1u].style);
            if (status != ATHENA_STATUS_SUCCESS)
            {
                return status;
            }
        }
        return ATHENA_STATUS_SUCCESS;
    }

    athena_status_t layout_builder::add_records(section_storage& sections,
        uint16_t id, const void* data, uint16_t stride, uint16_t count,
        uint16_t alignment) ATHENA_NOEXCEPT
    {
        const uint32_t bytes = (uint32_t)stride * count;
        athena_status_t status = sections.add(id, 0u, stride, bytes, count,
            count != 0u ? 1u : 0u, alignment);
        if ((status == ATHENA_STATUS_SUCCESS) && (bytes != 0u))
        {
            const uint16_t index = sections.find(id);
            status = sections.assign(index, bytes, alignment);
            if (status == ATHENA_STATUS_SUCCESS)
            {
                memcpy(const_cast<void*>(sections.items[index].data), data, bytes);
            }
        }
        return status;
    }

    athena_status_t layout_builder::attach(section_storage& sections)
        ATHENA_NOEXCEPT
    {
        athena_status_t status = add_records(sections,
            ATHENA_PACKAGE_SECTION_LAYOUT_PROFILE, &profile_,
            (uint16_t)sizeof(profile_), 1u, 4u);
        if (status == ATHENA_STATUS_SUCCESS)
        {
            status = add_records(sections, ATHENA_PACKAGE_SECTION_LAYOUT,
                boxes_.data(), (uint16_t)sizeof(athena_layout_box_t), boxes_.size(), 4u);
        }
        if (status == ATHENA_STATUS_SUCCESS)
        {
            status = add_records(sections, ATHENA_PACKAGE_SECTION_LAYOUT_TEXT,
                texts_.data(), (uint16_t)sizeof(athena_layout_text_t), texts_.size(), 4u);
        }
        if (status == ATHENA_STATUS_SUCCESS)
        {
            status = add_records(sections, ATHENA_PACKAGE_SECTION_LAYOUT_GLYPHS,
                glyphs_.data(), (uint16_t)sizeof(athena_layout_glyph_t), glyphs_.size(), 4u);
        }
        if (status == ATHENA_STATUS_SUCCESS && css1_font_ != 0u && fonts_.size() != 0u)
        {
            status = add_records(sections, ATHENA_PACKAGE_SECTION_CSS_1_FONT,
                fonts_.data(), (uint16_t)sizeof(athena_css1_font_t), fonts_.size(), 2u);
            if (status == ATHENA_STATUS_SUCCESS)
                sections.items[sections.find(ATHENA_PACKAGE_SECTION_CSS_1_FONT)].section.version =
                    ATHENA_PACKAGE_SECTION_CSS_1_FONT_VERSION_2;
        }
        if (status == ATHENA_STATUS_SUCCESS && css1_font_ != 0u && font_sizes_.size() != 0u)
        {
            status = add_records(sections, ATHENA_PACKAGE_SECTION_CSS_1_FONT_SIZE,
                font_sizes_.data(), (uint16_t)sizeof(athena_css1_font_size_t), font_sizes_.size(), 2u);
        }
        if (status == ATHENA_STATUS_SUCCESS && css1_font_ != 0u && line_heights_.size() != 0u)
        {
            status = add_records(sections, ATHENA_PACKAGE_SECTION_CSS_1_LINE_HEIGHT,
                line_heights_.data(), (uint16_t)sizeof(athena_css1_line_height_t),
                line_heights_.size(), 2u);
        }
        if (status == ATHENA_STATUS_SUCCESS && css1_color_ != 0u && colors_.size() != 0u)
        {
            status = add_records(sections, ATHENA_PACKAGE_SECTION_CSS_1_COLOR,
                colors_.data(), (uint16_t)sizeof(athena_css1_color_t), colors_.size(), 4u);
        }
        if (status == ATHENA_STATUS_SUCCESS && css1_background_ != 0u && backgrounds_.size() != 0u)
        {
            status = add_records(sections, ATHENA_PACKAGE_SECTION_CSS_1_BACKGROUND,
                backgrounds_.data(), (uint16_t)sizeof(athena_css1_background_t),
                backgrounds_.size(), 4u);
        }
        if (status == ATHENA_STATUS_SUCCESS && css1_spacing_ != 0u && spacings_.size() != 0u)
        {
            status = add_records(sections, ATHENA_PACKAGE_SECTION_CSS_1_TEXT_SPACING,
                spacings_.data(), (uint16_t)sizeof(athena_css1_text_spacing_t),
                spacings_.size(), 2u);
        }
        if (status == ATHENA_STATUS_SUCCESS && css1_decoration_ != 0u && decorations_.size() != 0u)
        {
            status = add_records(sections, ATHENA_PACKAGE_SECTION_CSS_1_TEXT_DECORATION,
                decorations_.data(), (uint16_t)sizeof(athena_css1_text_decoration_t),
                decorations_.size(), 2u);
        }
        if (status == ATHENA_STATUS_SUCCESS && css1_transform_ != 0u && transforms_.size() != 0u)
        {
            status = add_records(sections, ATHENA_PACKAGE_SECTION_CSS_1_TEXT_TRANSFORM,
                transforms_.data(), (uint16_t)sizeof(athena_css1_text_transform_t),
                transforms_.size(), 2u);
        }
        if (status == ATHENA_STATUS_SUCCESS && css1_align_ != 0u && aligns_.size() != 0u)
        {
            status = add_records(sections, ATHENA_PACKAGE_SECTION_CSS_1_TEXT_ALIGN,
                aligns_.data(), (uint16_t)sizeof(athena_css1_text_align_t), aligns_.size(), 2u);
        }
        if (status == ATHENA_STATUS_SUCCESS && css1_indent_ != 0u && indents_.size() != 0u)
        {
            status = add_records(sections, ATHENA_PACKAGE_SECTION_CSS_1_TEXT_INDENT,
                indents_.data(), (uint16_t)sizeof(athena_css1_text_indent_t), indents_.size(), 2u);
        }
        if (status == ATHENA_STATUS_SUCCESS && css1_vertical_align_ != 0u && verticals_.size() != 0u)
        {
            status = add_records(sections, ATHENA_PACKAGE_SECTION_CSS_1_VERTICAL_ALIGN,
                verticals_.data(), (uint16_t)sizeof(athena_css1_vertical_align_t), verticals_.size(), 2u);
        }
        if (status == ATHENA_STATUS_SUCCESS && css1_margin_ != 0u && margins_.size() != 0u)
        {
            status = add_records(sections, ATHENA_PACKAGE_SECTION_CSS_1_MARGIN,
                margins_.data(), (uint16_t)sizeof(athena_css1_margin_t), margins_.size(), 2u);
        }
        if (status == ATHENA_STATUS_SUCCESS && css1_padding_ != 0u && paddings_.size() != 0u)
        {
            status = add_records(sections, ATHENA_PACKAGE_SECTION_CSS_1_PADDING,
                paddings_.data(), (uint16_t)sizeof(athena_css1_padding_t), paddings_.size(), 2u);
        }
        if (status == ATHENA_STATUS_SUCCESS && css1_border_ != 0u && borders_.size() != 0u)
        {
            status = add_records(sections, ATHENA_PACKAGE_SECTION_CSS_1_BORDER_WIDTH,
                borders_.data(), (uint16_t)sizeof(athena_css1_border_width_t), borders_.size(), 2u);
        }
        if (status == ATHENA_STATUS_SUCCESS && css1_border_color_ != 0u && border_colors_.size() != 0u)
        {
            status = add_records(sections, ATHENA_PACKAGE_SECTION_CSS_1_BORDER_COLOR,
                border_colors_.data(), (uint16_t)sizeof(athena_css1_border_color_t),
                border_colors_.size(), 4u);
        }
        if (status == ATHENA_STATUS_SUCCESS && css1_border_style_ != 0u && border_styles_.size() != 0u)
        {
            status = add_records(sections, ATHENA_PACKAGE_SECTION_CSS_1_BORDER_STYLE,
                border_styles_.data(), (uint16_t)sizeof(athena_css1_border_style_t),
                border_styles_.size(), 2u);
        }
        if (status == ATHENA_STATUS_SUCCESS && css1_display_ != 0u && displays_.size() != 0u)
        {
            status = add_records(sections, ATHENA_PACKAGE_SECTION_CSS_1_DISPLAY,
                displays_.data(), (uint16_t)sizeof(athena_css1_display_t), displays_.size(), 2u);
        }
        if (status == ATHENA_STATUS_SUCCESS && css1_float_ != 0u && floats_.size() != 0u)
        {
            status = add_records(sections, ATHENA_PACKAGE_SECTION_CSS_1_FLOAT,
                floats_.data(), (uint16_t)sizeof(athena_css1_float_t), floats_.size(), 2u);
        }
        if (status == ATHENA_STATUS_SUCCESS && css1_list_style_ != 0u && list_styles_.size() != 0u)
        {
            status = add_records(sections, ATHENA_PACKAGE_SECTION_CSS_1_LIST_STYLE,
                list_styles_.data(), (uint16_t)sizeof(athena_css1_list_style_t), list_styles_.size(), 2u);
        }
        if (status == ATHENA_STATUS_SUCCESS && css1_box_size_ != 0u && box_sizes_.size() != 0u)
        {
            status = add_records(sections, ATHENA_PACKAGE_SECTION_CSS_1_BOX_SIZE,
                box_sizes_.data(), (uint16_t)sizeof(athena_css1_box_size_t), box_sizes_.size(), 4u);
        }
        if (status == ATHENA_STATUS_SUCCESS && css1_white_space_ != 0u && white_spaces_.size() != 0u)
        {
            status = add_records(sections, ATHENA_PACKAGE_SECTION_CSS_1_WHITE_SPACE,
                white_spaces_.data(), (uint16_t)sizeof(athena_css1_white_space_t), white_spaces_.size(), 2u);
        }
        if (status == ATHENA_STATUS_SUCCESS && css1_cascade_ != 0u && cascades_.size() != 0u)
        {
            status = add_records(sections, ATHENA_PACKAGE_SECTION_CSS_1_CASCADE,
                cascades_.data(), (uint16_t)sizeof(athena_css1_cascade_t), cascades_.size(), 2u);
        }
        return status;
    }

    class paint_builder
    {
        friend class zoom_builder;
        athena::vector<athena_paint_command_t> commands_;
        athena::vector<athena_paint_batch_t> batches_;
        athena::vector<athena_paint_clip_t> clips_;
        athena::vector<uint16_t> images_;
        athena::vector<uint16_t> clip_for_box_;
        bool ready_;

        static uint16_t image_resource(const source_collection& sources,
            const semantic_builder& semantic, uint16_t string_id,
            athena_status_t& status) ATHENA_NOEXCEPT
        {
            return layout_builder::css1_image_resource(sources, semantic, string_id, status);
        }

        athena_status_t append_command(uint16_t box_index,
            uint16_t source_index, uint32_t color,
            float x, float y, float width, float height, uint8_t kind)
            ATHENA_NOEXCEPT
        {
            if ((commands_.size() == 65535u) || (box_index >= clip_for_box_.size()))
            {
                return ATHENA_STATUS_OUT_OF_MEMORY;
            }
            athena_paint_command_t command;
            memset(&command, 0, sizeof(command));
            command.x = x;
            command.y = y;
            command.width = width;
            command.height = height;
            command.color = color;
            command.source_index = source_index;
            command.box_index = box_index;
            command.clip_index = clip_for_box_[box_index];
            command.kind = kind;
            return commands_.push_back(command);
        }

        athena_status_t append_borders(const layout_builder& layout, uint16_t box_index)
            ATHENA_NOEXCEPT
        {
            if (layout.css1_border_ == 0u) return ATHENA_STATUS_SUCCESS;
            const athena_layout_box_t& box = layout.boxes_[box_index];
            const athena_css1_border_width_t* border = 0;
            for (uint16_t index = 0u; index < layout.borders_.size(); ++index)
                if (layout.borders_[index].node_index == box.node_index)
                {
                    border = &layout.borders_[index];
                    break;
                }
            if (border == 0) return ATHENA_STATUS_INVALID_STATE;
            const athena_css1_border_color_t* border_color = 0;
            if (layout.css1_border_color_ != 0u)
            {
                for (uint16_t index = 0u; index < layout.border_colors_.size(); ++index)
                    if (layout.border_colors_[index].node_index == box.node_index)
                    {
                        border_color = &layout.border_colors_[index];
                        break;
                    }
                if (border_color == 0) return ATHENA_STATUS_INVALID_STATE;
            }
            const athena_css1_border_style_t* border_style = 0;
            if (layout.css1_border_style_ != 0u)
            {
                for (uint16_t index = 0u; index < layout.border_styles_.size(); ++index)
                    if (layout.border_styles_[index].node_index == box.node_index)
                    {
                        border_style = &layout.border_styles_[index];
                        break;
                    }
                if (border_style == 0) return ATHENA_STATUS_INVALID_STATE;
            }
            const float middle_height = box.height - (float)(border->values_q4[0] / 16u) -
                (float)(border->values_q4[2] / 16u) > 0.0f ? box.height -
                (float)(border->values_q4[0] / 16u) - (float)(border->values_q4[2] / 16u) : 0.0f;
            for (uint8_t side = 0u; side < 4u; ++side)
            {
                const float width = (float)(border->values_q4[side] / 16u);
                if ((border->solid_flags & (uint8_t)(1u << side)) == 0u || width == 0.0f) continue;
                const uint32_t color = border_color != 0 ? border_color->colors[side] : box.color;
                if (border_style != 0)
                {
                    for (uint16_t rect_index = 0u;; ++rect_index)
                    {
                        athena_paint_command_t fragment;
                        if (!athena_css1_border_style_rect(&box, border->values_q4,
                            border_style->styles[side], color, side, rect_index, &fragment)) break;
                        const athena_status_t status = append_command(box_index, box_index,
                            fragment.color, fragment.x, fragment.y, fragment.width,
                            fragment.height, ATHENA_PAINT_RECT);
                        if (status != ATHENA_STATUS_SUCCESS) return status;
                        if (rect_index == 65535u) break;
                    }
                    continue;
                }
                const float x = side == 1u ? box.x + box.width - width : box.x;
                const float y = side == 2u ? box.y + box.height - width :
                    (side == 0u ? box.y : box.y + (float)(border->values_q4[0] / 16u));
                const athena_status_t status = append_command(box_index, box_index, color,
                    x, y, (side & 1u) != 0u ? width : box.width,
                    (side & 1u) != 0u ? middle_height : width, ATHENA_PAINT_RECT);
                if (status != ATHENA_STATUS_SUCCESS) return status;
            }
            return ATHENA_STATUS_SUCCESS;
        }

        athena_status_t append_text(const semantic_builder& semantic,
            const layout_builder& layout, uint16_t text_index) ATHENA_NOEXCEPT
        {
            const athena_layout_text_t& text = layout.texts_[text_index];
            const athena_dom_node_t& node = semantic.nodes_[text.node_index];
            const uint8_t marker = (text.flags & ATHENA_LAYOUT_TEXT_LIST_MARKER) != 0u;
            if ((marker == 0u && ((node.parent == ATHENA_INVALID_ID16) ||
                (layout.box_map_[node.parent] == ATHENA_INVALID_ID16))) ||
                (marker != 0u && layout.box_map_[text.node_index] == ATHENA_INVALID_ID16))
            {
                return ATHENA_STATUS_INVALID_STATE;
            }
            const uint16_t box_index = marker != 0u ? layout.box_map_[text.node_index] :
                layout.box_map_[node.parent];
            const float width = layout.css1_spacing_ != 0u || layout.css1_align_ != 0u ?
                (float)text.reserved / 16.0f : (float)(text.glyph_count * text.font_size) * 0.5f;
            athena_status_t status = append_command(box_index, text_index,
                text.color, text.x, text.y, width, (float)text.font_size,
                ATHENA_PAINT_TEXT);
            if (status != ATHENA_STATUS_SUCCESS || layout.css1_decoration_ == 0u ||
                !semantic.css1_decoration_document()) return status;
            uint16_t pending = 0u;
            uint32_t colors[3] = {0u, 0u, 0u};
            uint16_t owner_index = box_index;
            for (uint16_t level = 0u; level < 256u; ++level)
            {
                const athena_layout_box_t& owner = layout.boxes_[owner_index];
                const athena_css1_text_decoration_t* decoration = 0;
                for (uint16_t index = 0u; index < layout.decorations_.size(); ++index)
                    if (layout.decorations_[index].node_index == owner.node_index)
                    {
                        decoration = &layout.decorations_[index];
                        break;
                    }
                if (decoration == 0) return ATHENA_STATUS_INVALID_STATE;
                for (uint8_t part = 0u; part < 3u; ++part)
                {
                    const uint16_t flag = (uint16_t)((uint16_t)1u << part);
                    if ((pending & flag) == 0u && (decoration->flags & flag) != 0u)
                    {
                        pending = (uint16_t)(pending | flag);
                        colors[part] = owner.color;
                    }
                }
                if (owner.parent == ATHENA_INVALID_ID16) break;
                owner_index = owner.parent;
            }
            for (uint8_t part = 0u; part < 3u; ++part)
            {
                const uint16_t flag = (uint16_t)((uint16_t)1u << part);
                if ((pending & flag) == 0u) continue;
                const float y = part == 0u ? text.y + (float)text.font_size : part == 1u ?
                    text.y - 1.0f : text.y + (float)(text.font_size * 9u) / 16.0f;
                status = append_command(box_index, text_index, colors[part],
                    text.x, y, width, 1.0f, ATHENA_PAINT_RECT);
                if (status != ATHENA_STATUS_SUCCESS) return status;
            }
            return ATHENA_STATUS_SUCCESS;
        }

        athena_status_t make_batches() ATHENA_NOEXCEPT
        {
            for (uint16_t index = 0u; index < commands_.size(); ++index)
            {
                const athena_paint_command_t& command = commands_[index];
                const uint16_t atlas = command.kind == ATHENA_PAINT_IMAGE ?
                    command.source_index : ATHENA_INVALID_ID16;
                if ((batches_.size() != 0u) &&
                    (batches_[batches_.size() - 1u].pipeline == command.kind) &&
                    (batches_[batches_.size() - 1u].atlas_page == atlas) &&
                    (batches_[batches_.size() - 1u].clip_index == command.clip_index))
                {
                    ++batches_[batches_.size() - 1u].command_count;
                    continue;
                }
                if (batches_.size() == 65535u)
                {
                    return ATHENA_STATUS_OUT_OF_MEMORY;
                }
                athena_paint_batch_t batch;
                memset(&batch, 0, sizeof(batch));
                batch.first_command = index;
                batch.command_count = 1u;
                batch.clip_index = command.clip_index;
                batch.atlas_page = atlas;
                batch.pipeline = command.kind;
                batch.blend = ATHENA_PAINT_BLEND_ALPHA;
                const athena_status_t status = batches_.push_back(batch);
                if (status != ATHENA_STATUS_SUCCESS)
                {
                    return status;
                }
            }
            return ATHENA_STATUS_SUCCESS;
        }

    public:
        explicit paint_builder(athena::memory_resource& memory) ATHENA_NOEXCEPT
            : commands_(memory), batches_(memory), clips_(memory), images_(memory),
              clip_for_box_(memory), ready_(false)
        {
            ready_ = commands_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                batches_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                clips_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                images_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                clip_for_box_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                commands_.reserve(64u) == ATHENA_STATUS_SUCCESS &&
                batches_.reserve(16u) == ATHENA_STATUS_SUCCESS &&
                clips_.reserve(16u) == ATHENA_STATUS_SUCCESS &&
                images_.reserve(64u) == ATHENA_STATUS_SUCCESS &&
                clip_for_box_.reserve(64u) == ATHENA_STATUS_SUCCESS;
        }

        bool ready() const ATHENA_NOEXCEPT
        {
            return ready_;
        }

        void reset() ATHENA_NOEXCEPT
        {
            commands_.clear();
            batches_.clear();
            clips_.clear();
            images_.clear();
            clip_for_box_.clear();
        }

        athena_status_t build(const source_collection& sources,
            const semantic_builder& semantic, const layout_builder& layout)
            ATHENA_NOEXCEPT
        {
            if (!ready_ || (layout.boxes_.size() == 0u))
            {
                return ATHENA_STATUS_INVALID_ARGUMENT;
            }
            athena_status_t status = images_.resize(layout.boxes_.size());
            if (status == ATHENA_STATUS_SUCCESS)
            {
                status = clip_for_box_.resize(layout.boxes_.size());
            }
            if (status != ATHENA_STATUS_SUCCESS)
            {
                return status;
            }
            for (uint16_t index = 0u; index < layout.boxes_.size(); ++index)
            {
                images_[index] = ATHENA_INVALID_ID16;
                clip_for_box_[index] = ATHENA_INVALID_ID16;
            }
            for (uint16_t index = 0u; index < layout.image_requests_.size(); ++index)
            {
                const layout_builder::image_request& request =
                    layout.image_requests_[index];
                if (request.box_index >= images_.size())
                {
                    return ATHENA_STATUS_INVALID_STATE;
                }
                const uint16_t resource = request.resource_index != ATHENA_INVALID_ID16 ?
                    request.resource_index : image_resource(sources, semantic,
                        request.string_id, status);
                if ((status != ATHENA_STATUS_SUCCESS) ||
                    (resource >= sources.items.size()) ||
                    (sources.items[resource].kind != ATHENA_SOURCE_KIND_RESOURCE))
                {
                    return status != ATHENA_STATUS_SUCCESS ? status :
                        (athena_status_t)ATHENA_STATUS_UNSUPPORTED_FORMAT;
                }
                images_[request.box_index] = resource;
            }
            uint16_t clip_request = 0u;
            for (uint16_t box_index = 0u; box_index < layout.boxes_.size(); ++box_index)
            {
                const athena_layout_box_t& box = layout.boxes_[box_index];
                const uint16_t parent = box.parent == ATHENA_INVALID_ID16 ?
                    ATHENA_INVALID_ID16 : clip_for_box_[box.parent];
                clip_for_box_[box_index] = parent;
                if ((clip_request == layout.clip_requests_.size()) ||
                    (layout.clip_requests_[clip_request] != box_index))
                {
                    if ((clip_request < layout.clip_requests_.size()) &&
                        (layout.clip_requests_[clip_request] < box_index))
                    {
                        return ATHENA_STATUS_INVALID_STATE;
                    }
                    continue;
                }
                ++clip_request;
                athena_paint_clip_t clip;
                memset(&clip, 0, sizeof(clip));
                clip.x = box.x;
                clip.y = box.y;
                clip.width = box.width;
                clip.height = box.height;
                clip.box_index = box_index;
                clip.parent = parent;
                if (parent != ATHENA_INVALID_ID16)
                {
                    const athena_paint_clip_t& parent_clip = clips_[parent];
                    const float right = clip.x + clip.width < parent_clip.x +
                        parent_clip.width ? clip.x + clip.width : parent_clip.x +
                        parent_clip.width;
                    const float bottom = clip.y + clip.height < parent_clip.y +
                        parent_clip.height ? clip.y + clip.height : parent_clip.y +
                        parent_clip.height;
                    clip.x = clip.x > parent_clip.x ? clip.x : parent_clip.x;
                    clip.y = clip.y > parent_clip.y ? clip.y : parent_clip.y;
                    clip.width = right > clip.x ? right - clip.x : 0.0f;
                    clip.height = bottom > clip.y ? bottom - clip.y : 0.0f;
                    clip.depth = (uint16_t)(parent_clip.depth + 1u);
                }
                if (clips_.size() == 65535u)
                {
                    return ATHENA_STATUS_OUT_OF_MEMORY;
                }
                clip_for_box_[box_index] = clips_.size();
                status = clips_.push_back(clip);
                if (status != ATHENA_STATUS_SUCCESS)
                {
                    return status;
                }
            }
            uint16_t next_text = 0u;
            for (uint16_t box_index = 0u; box_index < layout.boxes_.size(); ++box_index)
            {
                const athena_layout_box_t& box = layout.boxes_[box_index];
                if (((box.background & 0xFFu) != 0u) && (box.width > 0.0f) &&
                    (box.height > 0.0f))
                {
                    status = append_command(box_index, ATHENA_INVALID_ID16,
                        box.background, box.x, box.y, box.width, box.height,
                        ATHENA_PAINT_RECT);
                    if (status != ATHENA_STATUS_SUCCESS)
                    {
                        return status;
                    }
                }
                status = append_borders(layout, box_index);
                if (status != ATHENA_STATUS_SUCCESS) return status;
                if (images_[box_index] != ATHENA_INVALID_ID16)
                {
                    const athena_css1_background_t* background = 0;
                    if (layout.css1_background_ != 0u && semantic.css1_background_document())
                        for (uint16_t index = 0u; index < layout.backgrounds_.size(); ++index)
                            if (layout.backgrounds_[index].node_index == box.node_index)
                            {
                                background = &layout.backgrounds_[index];
                                break;
                            }
                    if ((background != 0) && (background->image_id != ATHENA_INVALID_ID16))
                    {
                        const bool fixed = (background->flags & ATHENA_CSS1_BACKGROUND_ATTACHMENT_FIXED) != 0u;
                        const float origin_x = fixed ? 0.0f : box.x + box.padding[3];
                        const float origin_y = fixed ? 0.0f : box.y + box.padding[0];
                        const float area_width = fixed ? (float)layout.profile_.viewport_width : box.width;
                        const float area_height = fixed ? (float)layout.profile_.viewport_height : box.height;
                        float start_x = origin_x + (float)background->position_x_q4 / 16.0f;
                        float start_y = origin_y + (float)background->position_y_q4 / 16.0f;
                        if ((background->flags & ATHENA_CSS1_BACKGROUND_POSITION_X_PERCENT) != 0u)
                            start_x = origin_x + (area_width - 1.0f) *
                                ((float)background->position_x_q4 / 1600.0f);
                        if ((background->flags & ATHENA_CSS1_BACKGROUND_POSITION_Y_PERCENT) != 0u)
                            start_y = origin_y + (area_height - 1.0f) *
                                ((float)background->position_y_q4 / 1600.0f);
                        if ((background->flags & ATHENA_CSS1_BACKGROUND_REPEAT_X) != 0u && start_x > origin_x)
                        {
                            const float periods = start_x - origin_x;
                            const uint32_t whole = (uint32_t)periods + ((float)(uint32_t)periods < periods ? 1u : 0u);
                            start_x -= (float)whole;
                        }
                        if ((background->flags & ATHENA_CSS1_BACKGROUND_REPEAT_Y) != 0u && start_y > origin_y)
                        {
                            const float periods = start_y - origin_y;
                            const uint32_t whole = (uint32_t)periods + ((float)(uint32_t)periods < periods ? 1u : 0u);
                            start_y -= (float)whole;
                        }
                        const float remaining_x = origin_x + area_width - start_x;
                        const float remaining_y = origin_y + area_height - start_y;
                        const uint32_t count_x = (background->flags & ATHENA_CSS1_BACKGROUND_REPEAT_X) != 0u ?
                            (uint32_t)remaining_x + ((float)(uint32_t)remaining_x < remaining_x ? 1u : 0u) : 1u;
                        const uint32_t count_y = (background->flags & ATHENA_CSS1_BACKGROUND_REPEAT_Y) != 0u ?
                            (uint32_t)remaining_y + ((float)(uint32_t)remaining_y < remaining_y ? 1u : 0u) : 1u;
                        for (uint32_t y = 0u; y < count_y; ++y)
                            for (uint32_t x = 0u; x < count_x; ++x)
                            {
                                status = append_command(box_index, images_[box_index],
                                    0xFFFFFFFFu, start_x + (float)x, start_y + (float)y,
                                    1.0f, 1.0f, ATHENA_PAINT_IMAGE);
                                if (status != ATHENA_STATUS_SUCCESS) return status;
                            }
                    }
                    else
                    {
                        status = append_command(box_index, images_[box_index],
                            0xFFFFFFFFu, box.x, box.y, box.width, box.height,
                            ATHENA_PAINT_IMAGE);
                        if (status != ATHENA_STATUS_SUCCESS) return status;
                    }
                }
                for (uint16_t index = 0u; index < layout.list_image_requests_.size(); ++index)
                {
                    const layout_builder::list_image_request& request =
                        layout.list_image_requests_[index];
                    if (request.box_index != box_index) continue;
                    if (request.resource_index >= sources.items.size() ||
                        sources.items[request.resource_index].kind != ATHENA_SOURCE_KIND_RESOURCE)
                        return ATHENA_STATUS_UNSUPPORTED_FORMAT;
                    status = append_command(box_index, request.resource_index, 0xFFFFFFFFu,
                        request.x, request.y, 1.0f, 1.0f, ATHENA_PAINT_IMAGE);
                    if (status != ATHENA_STATUS_SUCCESS) return status;
                }
                while ((next_text < layout.texts_.size()) &&
                    ((box_index + 1u == layout.boxes_.size()) ||
                     (layout.texts_[next_text].node_index <
                      layout.boxes_[box_index + 1u].node_index)))
                {
                    status = append_text(semantic, layout, next_text++);
                    if (status != ATHENA_STATUS_SUCCESS)
                    {
                        return status;
                    }
                }
            }
            return make_batches();
        }

        athena_status_t attach(section_storage& sections, layout_builder& layout)
            ATHENA_NOEXCEPT
        {
            athena_status_t status = layout.add_records(sections,
                ATHENA_PACKAGE_SECTION_PAINT, commands_.data(),
                (uint16_t)sizeof(athena_paint_command_t), commands_.size(), 4u);
            if (status == ATHENA_STATUS_SUCCESS)
            {
                status = layout.add_records(sections,
                    ATHENA_PACKAGE_SECTION_PAINT_BATCHES, batches_.data(),
                    (uint16_t)sizeof(athena_paint_batch_t), batches_.size(), 4u);
            }
            if (status == ATHENA_STATUS_SUCCESS)
            {
                status = layout.add_records(sections,
                    ATHENA_PACKAGE_SECTION_PAINT_CLIPS, clips_.data(),
                    (uint16_t)sizeof(athena_paint_clip_t), clips_.size(), 4u);
            }
            return status;
        }
    };

    class zoom_builder
    {
        athena::vector<athena_zoom_variant_t> variants_;
        athena::vector<athena_package_section_t> directories_;
        athena::vector<athena_layout_box_t> boxes_;
        athena::vector<athena_layout_text_t> texts_;
        athena::vector<athena_layout_glyph_t> glyphs_;
        athena::vector<athena_layout_profile_t> profiles_;
        athena::vector<athena_paint_command_t> commands_;
        athena::vector<athena_paint_batch_t> batches_;
        athena::vector<athena_paint_clip_t> clips_;
        bool ready_;

        template <typename T>
        athena_status_t append_records(const athena::vector<T>& source,
            athena::vector<T>& destination, uint16_t id, uint32_t offset,
            athena_package_section_t& record) ATHENA_NOEXCEPT
        {
            if ((source.size() != 0u) &&
                (destination.size() > 65535u - source.size()))
            {
                return ATHENA_STATUS_OUT_OF_MEMORY;
            }
            memset(&record, 0, sizeof(record));
            record.id = id;
            record.version = (uint16_t)ATHENA_ZOOM_VARIANT_VERSION;
            record.stride = (uint16_t)sizeof(T);
            record.offset = offset;
            record.size = (uint32_t)sizeof(T) * source.size();
            record.count = source.size();
            record.chunk_count = source.size() != 0u ? 1u : 0u;
            record.alignment = 4u;
            for (uint16_t index = 0u; index < source.size(); ++index)
            {
                const athena_status_t status = destination.push_back(source[index]);
                if (status != ATHENA_STATUS_SUCCESS) return status;
            }
            return ATHENA_STATUS_SUCCESS;
        }

        athena_status_t add(section_storage& sections, uint16_t id,
            const void* data, uint16_t stride, uint16_t count) ATHENA_NOEXCEPT
        {
            const uint32_t bytes = (uint32_t)stride * count;
            athena_status_t status = sections.add(id, 0u, stride, bytes, count,
                count != 0u ? 1u : 0u, 4u);
            if ((status == ATHENA_STATUS_SUCCESS) && (bytes != 0u))
            {
                const uint16_t index = sections.find(id);
                status = sections.assign(index, bytes, 4u);
                if (status == ATHENA_STATUS_SUCCESS)
                {
                    memcpy(const_cast<void*>(sections.items[index].data), data, bytes);
                }
            }
            return status;
        }

    public:
        explicit zoom_builder(athena::memory_resource& memory) ATHENA_NOEXCEPT
            : variants_(memory), directories_(memory), boxes_(memory), texts_(memory),
              glyphs_(memory), profiles_(memory), commands_(memory), batches_(memory),
              clips_(memory), ready_(false)
        {
            ready_ = variants_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                directories_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                boxes_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                texts_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                glyphs_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                profiles_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                commands_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                batches_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                clips_.enable_growth(1u) == ATHENA_STATUS_SUCCESS &&
                variants_.reserve(18u) == ATHENA_STATUS_SUCCESS &&
                directories_.reserve(126u) == ATHENA_STATUS_SUCCESS &&
                boxes_.reserve(256u) == ATHENA_STATUS_SUCCESS &&
                texts_.reserve(256u) == ATHENA_STATUS_SUCCESS &&
                glyphs_.reserve(1024u) == ATHENA_STATUS_SUCCESS &&
                profiles_.reserve(18u) == ATHENA_STATUS_SUCCESS &&
                commands_.reserve(256u) == ATHENA_STATUS_SUCCESS &&
                batches_.reserve(64u) == ATHENA_STATUS_SUCCESS &&
                clips_.reserve(64u) == ATHENA_STATUS_SUCCESS;
        }

        bool ready() const ATHENA_NOEXCEPT { return ready_; }
        uint16_t count() const ATHENA_NOEXCEPT { return variants_.size(); }

        athena_status_t append(const layout_builder& layout,
            const paint_builder& paint, uint16_t base_width, uint16_t base_height,
            uint16_t percent) ATHENA_NOEXCEPT
        {
            if (!ready_ || (variants_.size() == 18u))
            {
                return ATHENA_STATUS_OUT_OF_MEMORY;
            }
            athena_package_section_t records[7];
            athena_status_t status = append_records(layout.boxes_, boxes_,
                ATHENA_PACKAGE_SECTION_LAYOUT,
                (uint32_t)boxes_.size() * sizeof(athena_layout_box_t), records[0]);
            if (status == ATHENA_STATUS_SUCCESS) status = append_records(layout.texts_,
                texts_, ATHENA_PACKAGE_SECTION_LAYOUT_TEXT,
                (uint32_t)texts_.size() * sizeof(athena_layout_text_t), records[2]);
            if (status == ATHENA_STATUS_SUCCESS) status = append_records(layout.glyphs_,
                glyphs_, ATHENA_PACKAGE_SECTION_LAYOUT_GLYPHS,
                (uint32_t)glyphs_.size() * sizeof(athena_layout_glyph_t), records[3]);
            if (status == ATHENA_STATUS_SUCCESS)
            {
                memset(&records[4], 0, sizeof(records[4]));
                records[4].id = ATHENA_PACKAGE_SECTION_LAYOUT_PROFILE;
                records[4].version = (uint16_t)ATHENA_ZOOM_VARIANT_VERSION;
                records[4].stride = (uint16_t)sizeof(athena_layout_profile_t);
                records[4].offset = (uint32_t)profiles_.size() *
                    sizeof(athena_layout_profile_t);
                records[4].size = (uint32_t)sizeof(athena_layout_profile_t);
                records[4].count = 1u;
                records[4].chunk_count = 1u;
                records[4].alignment = 4u;
                status = profiles_.push_back(layout.profile_);
            }
            if (status == ATHENA_STATUS_SUCCESS) status = append_records(paint.commands_,
                commands_, ATHENA_PACKAGE_SECTION_PAINT,
                (uint32_t)commands_.size() * sizeof(athena_paint_command_t), records[1]);
            if (status == ATHENA_STATUS_SUCCESS) status = append_records(paint.batches_,
                batches_, ATHENA_PACKAGE_SECTION_PAINT_BATCHES,
                (uint32_t)batches_.size() * sizeof(athena_paint_batch_t), records[5]);
            if (status == ATHENA_STATUS_SUCCESS) status = append_records(paint.clips_,
                clips_, ATHENA_PACKAGE_SECTION_PAINT_CLIPS,
                (uint32_t)clips_.size() * sizeof(athena_paint_clip_t), records[6]);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            athena_zoom_variant_t variant;
            memset(&variant, 0, sizeof(variant));
            variant.base_viewport_width = base_width;
            variant.base_viewport_height = base_height;
            variant.percent = percent;
            variant.document_id = 0u;
            variant.directory_offset = (uint32_t)directories_.size() *
                sizeof(athena_package_section_t);
            variant.directory_size = 7u * sizeof(athena_package_section_t);
            status = variants_.push_back(variant);
            for (uint16_t index = 0u; (index < 7u) &&
                (status == ATHENA_STATUS_SUCCESS); ++index)
            {
                status = directories_.push_back(records[index]);
            }
            return status;
        }

        athena_status_t attach(section_storage& sections) ATHENA_NOEXCEPT
        {
            if (variants_.size() == 0u) return ATHENA_STATUS_SUCCESS;
            athena_status_t status = add(sections, ATHENA_PACKAGE_SECTION_ZOOM_VARIANTS,
                variants_.data(), (uint16_t)sizeof(athena_zoom_variant_t), variants_.size());
            if (status == ATHENA_STATUS_SUCCESS) status = add(sections,
                ATHENA_PACKAGE_SECTION_ZOOM_DIRECTORIES, directories_.data(),
                (uint16_t)sizeof(athena_package_section_t), directories_.size());
            if (status == ATHENA_STATUS_SUCCESS) status = add(sections,
                ATHENA_PACKAGE_SECTION_ZOOM_LAYOUT, boxes_.data(),
                (uint16_t)sizeof(athena_layout_box_t), boxes_.size());
            if (status == ATHENA_STATUS_SUCCESS) status = add(sections,
                ATHENA_PACKAGE_SECTION_ZOOM_TEXT, texts_.data(),
                (uint16_t)sizeof(athena_layout_text_t), texts_.size());
            if (status == ATHENA_STATUS_SUCCESS) status = add(sections,
                ATHENA_PACKAGE_SECTION_ZOOM_GLYPHS, glyphs_.data(),
                (uint16_t)sizeof(athena_layout_glyph_t), glyphs_.size());
            if (status == ATHENA_STATUS_SUCCESS) status = add(sections,
                ATHENA_PACKAGE_SECTION_ZOOM_PROFILE, profiles_.data(),
                (uint16_t)sizeof(athena_layout_profile_t), profiles_.size());
            if (status == ATHENA_STATUS_SUCCESS) status = add(sections,
                ATHENA_PACKAGE_SECTION_ZOOM_PAINT, commands_.data(),
                (uint16_t)sizeof(athena_paint_command_t), commands_.size());
            if (status == ATHENA_STATUS_SUCCESS) status = add(sections,
                ATHENA_PACKAGE_SECTION_ZOOM_BATCHES, batches_.data(),
                (uint16_t)sizeof(athena_paint_batch_t), batches_.size());
            if (status == ATHENA_STATUS_SUCCESS) status = add(sections,
                ATHENA_PACKAGE_SECTION_ZOOM_CLIPS, clips_.data(),
                (uint16_t)sizeof(athena_paint_clip_t), clips_.size());
            return status;
        }
    };

    struct layout_options
    {
        bool enabled;
        bool paint;
        uint16_t viewport_width;
        uint16_t viewport_height;
        uint16_t font_size;
        uint16_t zoom_count;
        uint16_t zoom_percent[18];
    };

    athena_status_t build_sections(source_collection& sources,
        document_collection& documents, resource_collection& resources,
        resource_sidecar& sidecar, section_storage& sections,
        semantic_builder& semantic, semantic_chunk_output& chunks,
        layout_builder& layout, paint_builder& paint, zoom_builder& zoom,
        athena_bake_config_t& config, const athena_feature_set_t& feature_extensions,
        bool debug_maps,
        bool runtime_sources, bool generate_semantic, uint32_t chunk_bytes,
        const layout_options& options) ATHENA_NOEXCEPT
    {
        if (!sections.ready())
        {
            return ATHENA_STATUS_OUT_OF_MEMORY;
        }
        const athena_status_t sidecar_status = sidecar.build(sources);
        if (sidecar_status != ATHENA_STATUS_SUCCESS)
        {
            return sidecar_status;
        }
        const uint16_t source_count = sources.items.size();
        const uint16_t document_count = documents.items.size();
        if (options.enabled && (document_count != 1u))
        {
            return ATHENA_STATUS_UNSUPPORTED_FEATURE;
        }
        uint32_t string_bytes = 0u;
        uint32_t source_bytes = 0u;
        bool has_source_data = false;
        for (uint16_t index = 0u; index < source_count; ++index)
        {
            const source_file& source = sources.items[index];
            if ((source.kind == ATHENA_SOURCE_KIND_RESOURCE) &&
                (source.byte_size == 58u) && (source.bytes != 0) &&
                (source.bytes[0] == (uint8_t)'B') && (source.bytes[1] == (uint8_t)'M'))
            {
                config.optional_features[
                    ATHENA_FEATURE_BMP / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.optional_features[
                        ATHENA_FEATURE_BMP / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_BMP %
                        ATHENA_FEATURE_BITS_PER_WORD)));
            }
            if (string_bytes > 0xFFFFFFFFu - ((uint32_t)source.path_size + 1u))
            {
                return ATHENA_STATUS_OUT_OF_MEMORY;
            }
            string_bytes += (uint32_t)source.path_size + 1u;
            if (source_is_embedded(source, debug_maps, runtime_sources))
            {
                if (source_bytes > 0xFFFFFFFFu - source.byte_size)
                {
                    return ATHENA_STATUS_OUT_OF_MEMORY;
                }
                source_bytes += source.byte_size;
                has_source_data = true;
            }
            if ((source.resource_mode == ATHENA_RESOURCE_MODE_EXTERNAL_BAKED) ||
                (source.resource_mode == ATHENA_RESOURCE_MODE_EXTERNAL_RUNTIME))
            {
                config.package_flags = (uint16_t)(config.package_flags &
                    (uint16_t)0xFFFEu);
                config.package_flags = (uint16_t)(config.package_flags |
                    ATHENA_PACKAGE_HAS_EXTERNAL_RESOURCES);
                if ((source.resource_mode == ATHENA_RESOURCE_MODE_EXTERNAL_RUNTIME) &&
                    (source.kind != ATHENA_SOURCE_KIND_RESOURCE))
                {
                    config.package_flags = (uint16_t)(config.package_flags |
                        ATHENA_PACKAGE_HAS_RUNTIME_SOURCES);
                }
            }
        }
        for (uint16_t index = 0u; index < resources.items.size(); ++index)
        {
            if ((resources.items[index].relation &
                ATHENA_RESOURCE_DEPENDENCY_PREFETCH) != 0u)
            {
                config.package_flags = (uint16_t)(config.package_flags |
                    ATHENA_PACKAGE_REQUIRES_PRELOAD);
                break;
            }
        }
        for (uint16_t index = 0u; index < document_count; ++index)
        {
            const document_entry& document = documents.items[index];
            bool shared = false;
            for (uint16_t source = 0u; source < source_count; ++source)
            {
                if (same_string(document.name, document.record.name_size,
                        sources.items[source].logical_path,
                        sources.items[source].path_size))
                {
                    shared = true;
                    break;
                }
            }
            if (!shared)
            {
                if (string_bytes > 0xFFFFFFFFu -
                    ((uint32_t)document.record.name_size + 1u))
                {
                    return ATHENA_STATUS_OUT_OF_MEMORY;
                }
                string_bytes += (uint32_t)document.record.name_size + 1u;
            }
        }
        if ((string_bytes > max_blob_bytes) || (source_bytes > max_blob_bytes))
        {
            return ATHENA_STATUS_OUT_OF_MEMORY;
        }
        uint16_t string_stride;
        uint16_t string_count;
        uint16_t string_chunks;
        uint16_t string_flags;
        uint32_t stored_strings;
        byte_layout(string_bytes, string_stride, stored_strings, string_count,
            string_chunks, string_flags);
        athena_status_t status = sections.add(
            ATHENA_PACKAGE_SECTION_RESOURCES, 0u,
            (uint16_t)sizeof(athena_resource_record_t),
            (uint32_t)sizeof(athena_resource_record_t) * source_count,
            source_count, 1u, 4u);
        if (status == ATHENA_STATUS_SUCCESS)
        {
            status = sections.add(ATHENA_PACKAGE_SECTION_SOURCE_MANIFEST, 0u,
                (uint16_t)sizeof(athena_source_record_t),
                (uint32_t)sizeof(athena_source_record_t) * source_count,
                source_count, 1u, 4u);
        }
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
        if (has_source_data)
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
        if (status == ATHENA_STATUS_SUCCESS)
        {
            status = sections.add(ATHENA_PACKAGE_SECTION_DOCUMENTS, 0u,
                (uint16_t)sizeof(athena_document_record_t),
                (uint32_t)sizeof(athena_document_record_t) * document_count,
                document_count, 1u, 4u);
        }
        if ((documents.references.size() != 0u) &&
            (status == ATHENA_STATUS_SUCCESS))
        {
            status = sections.add(ATHENA_PACKAGE_SECTION_DOCUMENT_REFERENCES, 0u,
                (uint16_t)sizeof(athena_document_reference_t),
                (uint32_t)sizeof(athena_document_reference_t) *
                    documents.references.size(),
                documents.references.size(), 1u, 4u);
        }
        if (status == ATHENA_STATUS_SUCCESS)
        {
            status = sections.add(ATHENA_PACKAGE_SECTION_DOCUMENT_SOURCES, 0u,
                (uint16_t)sizeof(athena_document_source_t),
                (uint32_t)sizeof(athena_document_source_t) *
                    documents.sources.size(),
                documents.sources.size(), 1u, 4u);
        }
        if ((resources.items.size() != 0u) &&
            (status == ATHENA_STATUS_SUCCESS))
        {
            status = sections.add(ATHENA_PACKAGE_SECTION_RESOURCE_DEPENDENCIES, 0u,
                (uint16_t)sizeof(athena_resource_dependency_t),
                (uint32_t)sizeof(athena_resource_dependency_t) *
                    resources.items.size(),
                resources.items.size(), 1u, 4u);
        }
        if (status == ATHENA_STATUS_SUCCESS)
        {
            status = sections.add(ATHENA_PACKAGE_SECTION_RESOURCE_LOOKUP, 0u,
                (uint16_t)sizeof(athena_resource_lookup_t),
                (uint32_t)sizeof(athena_resource_lookup_t) * source_count,
                source_count, 1u, 4u);
        }
        if (status != ATHENA_STATUS_SUCCESS)
        {
            return status;
        }
        const uint16_t manifest_index =
            sections.find(ATHENA_PACKAGE_SECTION_SOURCE_MANIFEST);
        const uint16_t strings_index =
            sections.find(ATHENA_PACKAGE_SECTION_SOURCE_STRINGS);
        if ((status = sections.assign(manifest_index,
                 (uint32_t)sizeof(athena_source_record_t) * source_count, 4u)) !=
                ATHENA_STATUS_SUCCESS ||
            (status = sections.assign(strings_index, stored_strings, 1u)) !=
                ATHENA_STATUS_SUCCESS)
        {
            return status;
        }
        athena_source_record_t* manifest = static_cast<athena_source_record_t*>(
            const_cast<void*>(sections.items[manifest_index].data));
        char* strings = static_cast<char*>(
            const_cast<void*>(sections.items[strings_index].data));
        uint8_t* source_data = 0;
        athena_source_map_t* maps = 0;
        if (has_source_data)
        {
            const uint16_t index = sections.find(ATHENA_PACKAGE_SECTION_SOURCES);
            status = sections.assign(index, stored_sources, 1u);
            if (status != ATHENA_STATUS_SUCCESS)
            {
                return status;
            }
            source_data = static_cast<uint8_t*>(
                const_cast<void*>(sections.items[index].data));
        }
        if (debug_maps)
        {
            const uint16_t index = sections.find(ATHENA_PACKAGE_SECTION_SOURCE_MAPS);
            status = sections.assign(index,
                (uint32_t)sizeof(athena_source_map_t) * source_count, 4u);
            if (status != ATHENA_STATUS_SUCCESS)
            {
                return status;
            }
            maps = static_cast<athena_source_map_t*>(
                const_cast<void*>(sections.items[index].data));
        }
        const uint16_t document_index =
            sections.find(ATHENA_PACKAGE_SECTION_DOCUMENTS);
        const uint16_t mapping_index =
            sections.find(ATHENA_PACKAGE_SECTION_DOCUMENT_SOURCES);
        status = sections.assign(document_index,
            (uint32_t)sizeof(athena_document_record_t) * document_count, 4u);
        if (status == ATHENA_STATUS_SUCCESS)
        {
            status = sections.assign(mapping_index,
                (uint32_t)sizeof(athena_document_source_t) *
                    documents.sources.size(), 4u);
        }
        if (status != ATHENA_STATUS_SUCCESS)
        {
            return status;
        }
        athena_document_record_t* output_documents =
            static_cast<athena_document_record_t*>(
                const_cast<void*>(sections.items[document_index].data));
        athena_document_source_t* output_mappings =
            static_cast<athena_document_source_t*>(
                const_cast<void*>(sections.items[mapping_index].data));
        memcpy(output_mappings, documents.sources.data(),
            (uint32_t)sizeof(athena_document_source_t) * documents.sources.size());
        athena_document_reference_t* output_references = 0;
        if (documents.references.size() != 0u)
        {
            const uint16_t index =
                sections.find(ATHENA_PACKAGE_SECTION_DOCUMENT_REFERENCES);
            status = sections.assign(index,
                (uint32_t)sizeof(athena_document_reference_t) *
                    documents.references.size(), 4u);
            if (status != ATHENA_STATUS_SUCCESS)
            {
                return status;
            }
            output_references = static_cast<athena_document_reference_t*>(
                const_cast<void*>(sections.items[index].data));
            for (uint16_t reference_index = 0u;
                 reference_index < documents.references.size(); ++reference_index)
            {
                output_references[reference_index] =
                    documents.references[reference_index].record;
            }
        }

        const uint16_t resource_index =
            sections.find(ATHENA_PACKAGE_SECTION_RESOURCES);
        const uint16_t lookup_index =
            sections.find(ATHENA_PACKAGE_SECTION_RESOURCE_LOOKUP);
        status = sections.assign(resource_index,
            (uint32_t)sizeof(athena_resource_record_t) * source_count, 4u);
        if (status == ATHENA_STATUS_SUCCESS)
        {
            status = sections.assign(lookup_index,
                (uint32_t)sizeof(athena_resource_lookup_t) * source_count, 4u);
        }
        if (status != ATHENA_STATUS_SUCCESS)
        {
            return status;
        }
        athena_resource_record_t* output_resources =
            static_cast<athena_resource_record_t*>(
                const_cast<void*>(sections.items[resource_index].data));
        athena_resource_lookup_t* output_lookup =
            static_cast<athena_resource_lookup_t*>(
                const_cast<void*>(sections.items[lookup_index].data));
        if (resources.items.size() != 0u)
        {
            const uint16_t index =
                sections.find(ATHENA_PACKAGE_SECTION_RESOURCE_DEPENDENCIES);
            status = sections.assign(index,
                (uint32_t)sizeof(athena_resource_dependency_t) *
                    resources.items.size(), 4u);
            if (status != ATHENA_STATUS_SUCCESS)
            {
                return status;
            }
            memcpy(const_cast<void*>(sections.items[index].data),
                resources.items.data(),
                (uint32_t)sizeof(athena_resource_dependency_t) *
                    resources.items.size());
        }

        uint16_t source_usage[max_sources] = {};
        for (uint16_t index = 0u; index < documents.sources.size(); ++index)
        {
            ++source_usage[documents.sources[index].source_index];
        }
        for (uint16_t index = 0u; index < document_count; ++index)
        {
            document_entry& document = documents.items[index];
            const uint16_t begin = document.record.first_source_index;
            const uint16_t end = begin + document.record.source_count;
            for (uint16_t mapping = begin; mapping < end; ++mapping)
            {
                const athena_document_source_t& source = documents.sources[mapping];
                if (source_usage[source.source_index] <= 1u)
                {
                    continue;
                }
                if (source.kind == ATHENA_SOURCE_KIND_RESOURCE)
                {
                    document.record.flags = (uint16_t)(document.record.flags |
                        ATHENA_DOCUMENT_FLAG_SHARED_RESOURCES);
                }
                else if ((source.kind == ATHENA_SOURCE_KIND_CSS) ||
                         (source.kind == ATHENA_SOURCE_KIND_RCSS))
                {
                    document.record.flags = (uint16_t)(document.record.flags |
                        ATHENA_DOCUMENT_FLAG_SHARED_STYLES);
                }
            }
            output_documents[index] = document.record;
            output_documents[index].name_offset =
                document_name_offset(sources, documents, index);
        }

        uint32_t string_cursor = 0u;
        uint32_t source_cursor = 0u;
        for (uint16_t index = 0u; index < source_count; ++index)
        {
            const source_file& source = sources.items[index];
            const bool embedded = source_is_embedded(source, debug_maps,
                runtime_sources);
            athena_source_record_t& record = manifest[index];
            record.content_id = source.content_id;
            record.path_offset = string_cursor;
            record.source_offset = embedded ? source_cursor : 0u;
            record.source_size = source.byte_size;
            record.path_size = source.path_size;
            record.kind = (uint8_t)source.kind;
            record.flags = embedded ? (uint8_t)ATHENA_SOURCE_FLAG_EMBEDDED : (uint8_t)0u;
            if (runtime_sources)
            {
                record.flags = (uint8_t)(record.flags | ATHENA_SOURCE_FLAG_RUNTIME);
            }
            if (source_usage[index] > 1u)
            {
                record.flags = (uint8_t)(record.flags | ATHENA_SOURCE_FLAG_SHARED);
            }
            if (source.resource_mode == ATHENA_RESOURCE_MODE_EXTERNAL_BAKED)
            {
                record.flags = (uint8_t)(record.flags |
                    ATHENA_SOURCE_FLAG_EXTERNAL_BAKED);
            }
            else if (source.resource_mode == ATHENA_RESOURCE_MODE_EXTERNAL_RUNTIME)
            {
                record.flags = (uint8_t)(record.flags |
                    ATHENA_SOURCE_FLAG_EXTERNAL_RUNTIME);
            }
            athena_resource_record_t& resource = output_resources[index];
            resource.content_id = source.content_id;
            resource.data_offset = embedded ? source_cursor : source.baked_offset;
            resource.data_size = source.byte_size;
            resource.path_size = source.path_size;
            resource.source_index = index;
            resource.resource_index = index;
            resource.mode = source.resource_mode;
            resource.target_section_id = embedded ?
                (uint16_t)ATHENA_PACKAGE_SECTION_SOURCES : (uint16_t)0u;
            resource.flags = source_usage[index] > 1u ?
                (uint16_t)ATHENA_RESOURCE_FLAG_SHARED : (uint16_t)0u;
            resource.first_dependency_index = resources.items.size();
            resource.dependency_count = 0u;
            for (uint16_t dependency = 0u; dependency < resources.items.size();
                 ++dependency)
            {
                if (resources.items[dependency].source_resource_index == index)
                {
                    if (resource.dependency_count == 0u)
                    {
                        resource.first_dependency_index = dependency;
                    }
                    ++resource.dependency_count;
                    if ((resources.items[dependency].relation &
                        ATHENA_RESOURCE_DEPENDENCY_PREFETCH) != 0u)
                    {
                        resource.flags = (uint16_t)(resource.flags |
                            ATHENA_RESOURCE_FLAG_PREFETCH);
                    }
                }
            }
            output_lookup[index].resource_index = index;
            output_lookup[index].record_index = index;
            memcpy(strings + string_cursor, source.logical_path,
                (uint32_t)source.path_size + 1u);
            if (embedded && (source.byte_size != 0u))
            {
                memcpy(source_data + source_cursor, source.bytes,
                    source.byte_size);
            }
            if (debug_maps)
            {
                athena_source_map_t& map = maps[index];
                map.content_id = source.content_id;
                map.target_offset = embedded ? source_cursor : source.baked_offset;
                map.source_offset = 0u;
                map.line = 1u;
                map.column = 1u;
                map.target_section_id = embedded ?
                    (uint16_t)ATHENA_PACKAGE_SECTION_SOURCES : (uint16_t)0u;
                map.source_index = index;
            }
            string_cursor += (uint32_t)source.path_size + 1u;
            if (embedded)
            {
                source_cursor += source.byte_size;
            }
        }
        for (uint16_t index = 1u; index < source_count; ++index)
        {
            const athena_resource_lookup_t value = output_lookup[index];
            uint16_t position = index;
            while (position != 0u)
            {
                const athena_resource_record_t& previous =
                    output_resources[output_lookup[position - 1u].record_index];
                const athena_resource_record_t& current =
                    output_resources[value.record_index];
                if ((previous.content_id < current.content_id) ||
                    ((previous.content_id == current.content_id) &&
                     (previous.resource_index <= current.resource_index)))
                {
                    break;
                }
                output_lookup[position] = output_lookup[position - 1u];
                --position;
            }
            output_lookup[position] = value;
        }
        for (uint16_t index = 0u; index < document_count; ++index)
        {
            const document_entry& document = documents.items[index];
            const uint32_t offset = output_documents[index].name_offset;
            if (offset == string_cursor)
            {
                memcpy(strings + string_cursor, document.name,
                    (uint32_t)document.record.name_size + 1u);
                string_cursor += (uint32_t)document.record.name_size + 1u;
            }
        }
        if (generate_semantic)
        {
            config.required_features[
                ATHENA_FEATURE_SEMANTIC / ATHENA_FEATURE_BITS_PER_WORD] =
                (uint16_t)(config.required_features[
                    ATHENA_FEATURE_SEMANTIC / ATHENA_FEATURE_BITS_PER_WORD] |
                (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_SEMANTIC %
                    ATHENA_FEATURE_BITS_PER_WORD)));
            if (chunk_bytes != 0u)
            {
                config.required_features[
                    ATHENA_FEATURE_SEMANTIC_STREAM / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.required_features[
                        ATHENA_FEATURE_SEMANTIC_STREAM / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_SEMANTIC_STREAM %
                        ATHENA_FEATURE_BITS_PER_WORD)));
                config.required_features[
                    ATHENA_FEATURE_CPU_STREAMING / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.required_features[
                        ATHENA_FEATURE_CPU_STREAMING / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_CPU_STREAMING %
                        ATHENA_FEATURE_BITS_PER_WORD)));
                config.package_flags = (uint16_t)((config.package_flags &
                    (uint16_t)~ATHENA_PACKAGE_SELF_CONTAINED) |
                    ATHENA_PACKAGE_HAS_EXTERNAL_RESOURCES);
            }
            semantic.set_html_profile(config.html_profile);
            if (config.html_profile == ATHENA_HTML_PROFILE_HTML_1_0)
            {
                config.optional_features[
                    ATHENA_FEATURE_HTML_1_0 / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.optional_features[
                        ATHENA_FEATURE_HTML_1_0 / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_HTML_1_0 %
                        ATHENA_FEATURE_BITS_PER_WORD)));
            }
            if (config.html_profile == ATHENA_HTML_PROFILE_HTML_2_0)
            {
                config.optional_features[
                    ATHENA_FEATURE_HTML_2_0 / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.optional_features[
                        ATHENA_FEATURE_HTML_2_0 / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_HTML_2_0 %
                        ATHENA_FEATURE_BITS_PER_WORD)));
            }
            if (config.html_profile == ATHENA_HTML_PROFILE_HTML_3_2)
            {
                config.optional_features[
                    ATHENA_FEATURE_HTML_3_2 / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.optional_features[
                        ATHENA_FEATURE_HTML_3_2 / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_HTML_3_2 %
                        ATHENA_FEATURE_BITS_PER_WORD)));
            }
            if (config.html_profile == ATHENA_HTML_PROFILE_HTML_4_01)
            {
                config.optional_features[
                    ATHENA_FEATURE_HTML_4_01 / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.optional_features[
                        ATHENA_FEATURE_HTML_4_01 / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_HTML_4_01 %
                        ATHENA_FEATURE_BITS_PER_WORD)));
            }
            if (config.html_profile == ATHENA_HTML_PROFILE_XHTML_1_0 ||
                config.html_profile == ATHENA_HTML_PROFILE_XHTML_1_1)
            {
#if !ATHENA_XHTML_ENABLED
                return ATHENA_STATUS_NOT_COMPILED;
#else
                config.optional_features[
                    ATHENA_FEATURE_XHTML / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.optional_features[
                        ATHENA_FEATURE_XHTML / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_XHTML %
                        ATHENA_FEATURE_BITS_PER_WORD)));
#endif
            }
            if (config.html_profile == ATHENA_HTML_PROFILE_HTML_5_0)
            {
#if !ATHENA_HTML50_ENABLED
                return ATHENA_STATUS_NOT_COMPILED;
#else
                config.optional_features[
                    ATHENA_FEATURE_HTML_5_0 / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.optional_features[
                        ATHENA_FEATURE_HTML_5_0 / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_HTML_5_0 %
                        ATHENA_FEATURE_BITS_PER_WORD)));
#endif
            }
            if (config.html_profile == ATHENA_HTML_PROFILE_HTML_5_1)
            {
#if !ATHENA_HTML51_ENABLED
                return ATHENA_STATUS_NOT_COMPILED;
#else
                config.optional_features[
                    ATHENA_FEATURE_HTML_5_0 / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.optional_features[
                        ATHENA_FEATURE_HTML_5_0 / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_HTML_5_0 %
                        ATHENA_FEATURE_BITS_PER_WORD)));
                config.optional_features[
                    ATHENA_FEATURE_HTML_5_1 / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.optional_features[
                        ATHENA_FEATURE_HTML_5_1 / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_HTML_5_1 %
                        ATHENA_FEATURE_BITS_PER_WORD)));
#endif
            }
            if (config.html_profile == ATHENA_HTML_PROFILE_HTML_5_2)
            {
#if !ATHENA_HTML52_ENABLED
                return ATHENA_STATUS_NOT_COMPILED;
#else
                config.optional_features[
                    ATHENA_FEATURE_HTML_5_0 / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.optional_features[
                        ATHENA_FEATURE_HTML_5_0 / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_HTML_5_0 %
                        ATHENA_FEATURE_BITS_PER_WORD)));
                config.optional_features[
                    ATHENA_FEATURE_HTML_5_1 / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.optional_features[
                        ATHENA_FEATURE_HTML_5_1 / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_HTML_5_1 %
                        ATHENA_FEATURE_BITS_PER_WORD)));
                config.optional_features[
                    ATHENA_FEATURE_HTML_5_2 / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.optional_features[
                        ATHENA_FEATURE_HTML_5_2 / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_HTML_5_2 %
                        ATHENA_FEATURE_BITS_PER_WORD)));
#endif
            }
            const athena_status_t semantic_status = semantic.build(sources, documents,
                sections, chunk_bytes != 0u ? &chunks : 0, chunk_bytes);
            if (semantic_status != ATHENA_STATUS_SUCCESS)
            {
                return semantic_status;
            }
        }
        if (options.enabled)
        {
            config.required_features[
                ATHENA_FEATURE_LAYOUT / ATHENA_FEATURE_BITS_PER_WORD] =
                (uint16_t)(config.required_features[
                    ATHENA_FEATURE_LAYOUT / ATHENA_FEATURE_BITS_PER_WORD] |
                (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_LAYOUT %
                    ATHENA_FEATURE_BITS_PER_WORD)));
            config.environment_profile = (uint16_t)ATHENA_LAYOUT_PROFILE_BASIC;
            const uint8_t css1_font = (uint8_t)(config.css_profile == ATHENA_CSS_PROFILE_LEVEL_1 &&
                semantic.css1_font_document());
            if (css1_font != 0u)
            {
                config.optional_features[ATHENA_FEATURE_CSS_1_FONT / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.optional_features[
                        ATHENA_FEATURE_CSS_1_FONT / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_CSS_1_FONT %
                        ATHENA_FEATURE_BITS_PER_WORD)));
            }
            const uint8_t css1_color = (uint8_t)(config.css_profile == ATHENA_CSS_PROFILE_LEVEL_1 &&
                (config.optional_features[ATHENA_FEATURE_CSS_1_COLOR /
                    ATHENA_FEATURE_BITS_PER_WORD] & (uint16_t)(1u <<
                    (ATHENA_FEATURE_CSS_1_COLOR % ATHENA_FEATURE_BITS_PER_WORD))) != 0u &&
                semantic.css1_color_document());
            if (css1_color != 0u)
            {
                config.optional_features[ATHENA_FEATURE_CSS_1_COLOR / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.optional_features[
                        ATHENA_FEATURE_CSS_1_COLOR / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_CSS_1_COLOR %
                        ATHENA_FEATURE_BITS_PER_WORD)));
            }
            const uint8_t css1_background = (uint8_t)(config.css_profile == ATHENA_CSS_PROFILE_LEVEL_1 &&
                (config.optional_features[ATHENA_FEATURE_CSS_1_BACKGROUND /
                    ATHENA_FEATURE_BITS_PER_WORD] & (uint16_t)(1u <<
                    (ATHENA_FEATURE_CSS_1_BACKGROUND % ATHENA_FEATURE_BITS_PER_WORD))) != 0u &&
                semantic.css1_background_document());
            if (css1_background != 0u)
            {
                config.optional_features[ATHENA_FEATURE_CSS_1_BACKGROUND /
                    ATHENA_FEATURE_BITS_PER_WORD] = (uint16_t)(config.optional_features[
                        ATHENA_FEATURE_CSS_1_BACKGROUND / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_CSS_1_BACKGROUND %
                        ATHENA_FEATURE_BITS_PER_WORD)));
            }
            const uint8_t css1_spacing = (uint8_t)(config.css_profile == ATHENA_CSS_PROFILE_LEVEL_1 &&
                (config.optional_features[ATHENA_FEATURE_CSS_1_SPACING /
                    ATHENA_FEATURE_BITS_PER_WORD] & (uint16_t)(1u <<
                    (ATHENA_FEATURE_CSS_1_SPACING % ATHENA_FEATURE_BITS_PER_WORD))) != 0u &&
                semantic.css1_spacing_document());
            if (css1_spacing != 0u)
            {
                config.optional_features[ATHENA_FEATURE_CSS_1_SPACING / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.optional_features[
                        ATHENA_FEATURE_CSS_1_SPACING / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_CSS_1_SPACING %
                        ATHENA_FEATURE_BITS_PER_WORD)));
            }
            const uint8_t css1_decoration = (uint8_t)(config.css_profile == ATHENA_CSS_PROFILE_LEVEL_1 &&
                (config.optional_features[ATHENA_FEATURE_CSS_1_DECORATION /
                    ATHENA_FEATURE_BITS_PER_WORD] & (uint16_t)(1u <<
                    (ATHENA_FEATURE_CSS_1_DECORATION % ATHENA_FEATURE_BITS_PER_WORD))) != 0u &&
                semantic.css1_decoration_document());
            if (css1_decoration != 0u)
            {
                config.optional_features[ATHENA_FEATURE_CSS_1_DECORATION / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.optional_features[
                        ATHENA_FEATURE_CSS_1_DECORATION / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_CSS_1_DECORATION %
                        ATHENA_FEATURE_BITS_PER_WORD)));
            }
            const uint8_t css1_transform = (uint8_t)(config.css_profile == ATHENA_CSS_PROFILE_LEVEL_1 &&
                (config.optional_features[ATHENA_FEATURE_CSS_1_TRANSFORM /
                    ATHENA_FEATURE_BITS_PER_WORD] & (uint16_t)(1u <<
                    (ATHENA_FEATURE_CSS_1_TRANSFORM % ATHENA_FEATURE_BITS_PER_WORD))) != 0u &&
                semantic.css1_transform_document());
            if (css1_transform != 0u)
            {
                config.optional_features[ATHENA_FEATURE_CSS_1_TRANSFORM / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.optional_features[
                        ATHENA_FEATURE_CSS_1_TRANSFORM / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_CSS_1_TRANSFORM %
                        ATHENA_FEATURE_BITS_PER_WORD)));
            }
            const uint8_t css1_align = (uint8_t)(config.css_profile == ATHENA_CSS_PROFILE_LEVEL_1 &&
                (config.optional_features[ATHENA_FEATURE_CSS_1_ALIGN /
                    ATHENA_FEATURE_BITS_PER_WORD] & (uint16_t)(1u <<
                    (ATHENA_FEATURE_CSS_1_ALIGN % ATHENA_FEATURE_BITS_PER_WORD))) != 0u &&
                semantic.css1_align_document());
            if (css1_align != 0u)
            {
                config.optional_features[ATHENA_FEATURE_CSS_1_ALIGN / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.optional_features[
                        ATHENA_FEATURE_CSS_1_ALIGN / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_CSS_1_ALIGN %
                        ATHENA_FEATURE_BITS_PER_WORD)));
            }
            const uint8_t css1_indent = (uint8_t)(config.css_profile == ATHENA_CSS_PROFILE_LEVEL_1 &&
                (config.optional_features[ATHENA_FEATURE_CSS_1_INDENT /
                    ATHENA_FEATURE_BITS_PER_WORD] & (uint16_t)(1u <<
                    (ATHENA_FEATURE_CSS_1_INDENT % ATHENA_FEATURE_BITS_PER_WORD))) != 0u &&
                semantic.css1_indent_document());
            if (css1_indent != 0u)
            {
                config.optional_features[ATHENA_FEATURE_CSS_1_INDENT / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.optional_features[
                        ATHENA_FEATURE_CSS_1_INDENT / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_CSS_1_INDENT %
                        ATHENA_FEATURE_BITS_PER_WORD)));
            }
            const uint8_t css1_vertical_align = (uint8_t)(config.css_profile == ATHENA_CSS_PROFILE_LEVEL_1 &&
                (config.optional_features[ATHENA_FEATURE_CSS_1_VERTICAL_ALIGN /
                    ATHENA_FEATURE_BITS_PER_WORD] & (uint16_t)(1u <<
                    (ATHENA_FEATURE_CSS_1_VERTICAL_ALIGN % ATHENA_FEATURE_BITS_PER_WORD))) != 0u &&
                semantic.css1_vertical_align_document());
            if (css1_vertical_align != 0u)
            {
                config.optional_features[ATHENA_FEATURE_CSS_1_VERTICAL_ALIGN / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.optional_features[
                        ATHENA_FEATURE_CSS_1_VERTICAL_ALIGN / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_CSS_1_VERTICAL_ALIGN %
                        ATHENA_FEATURE_BITS_PER_WORD)));
            }
            const uint8_t css1_margin = (uint8_t)(config.css_profile == ATHENA_CSS_PROFILE_LEVEL_1 &&
                (config.optional_features[ATHENA_FEATURE_CSS_1_MARGIN /
                    ATHENA_FEATURE_BITS_PER_WORD] & (uint16_t)(1u <<
                    (ATHENA_FEATURE_CSS_1_MARGIN % ATHENA_FEATURE_BITS_PER_WORD))) != 0u &&
                semantic.css1_margin_document());
            if (css1_margin != 0u)
            {
                config.optional_features[ATHENA_FEATURE_CSS_1_MARGIN / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.optional_features[
                        ATHENA_FEATURE_CSS_1_MARGIN / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_CSS_1_MARGIN %
                        ATHENA_FEATURE_BITS_PER_WORD)));
            }
            const uint8_t css1_padding = (uint8_t)(config.css_profile == ATHENA_CSS_PROFILE_LEVEL_1 &&
                (config.optional_features[ATHENA_FEATURE_CSS_1_PADDING /
                    ATHENA_FEATURE_BITS_PER_WORD] & (uint16_t)(1u <<
                    (ATHENA_FEATURE_CSS_1_PADDING % ATHENA_FEATURE_BITS_PER_WORD))) != 0u &&
                semantic.css1_padding_document());
            if (css1_padding != 0u)
            {
                config.optional_features[ATHENA_FEATURE_CSS_1_PADDING / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.optional_features[
                        ATHENA_FEATURE_CSS_1_PADDING / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_CSS_1_PADDING %
                        ATHENA_FEATURE_BITS_PER_WORD)));
            }
            const uint8_t css1_border = (uint8_t)(config.css_profile == ATHENA_CSS_PROFILE_LEVEL_1 &&
                ((config.optional_features[ATHENA_FEATURE_CSS_1_BORDER_WIDTH /
                    ATHENA_FEATURE_BITS_PER_WORD] & (uint16_t)(1u <<
                    (ATHENA_FEATURE_CSS_1_BORDER_WIDTH % ATHENA_FEATURE_BITS_PER_WORD))) != 0u ||
                athena_feature_set_contains_extension(&feature_extensions,
                    ATHENA_FEATURE_CSS_1_BORDER_STYLE) != 0u) && semantic.css1_border_document());
            if (css1_border != 0u)
            {
                config.optional_features[ATHENA_FEATURE_CSS_1_BORDER_WIDTH / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.optional_features[
                        ATHENA_FEATURE_CSS_1_BORDER_WIDTH / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_CSS_1_BORDER_WIDTH %
                        ATHENA_FEATURE_BITS_PER_WORD)));
            }
            const uint8_t css1_border_color = (uint8_t)(config.css_profile == ATHENA_CSS_PROFILE_LEVEL_1 &&
                (config.optional_features[ATHENA_FEATURE_CSS_1_BORDER_COLOR /
                    ATHENA_FEATURE_BITS_PER_WORD] & (uint16_t)(1u <<
                    (ATHENA_FEATURE_CSS_1_BORDER_COLOR % ATHENA_FEATURE_BITS_PER_WORD))) != 0u &&
                semantic.css1_border_color_document());
            if (css1_border_color != 0u)
            {
                config.optional_features[ATHENA_FEATURE_CSS_1_BORDER_COLOR / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.optional_features[
                        ATHENA_FEATURE_CSS_1_BORDER_COLOR / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_CSS_1_BORDER_COLOR %
                        ATHENA_FEATURE_BITS_PER_WORD)));
            }
            layout.set_css1_font(css1_font);
            layout.set_css1_color(css1_color);
            layout.set_css1_background(css1_background);
            layout.set_css1_spacing(css1_spacing);
            layout.set_css1_decoration(css1_decoration);
            layout.set_css1_transform(css1_transform);
            layout.set_css1_align(css1_align);
            layout.set_css1_indent(css1_indent);
            layout.set_css1_vertical_align(css1_vertical_align);
            layout.set_css1_margin(css1_margin);
            layout.set_css1_padding(css1_padding);
            const uint8_t css1_border_style = (uint8_t)(css1_border != 0u &&
                athena_feature_set_contains_extension(&feature_extensions,
                    ATHENA_FEATURE_CSS_1_BORDER_STYLE) != 0u &&
                semantic.css1_border_style_document());
            const uint8_t css1_border_shorthand = (uint8_t)(css1_border != 0u &&
                css1_border_color != 0u && css1_border_style != 0u &&
                athena_feature_set_contains_extension(&feature_extensions,
                    ATHENA_FEATURE_CSS_1_BORDER_SHORTHAND) != 0u &&
                semantic.css1_border_shorthand_document());
            layout.set_css1_border(css1_border);
            layout.set_css1_border_color(css1_border_color);
            layout.set_css1_border_style(css1_border_style);
            const uint8_t css1_display = (uint8_t)(config.css_profile == ATHENA_CSS_PROFILE_LEVEL_1 &&
                athena_feature_set_contains_extension(&feature_extensions,
                    ATHENA_FEATURE_CSS_1_DISPLAY) != 0u && semantic.css1_display_document());
            layout.set_css1_border_shorthand(css1_border_shorthand);
            const uint8_t css1_float = (uint8_t)(config.css_profile == ATHENA_CSS_PROFILE_LEVEL_1 &&
                athena_feature_set_contains_extension(&feature_extensions,
                    ATHENA_FEATURE_CSS_1_FLOAT) != 0u && semantic.css1_float_document());
            layout.set_css1_display(css1_display);
            layout.set_css1_float(css1_float);
            const uint8_t css1_list_style = (uint8_t)(config.css_profile == ATHENA_CSS_PROFILE_LEVEL_1 &&
                athena_feature_set_contains_extension(&feature_extensions,
                    ATHENA_FEATURE_CSS_1_LIST_STYLE) != 0u && semantic.css1_list_style_document());
            layout.set_css1_list_style(css1_list_style);
            const uint8_t css1_box_size = (uint8_t)(config.css_profile == ATHENA_CSS_PROFILE_LEVEL_1 &&
                athena_feature_set_contains_extension(&feature_extensions,
                    ATHENA_FEATURE_CSS_1_BOX_SIZE) != 0u && semantic.css1_box_size_document());
            const uint8_t css1_white_space = (uint8_t)(config.css_profile == ATHENA_CSS_PROFILE_LEVEL_1 &&
                athena_feature_set_contains_extension(&feature_extensions,
                    ATHENA_FEATURE_CSS_1_WHITE_SPACE) != 0u && semantic.css1_white_space_document());
            layout.set_css1_box_size(css1_box_size);
            layout.set_css1_white_space(css1_white_space);
            const uint8_t css1_cascade = (uint8_t)(config.css_profile == ATHENA_CSS_PROFILE_LEVEL_1 &&
                athena_feature_set_contains_extension(&feature_extensions,
                    ATHENA_FEATURE_CSS_1_CASCADE) != 0u && semantic.css1_cascade_document());
            layout.set_css1_cascade(css1_cascade);
            layout.set_html50_controls((uint8_t)((config.optional_features[
                ATHENA_FEATURE_HTML_5_0_CONTROLS / ATHENA_FEATURE_BITS_PER_WORD] &
                (uint16_t)(1u << (ATHENA_FEATURE_HTML_5_0_CONTROLS % ATHENA_FEATURE_BITS_PER_WORD))) != 0u));
            const athena_status_t layout_status = layout.build(semantic, sources,
                options.viewport_width, options.viewport_height, options.font_size);
            if (layout_status != ATHENA_STATUS_SUCCESS)
            {
                return layout_status;
            }
            const athena_status_t attach_status = layout.attach(sections);
            if (attach_status != ATHENA_STATUS_SUCCESS)
            {
                return attach_status;
            }
            if (options.paint)
            {
                config.required_features[
                    ATHENA_FEATURE_PAINT / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.required_features[
                        ATHENA_FEATURE_PAINT / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_PAINT %
                        ATHENA_FEATURE_BITS_PER_WORD)));
                config.package_flags = (uint16_t)(config.package_flags |
                    ATHENA_PACKAGE_RENDER_READY_AFTER_RESOURCES);
                const athena_status_t paint_status = paint.build(sources, semantic,
                    layout);
                if (paint_status != ATHENA_STATUS_SUCCESS)
                {
                    return paint_status;
                }
                const athena_status_t paint_attach = paint.attach(sections, layout);
                if (paint_attach != ATHENA_STATUS_SUCCESS)
                {
                    return paint_attach;
                }
            }
            for (uint16_t index = 0u; index < options.zoom_count; ++index)
            {
                athena_zoom_config_t zoom_state = athena_zoom_create();
                uint16_t viewport_width = 0u;
                uint16_t viewport_height = 0u;
                status = athena_zoom_set_percent(&zoom_state, options.zoom_percent[index]);
                if (status == ATHENA_STATUS_SUCCESS)
                {
                    status = athena_zoom_effective_viewport(&zoom_state,
                        options.viewport_width, options.viewport_height,
                        &viewport_width, &viewport_height);
                }
                layout.reset();
                paint.reset();
                if (status == ATHENA_STATUS_SUCCESS)
                {
                    status = layout.build(semantic, sources, viewport_width, viewport_height,
                        options.font_size);
                }
                if ((status == ATHENA_STATUS_SUCCESS) && options.paint)
                {
                    status = paint.build(sources, semantic, layout);
                }
                if (status == ATHENA_STATUS_SUCCESS)
                {
                    status = zoom.append(layout, paint, options.viewport_width,
                        options.viewport_height, options.zoom_percent[index]);
                }
                if (status != ATHENA_STATUS_SUCCESS)
                {
                    return status;
                }
            }
            if (zoom.count() != 0u)
            {
                status = zoom.attach(sections);
                if (status != ATHENA_STATUS_SUCCESS) return status;
                config.optional_features[
                    ATHENA_FEATURE_ZOOM / ATHENA_FEATURE_BITS_PER_WORD] =
                    (uint16_t)(config.optional_features[
                        ATHENA_FEATURE_ZOOM / ATHENA_FEATURE_BITS_PER_WORD] |
                    (uint16_t)((uint16_t)1u << (ATHENA_FEATURE_ZOOM %
                        ATHENA_FEATURE_BITS_PER_WORD)));
            }
        }
        bool has_feature_extensions = false;
        for (uint16_t index = 0u; index < ATHENA_FEATURE_EXTENSION_WORD_COUNT; ++index)
            if (feature_extensions.words[index] != 0u) has_feature_extensions = true;
        if (has_feature_extensions)
        {
            athena_package_feature_extensions_t record;
            memset(&record, 0, sizeof(record));
            for (uint16_t index = 0u; index < ATHENA_FEATURE_EXTENSION_WORD_COUNT; ++index)
                record.optional_features[index] = feature_extensions.words[index];
            status = sections.add(ATHENA_PACKAGE_SECTION_FEATURE_EXTENSIONS, 0u,
                (uint16_t)sizeof(record), (uint32_t)sizeof(record), 1u, 1u, 2u);
            if (status == ATHENA_STATUS_SUCCESS) status = sections.assign(
                sections.find(ATHENA_PACKAGE_SECTION_FEATURE_EXTENSIONS),
                (uint32_t)sizeof(record), 2u);
            if (status != ATHENA_STATUS_SUCCESS) return status;
            memcpy(const_cast<void*>(sections.items[sections.find(
                ATHENA_PACKAGE_SECTION_FEATURE_EXTENSIONS)].data), &record, sizeof(record));
        }
        sections.sort();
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

    athena_status_t semantic_chunk_output::write(athena::memory_resource& memory,
        const char* path) const ATHENA_NOEXCEPT
    {
        const size_t path_size = strlen(path);
        if (path_size > 65527u) return ATHENA_STATUS_INVALID_ARGUMENT;
        char* temporary = static_cast<char*>(memory.allocate((uint32_t)path_size + 5u, 1u));
        if (temporary == 0) return ATHENA_STATUS_OUT_OF_MEMORY;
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
            const athena_chunk_file_header_t file_header = header();
            if (fwrite(&file_header, 1u, sizeof(file_header), file) != sizeof(file_header))
                status = ATHENA_STATUS_IO_ERROR;
            uint32_t skip = 16u;
            for (uint16_t index = 0u; (status == ATHENA_STATUS_SUCCESS) &&
                (index < bytes.chunk_count()); ++index)
            {
                const uint16_t chunk_size = bytes.chunk_size(index);
                const uint16_t offset = (uint16_t)(skip < chunk_size ? skip : chunk_size);
                const uint16_t size = (uint16_t)(chunk_size - offset);
                if ((size != 0u) && (fwrite(bytes.chunk_data(index) + offset,
                    1u, size, file) != size)) status = ATHENA_STATUS_IO_ERROR;
                skip -= offset;
            }
            if (fclose(file) != 0) status = ATHENA_STATUS_IO_ERROR;
        }
        if (status == ATHENA_STATUS_SUCCESS)
        {
#if defined(_WIN32)
            remove(path);
#endif
            if (rename(temporary, path) != 0) status = ATHENA_STATUS_IO_ERROR;
        }
        if (status != ATHENA_STATUS_SUCCESS) remove(temporary);
        free_block(memory, temporary, (uint32_t)path_size + 5u, 1u);
        return status;
    }

    athena_status_t write_resource_sidecar(athena::memory_resource& memory,
        const char* output_path, const resource_sidecar& sidecar) ATHENA_NOEXCEPT
    {
        const size_t path_size = strlen(output_path);
        if (path_size > 65516u)
        {
            return ATHENA_STATUS_INVALID_ARGUMENT;
        }
        char* path = static_cast<char*>(
            memory.allocate((uint32_t)path_size + 11u, 1u));
        if (path == 0)
        {
            return ATHENA_STATUS_OUT_OF_MEMORY;
        }
        memcpy(path, output_path, path_size);
        memcpy(path + path_size, ".resources", 11u);
        athena_status_t status = ATHENA_STATUS_SUCCESS;
        if (sidecar.size() != 0u)
        {
            status = write_file(memory, path, sidecar.data(), sidecar.size());
        }
        else
        {
            remove(path);
        }
        free_block(memory, path, (uint32_t)path_size + 11u, 1u);
        return status;
    }

    athena_status_t write_chunk_sidecar(athena::memory_resource& memory,
        const char* output_path, semantic_chunk_output* chunks) ATHENA_NOEXCEPT
    {
        const size_t path_size = strlen(output_path);
        if (path_size > 65527u)
        {
            return ATHENA_STATUS_INVALID_ARGUMENT;
        }
        char* path = static_cast<char*>(
            memory.allocate((uint32_t)path_size + 8u, 1u));
        if (path == 0)
        {
            return ATHENA_STATUS_OUT_OF_MEMORY;
        }
        memcpy(path, output_path, path_size);
        memcpy(path + path_size, ".chunks", 8u);
        athena_status_t status = ATHENA_STATUS_SUCCESS;
        if (chunks != 0)
        {
            status = chunks->write(memory, path);
        }
        else
        {
            remove(path);
        }
        free_block(memory, path, (uint32_t)path_size + 8u, 1u);
        return status;
    }

    athena_status_t chunk_byte_size(const char* text, uint32_t* output)
        ATHENA_NOEXCEPT
    {
        if ((text == 0) || (*text == '\0'))
        {
            return ATHENA_STATUS_INVALID_ARGUMENT;
        }
        uint32_t value = 0u;
        for (const char* cursor = text; *cursor != '\0'; ++cursor)
        {
            const uint8_t digit = (uint8_t)(*cursor - '0');
            if ((digit > 9u) || (value > (65535u - digit) / 10u))
            {
                return ATHENA_STATUS_INVALID_ARGUMENT;
            }
            value = value * 10u + digit;
        }
        if (value == 0u)
        {
            return ATHENA_STATUS_INVALID_ARGUMENT;
        }
        *output = value;
        return ATHENA_STATUS_SUCCESS;
    }

    athena_status_t layout_viewport_size(const char* text,
        uint16_t& width, uint16_t& height) ATHENA_NOEXCEPT
    {
        uint32_t values[2] = {0u, 0u};
        uint16_t part = 0u;
        if ((text == 0) || (*text == '\0'))
        {
            return ATHENA_STATUS_INVALID_ARGUMENT;
        }
        for (const char* cursor = text;; ++cursor)
        {
            if (((*cursor == 'x') || (*cursor == 'X')) && (part == 0u))
            {
                part = 1u;
                continue;
            }
            if (*cursor == '\0')
            {
                break;
            }
            const uint8_t digit = (uint8_t)(*cursor - '0');
            if ((digit > 9u) || (values[part] > (65535u - digit) / 10u))
            {
                return ATHENA_STATUS_INVALID_ARGUMENT;
            }
            values[part] = values[part] * 10u + digit;
        }
        if ((part != 1u) || (values[0] == 0u) || (values[1] == 0u))
        {
            return ATHENA_STATUS_INVALID_ARGUMENT;
        }
        width = (uint16_t)values[0];
        height = (uint16_t)values[1];
        return ATHENA_STATUS_SUCCESS;
    }

    athena_status_t zoom_percents(const char* text, layout_options& options)
        ATHENA_NOEXCEPT
    {
        if ((text == 0) || (*text == '\0')) return ATHENA_STATUS_INVALID_ARGUMENT;
        const char* cursor = text;
        for (;;)
        {
            uint32_t value = 0u;
            uint16_t digits = 0u;
            while ((*cursor >= '0') && (*cursor <= '9'))
            {
                value = value * 10u + (uint32_t)(*cursor - '0');
                if (value > ATHENA_ZOOM_MAX_PERCENT) return ATHENA_STATUS_INVALID_ARGUMENT;
                ++cursor;
                ++digits;
            }
            if ((digits == 0u) || (value < ATHENA_ZOOM_MIN_PERCENT) ||
                ((*cursor != ',') && (*cursor != '\0')))
            {
                return ATHENA_STATUS_INVALID_ARGUMENT;
            }
            bool duplicate = false;
            for (uint16_t index = 0u; index < options.zoom_count; ++index)
            {
                if (options.zoom_percent[index] == value) duplicate = true;
            }
            if ((value != 100u) && !duplicate)
            {
                if (options.zoom_count == 18u) return ATHENA_STATUS_OUT_OF_MEMORY;
                options.zoom_percent[options.zoom_count++] = (uint16_t)value;
            }
            if (*cursor == '\0') break;
            ++cursor;
        }
        for (uint16_t index = 1u; index < options.zoom_count; ++index)
        {
            const uint16_t value = options.zoom_percent[index];
            uint16_t position = index;
            while ((position != 0u) && (options.zoom_percent[position - 1u] > value))
            {
                options.zoom_percent[position] = options.zoom_percent[position - 1u];
                --position;
            }
            options.zoom_percent[position] = value;
        }
        return ATHENA_STATUS_SUCCESS;
    }

    int report(athena_status_t status, const char* context) ATHENA_NOEXCEPT;

    int run_html5_tokenize(int argc, char** argv) ATHENA_NOEXCEPT
    {
#if !ATHENA_HTML50_ENABLED
        (void)argc;
        (void)argv;
        return report(ATHENA_STATUS_NOT_COMPILED, "HTML5 tokenizer");
#else
        if (argc < 3) return report(ATHENA_STATUS_INVALID_ARGUMENT, "HTML input is required");
        uint8_t raw_kind = 0u;
        const uint8_t* raw_name = 0;
        uint32_t raw_size = 0u;
        uint8_t input[65536];
        for (int index = 3; index < argc; index += 2)
        {
            if (index + 1 >= argc) return report(ATHENA_STATUS_INVALID_ARGUMENT, argv[index]);
            const char* option = argv[index];
            const char* value = argv[index + 1];
            if (strcmp(option, "--initial-state") == 0)
            {
                if (strcmp(value, "data") == 0) raw_kind = 0u;
                else if (strcmp(value, "rawtext") == 0) raw_kind = 1u;
                else if (strcmp(value, "rcdata") == 0) raw_kind = 2u;
                else if (strcmp(value, "plaintext") == 0) raw_kind = 3u;
                else if (strcmp(value, "script") == 0) raw_kind = 4u;
                else return report(ATHENA_STATUS_INVALID_ARGUMENT, value);
            }
            else if (strcmp(option, "--last-start-tag") == 0)
            {
                raw_name = (const uint8_t*)value;
                raw_size = (uint32_t)strlen(value);
            }
            else return report(ATHENA_STATUS_INVALID_ARGUMENT, option);
        }
        source_file source;
        memset(&source, 0, sizeof(source));
        if (strcmp(argv[2], "--stdin") == 0)
        {
            const size_t size = fread(input, 1u, sizeof(input), stdin);
            if (ferror(stdin)) return report(ATHENA_STATUS_IO_ERROR, "HTML standard input");
            if (size == sizeof(input) && fgetc(stdin) != EOF)
                return report(ATHENA_STATUS_OUT_OF_MEMORY, "HTML standard input");
            source.bytes = input;
            source.byte_size = (uint32_t)size;
        }
        else
        {
            source.bytes = (uint8_t*)argv[2];
            source.byte_size = (uint32_t)strlen(argv[2]);
        }
        athena::system_memory_resource memory;
        semantic_builder semantic(memory);
        if (!semantic.ready()) return report(ATHENA_STATUS_OUT_OF_MEMORY, "tokenizer storage");
        semantic.set_html_profile(ATHENA_HTML_PROFILE_HTML_5_0);
        const athena_status_t status = semantic.html5_tokenize(source,
            raw_kind, raw_name, raw_size, memory, stdout);
        if (status != ATHENA_STATUS_SUCCESS) return report(status, "HTML5 tokenization");
        fputc('\n', stdout);
        return ferror(stdout) ? 1 : 0;
#endif
    }

    void usage() ATHENA_NOEXCEPT
    {
        printf("athena_bake 0.0.1\n"
               "Usage: athena_bake --manifest <file> --output <file> [options]\n"
               "  --debug-source-maps       Embed sources and debug source maps\n"
               "  --runtime-sources         Embed sources for a runtime source loader\n"
               "  --semantic                Bake linear DOM/CSS semantic sections\n"
               "  --semantic-stream         Bake external semantic chunks and directory\n"
               "  --chunk-bytes <N>         Stream chunk size (implies semantic-stream)\n"
               "  --layout                  Bake block/inline boxes and UTF-8 glyphs\n"
               "  --paint                   Bake display list, batches and clips\n"
               "  --viewport <WxH>          Layout viewport (implies layout)\n"
               "  --font-size <N>           Base font size (implies layout)\n"
               "  --zoom <N[,N...]>         Precomputed zoom variants (requires paint)\n"
               "  --html5-tokenize <html|--stdin> Print html5lib-compatible token JSON\n"
               "  --initial-state <state>  data, rawtext, rcdata, plaintext or script\n"
               "  --last-start-tag <name>  Appropriate raw-text end tag\n"
               "  --html5-fragment <name>  Parse HTML5 fragment in a supported element context offline\n"
               "  --html-profile <profile>  Override manifest HTML profile\n"
               "  --css-profile <profile>   Override manifest CSS profile\n"
               "  --version                 Print library and format versions\n"
               "  --help                    Print this help\n"
               "Manifest commands: document <name>, default-document <name>,\n"
               "  reference <target-document>, depends <source> <target> [prefetch],\n"
               "  html5-controls (enables optional control feature 43),\n"
               "  css1-background (enables optional background feature 53),\n"
               "  css1-spacing (enables optional text-spacing feature 54),\n"
               "  css1-decoration (enables optional text-decoration feature 55),\n"
               "  css1-transform (enables optional text-transform feature 56),\n"
               "  css1-align (enables optional text-align feature 57),\n"
               "  css1-indent (enables optional text-indent feature 58),\n"
               "  css1-vertical-align (enables optional vertical-align feature 59),\n"
               "  css1-margin (enables optional margin feature 60),\n"
               "  css1-padding (enables optional padding feature 61),\n"
               "  css1-border-width (enables optional border-width feature 62),\n"
               "  css1-border-color (enables optional border-color feature 63),\n"
               "  css1-border-style (enables extended border-style feature 64),\n"
               "  css1-border-shorthand (enables extended border shorthand feature 65),\n"
               "  css1-display (enables extended display feature 66),\n"
               "  css1-float (enables extended float/clear feature 67),\n"
               "  css1-list-style (enables extended list-style feature 68),\n"
               "  css1-box-size (enables extended width/height feature 69),\n"
               "  css1-white-space (enables extended white-space feature 70),\n"
               "  css1-cascade (enables extended selector/import/media feature 71),\n"
               "  css1-color (enables optional color feature 52),\n"
               "  html5-media (enables optional media feature 44),\n"
               "  html53-delta (enables HTML5.3 delta feature 47)\n"
               "  source <kind> [metadata|embedded|external-baked|external-runtime] <path>\n");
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
        const char* html5_fragment = 0;
        bool debug_maps = false;
        bool runtime_sources = false;
        bool generate_semantic = false;
        bool stream_semantic = false;
        uint32_t chunk_bytes = 0u;
        layout_options layout_config = {false, false, 640u, 480u, 16u, 0u, {0u}};
        bool viewport_seen = false;
        bool font_seen = false;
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
            else if (strcmp(argument, "--semantic") == 0)
            {
                generate_semantic = true;
            }
            else if (strcmp(argument, "--semantic-stream") == 0)
            {
                generate_semantic = true;
                stream_semantic = true;
            }
            else if (strcmp(argument, "--layout") == 0)
            {
                generate_semantic = true;
                layout_config.enabled = true;
            }
            else if (strcmp(argument, "--paint") == 0)
            {
                generate_semantic = true;
                layout_config.enabled = true;
                layout_config.paint = true;
            }
            else if (strcmp(argument, "--zoom") == 0)
            {
                if (index + 1 >= argc) return report(ATHENA_STATUS_INVALID_ARGUMENT,
                    argument);
                const athena_status_t zoom_status = zoom_percents(argv[++index],
                    layout_config);
                if (zoom_status != ATHENA_STATUS_SUCCESS)
                {
                    return report(zoom_status, argument);
                }
                generate_semantic = true;
                layout_config.enabled = true;
            }
            else if (strcmp(argument, "--chunk-bytes") == 0)
            {
                if (index + 1 >= argc)
                {
                    return report(ATHENA_STATUS_INVALID_ARGUMENT, argument);
                }
                const athena_status_t parse_status = chunk_byte_size(argv[++index],
                    &chunk_bytes);
                if (parse_status != ATHENA_STATUS_SUCCESS)
                {
                    return report(parse_status, argument);
                }
                generate_semantic = true;
                stream_semantic = true;
            }
            else if ((strcmp(argument, "--manifest") == 0) ||
                     (strcmp(argument, "--output") == 0) ||
                     (strcmp(argument, "--viewport") == 0) ||
                     (strcmp(argument, "--font-size") == 0) ||
                     (strcmp(argument, "--html5-fragment") == 0) ||
                     (strcmp(argument, "--html-profile") == 0) ||
                     (strcmp(argument, "--css-profile") == 0))
            {
                if ((index + 1 >= argc) ||
                    ((strcmp(argument, "--manifest") == 0) && (manifest_path != 0)) ||
                    ((strcmp(argument, "--output") == 0) && (output_path != 0)) ||
                    ((strcmp(argument, "--viewport") == 0) && viewport_seen) ||
                    ((strcmp(argument, "--font-size") == 0) && font_seen) ||
                    ((strcmp(argument, "--html5-fragment") == 0) && (html5_fragment != 0)) ||
                    ((strcmp(argument, "--html-profile") == 0) && (html_override != 0)) ||
                    ((strcmp(argument, "--css-profile") == 0) && (css_override != 0)))
                {
                    return report(ATHENA_STATUS_INVALID_ARGUMENT, argument);
                }
                const char* value = argv[++index];
                if (strcmp(argument, "--viewport") == 0)
                {
                    const athena_status_t parse_status = layout_viewport_size(value,
                        layout_config.viewport_width, layout_config.viewport_height);
                    if (parse_status != ATHENA_STATUS_SUCCESS)
                    {
                        return report(parse_status, argument);
                    }
                    generate_semantic = true;
                    layout_config.enabled = true;
                    viewport_seen = true;
                }
                else if (strcmp(argument, "--font-size") == 0)
                {
                    uint32_t font_size = 0u;
                    const athena_status_t parse_status = chunk_byte_size(value,
                        &font_size);
                    if (parse_status != ATHENA_STATUS_SUCCESS)
                    {
                        return report(parse_status, argument);
                    }
                    if (font_size > 256u)
                    {
                        return report(ATHENA_STATUS_INVALID_ARGUMENT, argument);
                    }
                    layout_config.font_size = (uint16_t)font_size;
                    generate_semantic = true;
                    layout_config.enabled = true;
                    font_seen = true;
                }
                else if (strcmp(argument, "--manifest") == 0)
                {
                    manifest_path = value;
                }
                else if (strcmp(argument, "--output") == 0)
                {
                    output_path = value;
                }
                else if (strcmp(argument, "--html5-fragment") == 0)
                {
                    html5_fragment = value;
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
        if (stream_semantic && (chunk_bytes == 0u))
        {
            chunk_bytes = 256u;
        }
        if (layout_config.enabled && stream_semantic)
        {
            return report(ATHENA_STATUS_UNSUPPORTED_FEATURE,
                "layout requires inline semantic sections");
        }
        if ((layout_config.zoom_count != 0u) && !layout_config.paint)
        {
            return report(ATHENA_STATUS_UNSUPPORTED_FEATURE, "zoom requires paint");
        }
        if ((manifest_path == 0) || (output_path == 0) ||
            (strcmp(manifest_path, output_path) == 0))
        {
            usage();
            return report(ATHENA_STATUS_INVALID_ARGUMENT, "manifest and output are required");
        }

        athena::system_memory_resource memory;
        source_collection sources(memory);
        document_collection documents(memory);
        resource_collection resources(memory);
        resource_sidecar sidecar(memory);
        section_storage sections(memory);
        semantic_builder semantic(memory);
        semantic_chunk_output chunks(memory);
        layout_builder layout(memory);
        paint_builder paint(memory);
        zoom_builder zoom(memory);
        athena_bake_config_t config = athena_bake_config_create();
        athena_feature_set_t feature_extensions;
        config.runtime_flags = ATHENA_BAKE_RUNTIME_WRITE;
        bool scripting_off = false;
        athena_status_t status = parse_manifest(
            manifest_path, sources, documents, resources, config, feature_extensions,
            scripting_off);
        if (status != ATHENA_STATUS_SUCCESS)
        {
            return report(status, manifest_path);
        }
        semantic.set_css1_cascade((uint8_t)(config.css_profile == ATHENA_CSS_PROFILE_LEVEL_1 &&
            athena_feature_set_contains_extension(&feature_extensions,
                ATHENA_FEATURE_CSS_1_CASCADE) != 0u));
        semantic.set_html5_comments((uint8_t)((config.package_flags &
            ATHENA_PACKAGE_HTML5_COMMENTS) != 0u));
        semantic.set_html5_document_nodes((uint8_t)((config.package_flags &
            ATHENA_PACKAGE_HTML5_DOCUMENT_NODES) != 0u));
        semantic.set_html5_scripting((uint8_t)(scripting_off ? 0u : 1u));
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
        if (html5_fragment != 0)
        {
            if (config.html_profile != ATHENA_HTML_PROFILE_HTML_5_0)
                return report(ATHENA_STATUS_PROFILE_MISMATCH, html5_fragment);
            status = semantic.set_html5_fragment(html5_fragment);
            if (status != ATHENA_STATUS_SUCCESS) return report(status, html5_fragment);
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
        status = build_sections(sources, documents, resources, sidecar,
            sections, semantic, chunks, layout, paint, zoom, config, feature_extensions,
            debug_maps, runtime_sources, generate_semantic,
            stream_semantic ? chunk_bytes : 0u, layout_config);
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
        if (status == ATHENA_STATUS_SUCCESS)
        {
            status = write_resource_sidecar(memory, output_path, sidecar);
        }
        if (status == ATHENA_STATUS_SUCCESS)
        {
            status = write_chunk_sidecar(memory, output_path,
                stream_semantic ? &chunks : 0);
        }
        free_block(memory, output, plan.output_size, plan.header.payload_alignment);
        if (status != ATHENA_STATUS_SUCCESS)
        {
            return report(status, output_path);
        }
        printf("athena_bake: bytes=%u documents=%u sources=%u sections=%u debug=%u runtime-sources=%u\n",
            (unsigned int)plan.output_size, (unsigned int)documents.items.size(),
            (unsigned int)sources.items.size(), (unsigned int)sections.items.size(),
            debug_maps ? 1u : 0u, runtime_sources ? 1u : 0u);
        return 0;
    }
}

int main(int argc, char** argv)
{
    if (argc >= 2 && strcmp(argv[1], "--html5-tokenize") == 0)
        return run_html5_tokenize(argc, argv);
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
