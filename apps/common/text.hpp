#ifndef ATHENA_APPS_TEXT_HPP
#define ATHENA_APPS_TEXT_HPP

#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "athena.h"

#include <algorithm>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <vector>

namespace athena::apps
{
    template <size_t Capacity>
    struct text
    {
        static_assert(Capacity > 0u && Capacity <= 65535u,
            "application text capacity must fit a 16-bit size");

        char data[Capacity] = {};
        uint16_t size = 0u;

        bool assign(const char* source, size_t source_size) noexcept
        {
            if ((source == nullptr && source_size != 0u) || source_size >= Capacity)
            {
                return false;
            }
            if (source_size != 0u) std::memmove(data, source, source_size);
            data[source_size] = '\0';
            size = static_cast<uint16_t>(source_size);
            return true;
        }

        bool assign(const char* source) noexcept
        {
            return source != nullptr && assign(source, std::strlen(source));
        }

        bool assign(athena_text_view_t source) noexcept
        {
            return assign(source.data, source.size);
        }

        bool append(const char* source, size_t source_size) noexcept
        {
            if ((source == nullptr && source_size != 0u) ||
                static_cast<size_t>(size) + source_size >= Capacity)
            {
                return false;
            }
            if (source_size != 0u) std::memmove(data + size, source, source_size);
            size = static_cast<uint16_t>(size + source_size);
            data[size] = '\0';
            return true;
        }

        bool append(const char* source) noexcept
        {
            return source != nullptr && append(source, std::strlen(source));
        }

        bool append(char value) noexcept
        {
            return append(&value, 1u);
        }

        bool append_format(const char* format, ...) noexcept
        {
            char formatted[512];
            va_list arguments;
            va_start(arguments, format);
            const int count = std::vsnprintf(formatted, sizeof(formatted), format, arguments);
            va_end(arguments);
            return count >= 0 && static_cast<size_t>(count) < sizeof(formatted) &&
                append(formatted, static_cast<size_t>(count));
        }

        void trim() noexcept
        {
            size_t first = 0u;
            while (first < size && (data[first] == ' ' || data[first] == '\t' ||
                data[first] == '\r' || data[first] == '\n')) ++first;
            size_t last = size;
            while (last > first && (data[last - 1u] == ' ' || data[last - 1u] == '\t' ||
                data[last - 1u] == '\r' || data[last - 1u] == '\n')) --last;
            const size_t remaining = last - first;
            if (remaining != 0u) std::memmove(data, data + first, remaining);
            data[remaining] = '\0';
            size = static_cast<uint16_t>(remaining);
        }

        [[nodiscard]] athena_text_view_t view() const noexcept
        {
            return athena_text_view_make(data, size);
        }

        [[nodiscard]] bool equal(const text& other) const noexcept
        {
            return size == other.size && std::memcmp(data, other.data, size) == 0;
        }

        [[nodiscard]] bool equal(const char* other) const noexcept
        {
            return other != nullptr && size == std::strlen(other) &&
                std::memcmp(data, other, size) == 0;
        }

        [[nodiscard]] bool empty() const noexcept
        {
            return size == 0u;
        }
    };

    using registry_line = text<512u>;
    using registry_lines = std::vector<registry_line>;

    inline FILE* open_file(const std::filesystem::path& path, const char* mode) noexcept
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

    inline bool native_path_text(const std::filesystem::path& path,
        text<4096u>& result) noexcept
    {
#if defined(_WIN32)
        const wchar_t* source = path.c_str();
        for (size_t index = 0u; index < 4095u; ++index)
        {
            if (source[index] > 0x7Fu) return false;
            result.data[index] = static_cast<char>(source[index]);
            if (source[index] == L'\0')
            {
                result.size = static_cast<uint16_t>(index);
                return true;
            }
        }
        return false;
#else
        return result.assign(path.c_str());
#endif
    }

    inline bool contains_bytes(const std::vector<uint8_t>& bytes, const char* needle) noexcept
    {
        const size_t size = std::strlen(needle);
        return size == 0u || std::search(bytes.begin(), bytes.end(), needle, needle + size) !=
            bytes.end();
    }
}

#endif
