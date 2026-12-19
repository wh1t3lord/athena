#define ATHENA_REALLOCATION_ENABLED 1
#include "athena.h"

#include <cstdio>

#define ATHENA_TEST_CHECK(expression)                                        \
    if (!(expression))                                                       \
    {                                                                        \
        std::printf("monotonic memory check failed at line %d\n", __LINE__); \
        return 1;                                                            \
    }                                                                        \
    else ((void)0)

namespace
{
    struct counted_upstream
    {
        counted_upstream()
            : system(), callbacks(allocate, deallocate, this),
              allocations(0u), deallocations(0u)
        {
        }

        static void* allocate(void* user_data, uint32_t bytes, uint16_t alignment)
        {
            counted_upstream* state = (counted_upstream*)user_data;
            ++state->allocations;
            return state->system.allocate(bytes, alignment);
        }

        static void deallocate(
            void* user_data, void* pointer, uint32_t bytes, uint16_t alignment)
        {
            counted_upstream* state = (counted_upstream*)user_data;
            ++state->deallocations;
            state->system.deallocate(pointer, bytes, alignment);
        }

        athena::system_memory_resource system;
        athena::callback_memory_resource callbacks;
        uint32_t allocations;
        uint32_t deallocations;
    };

    bool is_aligned(const void* pointer, uint16_t alignment)
    {
        return ((uintptr_t)pointer & (uintptr_t)(alignment - 1u)) == 0u;
    }
}

int main()
{
    ATHENA_STATIC_ASSERT(
        ATHENA_REALLOCATION_ENABLED == 1,
        "monotonic growth test requires the reallocating implementation");

    counted_upstream upstream;
    ATHENA_ALIGNAS(64) uint8_t initial[64];
    athena::monotonic_buffer_resource resource(
        initial, sizeof(initial), &upstream.callbacks);

    ATHENA_TEST_CHECK(resource.growth_enabled() == 0u);
    ATHENA_TEST_CHECK(resource.enable_growth(1u) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(resource.growth_enabled() != 0u);

    void* first = resource.allocate(32u, 16u);
    ATHENA_TEST_CHECK(first != 0);
    ATHENA_TEST_CHECK(resource.chunk_count() == 1u);
    void* second = resource.allocate(64u, 64u);
    ATHENA_TEST_CHECK(second != 0);
    ATHENA_TEST_CHECK(is_aligned(second, 64u));
    ATHENA_TEST_CHECK(resource.chunk_count() == 2u);
    void* third = resource.allocate(128u, 32u);
    ATHENA_TEST_CHECK(third != 0);
    ATHENA_TEST_CHECK(is_aligned(third, 32u));
    ATHENA_TEST_CHECK(resource.chunk_count() == 3u);
    ATHENA_TEST_CHECK(upstream.allocations == 2u);
    ATHENA_TEST_CHECK(resource.stats().peak_bytes >= 224u);
    ATHENA_TEST_CHECK(resource.enable_growth(0u) == ATHENA_STATUS_SUCCESS);
    ATHENA_TEST_CHECK(resource.allocate(256u, 16u) == 0);

    resource.reset();
    ATHENA_TEST_CHECK(resource.chunk_count() == 1u);
    ATHENA_TEST_CHECK(resource.stats().used_bytes == 0u);
    ATHENA_TEST_CHECK(upstream.deallocations == upstream.allocations);
    ATHENA_TEST_CHECK(resource.allocate(16u, 16u) != 0);

    std::printf("athena monotonic memory smoke: success\n");
    return 0;
}
