#ifndef ATHENA_STRING_ENABLED
    #define ATHENA_STRING_ENABLED 1
#endif
#ifndef ATHENA_REALLOCATION_ENABLED
    #define ATHENA_REALLOCATION_ENABLED 1
#endif
#include "athena.h"
#include <cstdio>
#include <cstring>

#if defined(__cpp_lib_memory_resource)
    #include <memory_resource>
    #include <string>
#endif

#define PMR_CHECK(expression) \
    if (!(expression)) { \
        std::fprintf(stderr, "pmr string check failed at line %d\n", __LINE__); \
        return 1; \
    } \
    else ((void)0)

namespace
{
    bool equal(const athena::pmr::string& value, const char* expected)
    {
        const size_t size = std::strlen(expected);
        return value.size() == size && std::memcmp(value.data(), expected, size) == 0 &&
            value.c_str()[size] == '\0';
    }

    bool check_basic()
    {
        athena::pmr::string empty;
        PMR_CHECK(empty.empty() && empty.capacity() == athena::pmr::string::inline_capacity);
        PMR_CHECK(empty.c_str()[0] == '\0' && empty.resource() == 0);
        athena::pmr::string value("Hi, world");
        PMR_CHECK(equal(value, "Hi, world"));
        PMR_CHECK(value.append(value) == ATHENA_STATUS_OUT_OF_MEMORY);
        PMR_CHECK(equal(value, "Hi, world"));
        PMR_CHECK(value.enable_growth(1u) == ATHENA_STATUS_SUCCESS);
        PMR_CHECK(value.append(value) == ATHENA_STATUS_OUT_OF_MEMORY);
        PMR_CHECK(value.insert(2u, value) == ATHENA_STATUS_OUT_OF_MEMORY);
        athena::pmr::string embedded("a\0b", 3u);
        PMR_CHECK(embedded.size() == 3u && embedded.find('\0') == 1u);
        PMR_CHECK(embedded.substr(1u, 2u).size() == 2u);
        PMR_CHECK(embedded.substr(4u).status() == ATHENA_STATUS_INVALID_ARGUMENT);
        PMR_CHECK(value.insert(value.size() + 1u, "x") == ATHENA_STATUS_INVALID_ARGUMENT);
        return true;
    }

