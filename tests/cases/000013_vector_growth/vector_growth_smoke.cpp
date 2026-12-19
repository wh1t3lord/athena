#define ATHENA_REALLOCATION_ENABLED 1
#define ATHENA_VECTOR_GENERATIONS_ENABLED 1
#include "athena.h"

#include <cstdio>

#define ATHENA_TEST_CHECK(expression)                                        \
    if (!(expression))                                                       \
    {                                                                        \
        std::printf("growth vector check failed at line %d\n", __LINE__);  \
        return 1;                                                            \
    }                                                                        \
    else ((void)0)

namespace
{
    struct test_item
    {
        test_item() : alive(0), value(0u) {}
        test_item(uint32_t* counter, uint32_t item_value)
            : alive(counter), value(item_value)
        {
            ++(*alive);
        }
        test_item(const test_item& other)
            : alive(other.alive), value(other.value)
        {
            if (alive != 0)
            {
                ++(*alive);
            }
        }
        test_item(test_item&& other)
            : alive(other.alive), value(other.value)
        {
            other.alive = 0;
            other.value = 0u;
        }
        ~test_item()
        {
            if (alive != 0)
            {
                --(*alive);
            }
        }
        test_item& operator=(const test_item& other)
        {
            alive = other.alive;
            value = other.value;
            return *this;
        }

        uint32_t* alive;
        uint32_t value;
    };
}

int main()
{
    ATHENA_STATIC_ASSERT(
        ATHENA_REALLOCATION_ENABLED == 1,
        "growth vector test requires reallocation support");

    athena::system_memory_resource upstream;
    athena::vector<uint32_t> values(upstream);
    ATHENA_TEST_CHECK(values.enable_growth(1u) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(values.enable_generations(1u) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(values.generations_enabled() != 0u);

    for (uint32_t index = 1u; index <= 6u; ++index)
    {
        ATHENA_TEST_CHECK(values.push_back(index * 10u) ==
                          ATHENA_STATUS_SUCCESS);
    }
    ATHENA_TEST_CHECK(values.reallocation_count() != 0u);
    ATHENA_TEST_CHECK(values.owns_data() != 0u);
    athena::vector_handle first = values.handle_at(0u);
    athena::vector_handle last = values.handle_at(values.size() - 1u);
    ATHENA_TEST_CHECK(first.generation != 0u);
    ATHENA_TEST_CHECK(values.is_valid(first) != 0u);
    ATHENA_TEST_CHECK(values.is_valid(last) != 0u);

    values.pop_back();
    ATHENA_TEST_CHECK(values.is_valid(last) == 0u);
    ATHENA_TEST_CHECK(values.is_valid(first) != 0u);
    ATHENA_TEST_CHECK(values.push_back(60u) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(values.is_valid(first) != 0u);

    ATHENA_TEST_CHECK(values.resize(16u) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(values.size() == 16u);
    ATHENA_TEST_CHECK(values[0] == 10u && values[1] == 20u);
    ATHENA_TEST_CHECK(values.is_valid(first) != 0u);
    ATHENA_TEST_CHECK(values.resize(2u) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(values.size() == 2u && values[1] == 20u);

    athena::vector<uint32_t> other(upstream);
    ATHENA_TEST_CHECK(other.enable_growth(1u) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(other.push_back(99u) == ATHENA_STATUS_SUCCESS);
    athena::vector_handle swapped_handle = other.handle_at(0u);
    values.swap(other);
    ATHENA_TEST_CHECK(values.size() == 1u && values[0] == 99u);
    ATHENA_TEST_CHECK(other.size() == 2u && other[0] == 10u && other[1] == 20u);
    ATHENA_TEST_CHECK(values.is_valid(swapped_handle) != 0u);
    other.clear();
    ATHENA_TEST_CHECK(other.is_valid(first) == 0u);

    ATHENA_TEST_CHECK(values.enable_generations(0u) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(values.generations_enabled() == 0u);
    ATHENA_TEST_CHECK(values.handle_at(0u).generation == 0u);
    ATHENA_TEST_CHECK(values.is_valid(values.handle_at(0u)) != 0u);
    values.release();
    other.release();

    uint32_t external_values[2] = {0u, 0u};
    athena::vector<uint32_t> external(external_values, 2u, &upstream);
    ATHENA_TEST_CHECK(external.enable_growth(1u) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(external.push_back(10u) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(external.push_back(20u) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(external.push_back(30u) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(external.owns_data() != 0u);
    ATHENA_TEST_CHECK(external[2] == 30u);
    ATHENA_TEST_CHECK(external_values[0] == 10u && external_values[1] == 20u);
    external.release();

    uint32_t alive = 0u;
    athena::vector<test_item> items(upstream);
    ATHENA_TEST_CHECK(items.enable_growth(1u) == ATHENA_STATUS_SUCCESS);
    for (uint32_t index = 0u; index < 8u; ++index)
    {
        ATHENA_TEST_CHECK(items.emplace_back(&alive, index) ==
                          ATHENA_STATUS_SUCCESS);
    }
    ATHENA_TEST_CHECK(alive == 8u);
    ATHENA_TEST_CHECK(items.resize(4u) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(alive == 4u);
    items.clear();
    ATHENA_TEST_CHECK(alive == 0u);
    items.release();
    ATHENA_TEST_CHECK(upstream.stats().used_bytes == 0u);

    std::printf("athena growth vector smoke: success\n");
    return 0;
}
