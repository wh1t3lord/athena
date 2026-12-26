#ifndef ATHENA_TEST_PATHS_H
#define ATHENA_TEST_PATHS_H

#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>

namespace athena_test_paths
{
    struct text
    {
        char data[4096] = {};
    };

    inline bool assign(char* output, size_t capacity, const char* source)
    {
        const size_t size = std::strlen(source);
        if (size >= capacity) return false;
        std::memcpy(output, source, size + 1u);
        return true;
    }

    inline bool append(char* output, size_t capacity, const char* source)
    {
        const size_t current = std::strlen(output);
        const size_t size = std::strlen(source);
        if (current + size >= capacity) return false;
        std::memcpy(output + current, source, size + 1u);
        return true;
    }

    inline bool path_text(const std::filesystem::path& path, text& output)
    {
#if defined(_WIN32)
        const wchar_t* source = path.c_str();
        for (size_t index = 0u; index < sizeof(output.data) - 1u; ++index)
        {
            if (source[index] > 0x7Fu) return false;
            output.data[index] = static_cast<char>(source[index]);
            if (source[index] == L'\0') return true;
        }
        return false;
#else
        return assign(output.data, sizeof(output.data), path.c_str());
#endif
    }

    inline FILE* open_file(const std::filesystem::path& path, const char* mode)
    {
#if defined(_WIN32)
        wchar_t native_mode[8] = {};
        size_t index = 0u;
        for (; mode[index] != '\0'; ++index)
        {
            if (index + 1u >= sizeof(native_mode) / sizeof(native_mode[0])) return nullptr;
            native_mode[index] = static_cast<wchar_t>(mode[index]);
        }
        FILE* file = nullptr;
        return _wfopen_s(&file, path.c_str(), native_mode) == 0 ? file : nullptr;
#else
        return std::fopen(path.c_str(), mode);
#endif
    }

    inline std::filesystem::path suffix(const std::filesystem::path& path,
        const char* extension)
    {
        std::filesystem::path result = path;
        result += extension;
        return result;
    }

    inline int invoke(const std::filesystem::path& baker,
        const std::filesystem::path& manifest, const std::filesystem::path& output,
        const char* options = "")
    {
        text baker_text;
        text manifest_text;
        text output_text;
        if (!path_text(baker, baker_text) || !path_text(manifest, manifest_text) ||
            !path_text(output, output_text)) return -1;
        char command[12288] = {};
        if (!append(command, sizeof(command), "\"") ||
            !append(command, sizeof(command), baker_text.data) ||
            !append(command, sizeof(command), "\" --manifest \"") ||
            !append(command, sizeof(command), manifest_text.data) ||
            !append(command, sizeof(command), "\" --output \"") ||
            !append(command, sizeof(command), output_text.data) ||
            !append(command, sizeof(command), "\"")) return -1;
        if (options != nullptr && options[0] != '\0')
        {
            if (options[0] != ' ' && !append(command, sizeof(command), " ")) return -1;
            if (!append(command, sizeof(command), options)) return -1;
        }
#if defined(_WIN32)
        char quoted[12288] = {};
        if (!append(quoted, sizeof(quoted), "\"") ||
            !append(quoted, sizeof(quoted), command) ||
            !append(quoted, sizeof(quoted), "\"")) return -1;
        return std::system(quoted);
#else
        return std::system(command);
#endif
    }
}

#endif