    bool check_mutation(athena::system_memory_resource& memory)
    {
        athena::pmr::string value(&memory);
        PMR_CHECK(value.enable_growth(1u) == ATHENA_STATUS_SUCCESS);
        PMR_CHECK(value.assign("abcdefghijklmnop") == ATHENA_STATUS_SUCCESS);
        PMR_CHECK(value.capacity() >= 16u && equal(value, "abcdefghijklmnop"));
        PMR_CHECK(value.append(value) == ATHENA_STATUS_SUCCESS);
        PMR_CHECK(equal(value, "abcdefghijklmnopabcdefghijklmnop"));
        athena::pmr::string alias("abcdef", &memory);
        PMR_CHECK(alias.enable_growth(1u) == ATHENA_STATUS_SUCCESS);
        PMR_CHECK(alias.insert(2u, alias.data(), alias.size()) == ATHENA_STATUS_SUCCESS);
        PMR_CHECK(equal(alias, "ababcdefcdef"));
        PMR_CHECK(alias.replace(0u, 2u, alias.data() + 2u, 4u) == ATHENA_STATUS_SUCCESS);
        PMR_CHECK(equal(alias, "abcdabcdefcdef"));
        athena::pmr::string moved(std::move(alias));
        PMR_CHECK(equal(moved, "abcdabcdefcdef") && alias.empty());
        athena::pmr::string copied(moved);
        PMR_CHECK(equal(copied, moved.c_str()) && copied.resource() == moved.resource());
        athena::pmr::string suffix = moved.substr(2u, 4u);
        PMR_CHECK(equal(suffix, "cdab"));
        PMR_CHECK(moved.find("cd") == 2u && moved.rfind("cd") == 10u);
        PMR_CHECK(moved.find('e') == 8u && moved.rfind('e') == 12u);
        PMR_CHECK(moved.find_first_of("fe") == 8u);
        PMR_CHECK(moved.find_last_of("ab") == 5u);
        PMR_CHECK(moved.find_first_not_of("abc") == 3u);
        PMR_CHECK(moved.find_last_not_of("def") == 10u);
        PMR_CHECK(moved.find("missing") == athena::pmr::string::npos);
        PMR_CHECK(moved.compare(0u, 4u, moved) < 0);
        PMR_CHECK(moved.compare(0u, 4u, moved, 0u, 4u) == 0);
        PMR_CHECK(moved.compare(0u, 4u, "abcd") == 0);
        PMR_CHECK(moved.compare(0u, 4u, "abcd", 4u) == 0);
        athena::pmr::string extra("xy");
        PMR_CHECK(extra.append(moved.begin() + 1u, moved.begin() + 3u) == ATHENA_STATUS_SUCCESS);
        PMR_CHECK(equal(extra, "xybc"));
        PMR_CHECK(extra.insert(2u, 2u, 'z') == ATHENA_STATUS_SUCCESS && equal(extra, "xyzzbc"));
        PMR_CHECK(extra.replace(0u, 1u, "Q") == ATHENA_STATUS_SUCCESS && equal(extra, "Qyzzbc"));
        athena_status_t access_status = ATHENA_STATUS_SUCCESS;
        PMR_CHECK(extra.try_at(0u, &access_status) != 0 && access_status == ATHENA_STATUS_SUCCESS);
        PMR_CHECK(extra.try_at(99u, &access_status) == 0 && access_status == ATHENA_STATUS_INVALID_ARGUMENT);
        PMR_CHECK(moved.resize(4u, 'x') == ATHENA_STATUS_SUCCESS && equal(moved, "abcd"));
        PMR_CHECK(moved.resize(6u, 'z') == ATHENA_STATUS_SUCCESS && equal(moved, "abcdzz"));
        PMR_CHECK(moved.reserve(100u) == ATHENA_STATUS_SUCCESS && moved.capacity() >= 100u);
        PMR_CHECK(moved.shrink_to_fit() == ATHENA_STATUS_SUCCESS);
        PMR_CHECK(moved.capacity() == athena::pmr::string::inline_capacity);
        PMR_CHECK(moved.erase(1u, 2u) == ATHENA_STATUS_SUCCESS && equal(moved, "adzz"));
        moved.push_back('!');
        PMR_CHECK(equal(moved, "adzz!"));
        moved.pop_back();
        PMR_CHECK(equal(moved, "adzz"));
        {
            athena::pmr::string shrinking(&memory);
            PMR_CHECK(shrinking.enable_growth(1u) == ATHENA_STATUS_SUCCESS);
            PMR_CHECK(shrinking.assign(40u, 'a') == ATHENA_STATUS_SUCCESS);
            PMR_CHECK(shrinking.resize(2u) == ATHENA_STATUS_SUCCESS);
            PMR_CHECK(shrinking.size() == 2u && shrinking.c_str()[2] == '\0');
            shrinking.clear();
            PMR_CHECK(shrinking.c_str()[0] == '\0');
        }
        athena::pmr::string left("ab");
        athena::pmr::string right("cd");
        PMR_CHECK(left < right && left != right && right > left);
        PMR_CHECK(equal(left + right, "abcd"));
        PMR_CHECK(equal('x' + right, "xcd"));
        PMR_CHECK(equal(right + 'x', "cdx"));
        left.swap(right);
        PMR_CHECK(equal(left, "cd") && equal(right, "ab"));
        PMR_CHECK(left.compare(right) > 0 && left.view().size == 2u);
        return true;
    }

