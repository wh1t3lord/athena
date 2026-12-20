#ifndef ATHENA_TESTS_TEXT_TEST_H
#define ATHENA_TESTS_TEXT_TEST_H

#include <stddef.h>
#include <vector>

inline std::vector<uint8_t> canonical_text_bytes(std::vector<uint8_t> bytes)
{
    size_t source = 0u;
    size_t destination = 0u;
    while (source < bytes.size())
    {
        const uint8_t value = bytes[source++];
        if (value == (uint8_t)'\r')
        {
            if ((source < bytes.size()) && (bytes[source] == (uint8_t)'\n'))
            {
                ++source;
            }
            bytes[destination++] = (uint8_t)'\n';
        }
        else
        {
            bytes[destination++] = value;
        }
    }
    bytes.resize(destination);
    return bytes;
}

#endif
