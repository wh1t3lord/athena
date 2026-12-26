#define ATHENA_FEATURES_DEFAULT 0
#include "athena.h"

#include <cstdio>

#define ATHENA_TEST_CHECK(expression)                                        \
    if (!(expression))                                                       \
    {                                                                        \
        std::printf("fixed vector check failed at line %d\n", __LINE__);   \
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
        ATHENA_REALLOCATION_ENABLED == 0,
        "fixed vector test must use the non-reallocating implementation");

    uint16_t storage[4];
    athena::vector<uint16_t> fixed(storage, 4u);
    ATHENA_TEST_CHECK(fixed.capacity() == 4u);
    ATHENA_TEST_CHECK(fixed.empty() != 0u);
    ATHENA_TEST_CHECK(fixed.push_back(1u) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(fixed.push_back(2u) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(fixed.push_back(3u) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(fixed.push_back(4u) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(fixed.push_back(5u) == ATHENA_STATUS_OUT_OF_MEMORY);
    ATHENA_TEST_CHECK(fixed.size() == 4u);
    ATHENA_TEST_CHECK(fixed.data() == storage);
    ATHENA_TEST_CHECK(fixed.reallocation_count() == 0u);
    ATHENA_TEST_CHECK(fixed[3] == 4u);
    ATHENA_TEST_CHECK(fixed.enable_growth(1u) == ATHENA_STATUS_NOT_COMPILED);
    ATHENA_TEST_CHECK(fixed.enable_generations(1u) ==
                      ATHENA_STATUS_NOT_COMPILED);
    ATHENA_TEST_CHECK(fixed.enable_counters(1u) == ATHENA_STATUS_NOT_COMPILED);
    ATHENA_TEST_CHECK(fixed.counters().enabled == 0u);
    fixed.reset_counters();

    fixed.resize(2u);
    ATHENA_TEST_CHECK(fixed.size() == 2u);
    ATHENA_TEST_CHECK(fixed.back() == 2u);
    ATHENA_TEST_CHECK(fixed.push_back(7u) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(fixed.back() == 7u);
    fixed.pop_back();
    ATHENA_TEST_CHECK(fixed.back() == 2u);

    uint32_t alive = 0u;
    test_item object_storage[2];
    athena::vector<test_item> objects(object_storage, 2u);
    ATHENA_TEST_CHECK(objects.emplace_back(&alive, 42u) ==
                      ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(objects.emplace_back(&alive, 84u) ==
                      ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(alive == 2u);
    ATHENA_TEST_CHECK(objects.emplace_back(&alive, 168u) ==
                      ATHENA_STATUS_OUT_OF_MEMORY);
    ATHENA_TEST_CHECK(alive == 2u);
    objects.pop_back();
    ATHENA_TEST_CHECK(alive == 1u);
    objects.clear();
    ATHENA_TEST_CHECK(alive == 0u);
    ATHENA_TEST_CHECK(objects.capacity() == 2u);

    athena::vector<uint16_t> moved(std::move(fixed));
    ATHENA_TEST_CHECK(fixed.data() == 0);
    ATHENA_TEST_CHECK(fixed.size() == 0u);
    ATHENA_TEST_CHECK(moved.size() == 2u);
    ATHENA_TEST_CHECK(moved[0] == 1u && moved[1] == 2u);

    uint16_t other_storage[4];
    athena::vector<uint16_t> other(other_storage, 4u);
    ATHENA_TEST_CHECK(other.push_back(99u) == ATHENA_STATUS_SUCCESS);
    moved.swap(other);
    ATHENA_TEST_CHECK(moved.size() == 1u && moved[0] == 99u);
    ATHENA_TEST_CHECK(other.size() == 2u && other[0] == 1u && other[1] == 2u);
    moved.release();
    other.release();

    ATHENA_ALIGNAS(16) uint8_t bytes[256];
    athena::fixed_buffer_resource resource(bytes, sizeof(bytes));
    athena::vector<uint16_t> resource_vector(resource);
    ATHENA_TEST_CHECK(resource_vector.enable_growth(1u) ==
                      ATHENA_STATUS_NOT_COMPILED);
    ATHENA_TEST_CHECK(resource_vector.push_back(1u) ==
                      ATHENA_STATUS_OUT_OF_MEMORY);
    ATHENA_TEST_CHECK(resource_vector.enable_bounded_growth(1u) ==
                      ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(resource_vector.push_back(1u) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(resource_vector.size() == 1u);
    ATHENA_TEST_CHECK(resource_vector.enable_bounded_growth(0u) ==
                      ATHENA_STATUS_SUCCESS);

    std::printf("athena fixed vector smoke: success\n");
    return 0;
}