    bool check_fixed_and_disabled()
    {
        athena::system_memory_resource memory;
        athena::pmr::string disabled(&memory);
        PMR_CHECK(disabled.assign("0123456789abcdef") == ATHENA_STATUS_OUT_OF_MEMORY);
        PMR_CHECK(disabled.empty() && disabled.status() == ATHENA_STATUS_OUT_OF_MEMORY);
        PMR_CHECK(memory.stats().allocations == 0u);
        unsigned char storage[96];
        athena::fixed_buffer_resource fixed(storage, sizeof(storage));
        {
            athena::pmr::string bounded(&fixed);
            PMR_CHECK(bounded.enable_growth(1u) == ATHENA_STATUS_SUCCESS);
            PMR_CHECK(bounded.assign(40u, 'x') == ATHENA_STATUS_SUCCESS);
            PMR_CHECK(bounded.size() == 40u && bounded.capacity() >= 40u);
            PMR_CHECK(bounded.append(60u, 'y') == ATHENA_STATUS_OUT_OF_MEMORY);
            PMR_CHECK(bounded.size() == 40u && bounded.status() == ATHENA_STATUS_OUT_OF_MEMORY);
            bounded.clear();
            PMR_CHECK(bounded.empty());
        }
        PMR_CHECK(fixed.stats().used_bytes != 0u);
        fixed.reset();
        PMR_CHECK(fixed.stats().used_bytes == 0u);
        return true;
    }
}

int main()
{
    const athena_feature_set_t features = athena_get_compiled_features();
    PMR_CHECK(athena_feature_set_contains(&features, ATHENA_FEATURE_STRING) != 0u);
    PMR_CHECK(check_basic());
    {
        athena::system_memory_resource memory;
        PMR_CHECK(check_mutation(memory));
        PMR_CHECK(memory.stats().used_bytes == 0u);
    }
    PMR_CHECK(check_fixed_and_disabled());
#if defined(__cpp_lib_memory_resource)
    {
        std::pmr::string reference("abcdef");
        athena::pmr::string actual("abcdef");
        actual.enable_growth(1u);
        reference.insert(2u, reference.data(), reference.size());
        PMR_CHECK(actual.insert(2u, actual.data(), actual.size()) == ATHENA_STATUS_SUCCESS);
        reference.replace(0u, 2u, reference.data() + 2u, 4u);
        PMR_CHECK(actual.replace(0u, 2u, actual.data() + 2u, 4u) == ATHENA_STATUS_SUCCESS);
        PMR_CHECK(actual.size() == reference.size());
        PMR_CHECK(std::memcmp(actual.data(), reference.data(), reference.size()) == 0);
        reference = reference.substr(2u, 4u);
        actual = actual.substr(2u, 4u);
        PMR_CHECK(actual.size() == reference.size());
        PMR_CHECK(std::memcmp(actual.data(), reference.data(), reference.size()) == 0);
        reference += "0123456789";
        PMR_CHECK(actual.append("0123456789") == ATHENA_STATUS_SUCCESS);
        PMR_CHECK(actual.size() == reference.size());
        PMR_CHECK(std::memcmp(actual.data(), reference.data(), reference.size()) == 0);
        PMR_CHECK(actual.contains(reference.c_str()));
        PMR_CHECK(actual.starts_with(reference.c_str()));
        PMR_CHECK(actual.ends_with("89") && actual.ends_with('9'));
        PMR_CHECK(actual.starts_with(reference.substr(0u, 2u).c_str()));
        const char8_t utf8[] = {0xD0u, 0x90u};
        athena::pmr::string unicode(reinterpret_cast<const char*>(utf8), 2u);
        PMR_CHECK(unicode.view().size == 2u);
        PMR_CHECK(std::memcmp(unicode.data(), utf8, 2u) == 0);
    }
#endif
    std::printf("pmr string: SSO, aliases, bounded memory, mutations, lookup and C++20 parity: success\n");
    return 0;
}
