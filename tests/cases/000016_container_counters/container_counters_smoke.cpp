#define ATHENA_REALLOCATION_ENABLED 1
#define ATHENA_VECTOR_GENERATIONS_ENABLED 1
#define ATHENA_CONTAINER_COUNTERS_ENABLED 1
#include "athena.h"

#include <cstdio>

#define ATHENA_TEST_CHECK(expression)                                          \
	if (!(expression))                                                         \
	{                                                                          \
		std::printf("container counters check failed at line %d\n", __LINE__); \
		return 1;                                                              \
	}                                                                          \
	else                                                                       \
		((void)0)

int main()
{
	athena::system_memory_resource upstream;
	athena::vector<uint32_t> values(upstream);
	ATHENA_TEST_CHECK(values.counters().enabled == 0u);
	ATHENA_TEST_CHECK(values.counters().peak_size == 0u);
	ATHENA_TEST_CHECK(values.enable_growth(1u) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(values.enable_generations(1u) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(values.enable_counters(1u) == ATHENA_STATUS_SUCCESS);
	for (uint32_t index = 0u; index < 6u; ++index)
	{
		ATHENA_TEST_CHECK(values.push_back(index) == ATHENA_STATUS_SUCCESS);
	}
	ATHENA_TEST_CHECK(values.counters().enabled != 0u);
	ATHENA_TEST_CHECK(values.counters().peak_size == 6u);
	ATHENA_TEST_CHECK(values.counters().invalidations == 0u);
	ATHENA_TEST_CHECK(values.counters().reallocations != 0u);

	const athena::vector_handle removed = values.handle_at(5u);
	values.pop_back();
	ATHENA_TEST_CHECK(values.is_valid(removed) == 0u);
	ATHENA_TEST_CHECK(values.counters().invalidations == 1u);
	ATHENA_TEST_CHECK(values.resize(2u) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(values.counters().invalidations == 4u);
	ATHENA_TEST_CHECK(values.resize(10u) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(values.push_back(42u) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(values.counters().peak_size == 11u);

	ATHENA_TEST_CHECK(values.enable_counters(0u) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(values.counters().enabled == 0u);
	ATHENA_TEST_CHECK(values.counters().invalidations == 0u);
	ATHENA_TEST_CHECK(values.push_back(43u) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(values.enable_counters(1u) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(values.counters().peak_size == 12u);
	ATHENA_TEST_CHECK(values.counters().invalidations == 4u);
	values.reset_counters();
	ATHENA_TEST_CHECK(values.counters().reallocations == 0u);
	ATHENA_TEST_CHECK(values.counters().invalidations == 0u);
	ATHENA_TEST_CHECK(values.counters().peak_size == 12u);
	ATHENA_TEST_CHECK(values.counters().enabled != 0u);
	values.release();
	ATHENA_TEST_CHECK(values.counters().reallocations == 0u);
	ATHENA_TEST_CHECK(values.counters().peak_size == 0u);
	ATHENA_TEST_CHECK(upstream.stats().used_bytes == 0u);

	athena::vector<uint16_t> first(upstream);
	athena::vector<uint16_t> second(upstream);
	ATHENA_TEST_CHECK(first.enable_growth(1u) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(second.enable_growth(1u) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(first.enable_counters(1u) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(second.enable_counters(1u) == ATHENA_STATUS_SUCCESS);
	for (uint16_t index = 0u; index < 3u; ++index)
	{
		ATHENA_TEST_CHECK(first.push_back(index) == ATHENA_STATUS_SUCCESS);
	}
	ATHENA_TEST_CHECK(second.push_back((uint16_t)9u) == ATHENA_STATUS_SUCCESS);
	first.swap(second);
	ATHENA_TEST_CHECK(first.counters().peak_size == 1u);
	ATHENA_TEST_CHECK(second.counters().peak_size == 3u);
	athena::vector<uint16_t> third(std::move(first));
	ATHENA_TEST_CHECK(third.counters().peak_size == 1u);
	ATHENA_TEST_CHECK(first.counters().enabled == 0u);
	second = std::move(third);
	ATHENA_TEST_CHECK(second.counters().peak_size == 1u);
	second.pop_back();
	ATHENA_TEST_CHECK(second.counters().invalidations == 1u);
	first.release();
	second.release();
	third.release();
	ATHENA_TEST_CHECK(upstream.stats().used_bytes == 0u);

	uint16_t external[2];
	athena::vector<uint16_t> fixed(external, 2u);
	ATHENA_TEST_CHECK(fixed.enable_counters(1u) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(fixed.push_back(1u) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(fixed.push_back(2u) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(fixed.push_back(3u) == ATHENA_STATUS_OUT_OF_MEMORY);
	ATHENA_TEST_CHECK(fixed.counters().peak_size == 2u);
	fixed.clear();
	ATHENA_TEST_CHECK(fixed.counters().invalidations == 2u);
	fixed.reset_counters();
	ATHENA_TEST_CHECK(fixed.counters().peak_size == 0u);

	athena::chunked_vector<uint16_t, 2u> chunks(upstream);
	ATHENA_TEST_CHECK(chunks.enable_growth(1u) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(chunks.enable_counters(1u) == ATHENA_STATUS_SUCCESS);
	for (uint16_t index = 0u; index < 5u; ++index)
	{
		ATHENA_TEST_CHECK(chunks.push_back(index) == ATHENA_STATUS_SUCCESS);
	}
	ATHENA_TEST_CHECK(chunks.directory_counters().peak_size == 3u);
	chunks.release_chunks();
	ATHENA_TEST_CHECK(chunks.directory_counters().invalidations == 3u);
	ATHENA_TEST_CHECK(chunks.directory_counters().peak_size == 3u);
	chunks.reset_counters();
	ATHENA_TEST_CHECK(chunks.directory_counters().peak_size == 0u);
	chunks.release();
	ATHENA_TEST_CHECK(upstream.stats().used_bytes == 0u);

	ATHENA_ALIGNAS(16) uint8_t pool_bytes[128];
	athena::pool_resource pool(pool_bytes, sizeof(pool_bytes), 32u);
	void* blocks[4];
	for (uint16_t index = 0u; index < 4u; ++index)
	{
		blocks[index] = pool.allocate(32u, 16u);
		ATHENA_TEST_CHECK(blocks[index] != 0);
	}
	ATHENA_TEST_CHECK(pool.stats().allocations == 4u);
	ATHENA_TEST_CHECK(pool.stats().used_bytes == 128u);
	ATHENA_TEST_CHECK(pool.stats().peak_bytes == 128u);
	ATHENA_TEST_CHECK(pool.allocate(32u, 16u) == 0);
	ATHENA_TEST_CHECK(pool.stats().failures == 1u);
	pool.deallocate(blocks[1], 32u, 16u);
	ATHENA_TEST_CHECK(pool.stats().deallocations == 1u);
	ATHENA_TEST_CHECK(pool.stats().used_bytes == 96u);
	ATHENA_TEST_CHECK(pool.stats().peak_bytes == 128u);
	pool.reset();
	ATHENA_TEST_CHECK(pool.stats().used_bytes == 0u);
	ATHENA_TEST_CHECK(pool.stats().peak_bytes == 128u);
	ATHENA_TEST_CHECK(pool.stats().allocations == 4u);

	std::printf("athena container counters smoke: success\n");
	return 0;
}
