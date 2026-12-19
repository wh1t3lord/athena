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
            uint32_t root_size, uint16_t kind, uint16_t* added_index) ATHENA_NOEXCEPT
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
                    if (items[index].kind != kind)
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

    athena_status_t parse_manifest(const char* path, source_collection& sources,
        document_collection& documents, athena_bake_config_t& config) ATHENA_NOEXCEPT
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
                status = documents.ensure_document();
                uint16_t source_index = ATHENA_INVALID_ID16;
                if (status == ATHENA_STATUS_SUCCESS)
                {
                    status = sources.add(arguments, path, root_size, kind,
                        &source_index);
                }
                if (status == ATHENA_STATUS_SUCCESS)
                {
                    status = documents.add_source(source_index, kind);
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
                (items.reserve(7u) == ATHENA_STATUS_SUCCESS);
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

    athena_status_t build_sections(source_collection& sources,
        document_collection& documents, section_storage& sections,
        athena_bake_config_t& config, bool debug_maps, bool runtime_sources)
        ATHENA_NOEXCEPT
    {
        if (!sections.ready())
        {
            return ATHENA_STATUS_OUT_OF_MEMORY;
        }
        const uint16_t source_count = sources.items.size();
        const uint16_t document_count = documents.items.size();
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
        if (embed)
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
            if (source_usage[index] > 1u)
            {
                record.flags = (uint8_t)(record.flags | ATHENA_SOURCE_FLAG_SHARED);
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
               "  --help                    Print this help\n"
               "Manifest commands: document <name>, default-document <name>,\n"
               "  reference <target-document>, source <kind> <relative-path>\n");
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
        document_collection documents(memory);
        section_storage sections(memory);
        athena_bake_config_t config = athena_bake_config_create();
        config.runtime_flags = ATHENA_BAKE_RUNTIME_WRITE;
        athena_status_t status = parse_manifest(
            manifest_path, sources, documents, config);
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
        status = build_sections(sources, documents, sections, config,
            debug_maps, runtime_sources);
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
        printf("athena_bake: bytes=%u documents=%u sources=%u sections=%u debug=%u runtime-sources=%u\n",
            (unsigned int)plan.output_size, (unsigned int)documents.items.size(),
            (unsigned int)sources.items.size(), (unsigned int)sections.items.size(),
            debug_maps ? 1u : 0u, runtime_sources ? 1u : 0u);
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
