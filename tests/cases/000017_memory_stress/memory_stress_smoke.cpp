#define ATHENA_REALLOCATION_ENABLED 1
#define ATHENA_VECTOR_GENERATIONS_ENABLED 1
#define ATHENA_CONTAINER_COUNTERS_ENABLED 1
#include "athena.h"

#include <cstdio>

#define ATHENA_TEST_CHECK(expression)                                     \
	if (!(expression))                                                    \
	{                                                                     \
		std::printf("memory stress check failed at line %d\n", __LINE__); \
		return 1;                                                         \
	}                                                                     \
	else                                                                  \
		((void)0)

namespace
{
	struct random_state
	{
		uint32_t value;
	};

	uint32_t next_random(random_state& state)
	{
		state.value ^= state.value << 13;
		state.value ^= state.value >> 17;
		state.value ^= state.value << 5;
		return state.value;
	}
} // namespace

int main()
{
	ATHENA_ALIGNAS(16) uint8_t pool_bytes[256];
	athena::pool_resource pool(pool_bytes, sizeof(pool_bytes), 32u);
	void* blocks[8] = {0, 0, 0, 0, 0, 0, 0, 0};
	uint16_t block_count = 0u;
	for (uint16_t index = 0u; index < 8u; ++index)
	{
		blocks[index] = pool.allocate(32u, 16u);
		ATHENA_TEST_CHECK(blocks[index] != 0);
		++block_count;
	}
	ATHENA_TEST_CHECK(pool.allocate(32u, 16u) == 0);
	ATHENA_TEST_CHECK(pool.free_count() == 0u);
	ATHENA_TEST_CHECK(pool.stats().failures == 1u);
	ATHENA_TEST_CHECK(pool.stats().peak_bytes == 256u);

	random_state random = {0x6D2B79F5u};
	for (uint16_t iteration = 0u; iteration < 2048u; ++iteration)
	{
		const uint16_t index = (uint16_t)(next_random(random) & 7u);
		if (blocks[index] != 0)
		{
			pool.deallocate(blocks[index], 32u, 16u);
			blocks[index] = 0;
			--block_count;
		}
		else
		{
			void* pointer = pool.allocate(32u, 16u);
			if (pointer != 0)
			{
				ATHENA_TEST_CHECK(((uintptr_t)pointer & 15u) == 0u);
				blocks[index] = pointer;
				++block_count;
			}
			else
			{
				ATHENA_TEST_CHECK(block_count == 8u);
			}
		}
		ATHENA_TEST_CHECK(pool.free_count() == (uint16_t)(8u - block_count));
		ATHENA_TEST_CHECK(
			pool.stats().used_bytes == (uint32_t)block_count * 32u);
		ATHENA_TEST_CHECK(pool.stats().peak_bytes == 256u);
	}
	for (uint16_t index = 0u; index < 8u; ++index)
	{
		if (blocks[index] != 0)
		{
			pool.deallocate(blocks[index], 32u, 16u);
		}
	}
	ATHENA_TEST_CHECK(pool.stats().used_bytes == 0u);
	ATHENA_TEST_CHECK(pool.stats().allocations == pool.stats().deallocations);
	ATHENA_TEST_CHECK(pool.free_count() == 8u);

	athena::system_memory_resource upstream;
	athena::vector<uint16_t> values(upstream);
	ATHENA_TEST_CHECK(values.enable_growth(1u) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(values.enable_generations(1u) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(values.enable_counters(1u) == ATHENA_STATUS_SUCCESS);
	uint16_t model[96];
	uint16_t model_size = 0u;
	for (uint16_t iteration = 0u; iteration < 4096u; ++iteration)
	{
		const uint32_t sample = next_random(random);
		if ((model_size < 96u) && ((model_size == 0u) || ((sample & 3u) != 0u)))
		{
			const uint16_t value = (uint16_t)(sample >> 16);
			ATHENA_TEST_CHECK(values.push_back(value) == ATHENA_STATUS_SUCCESS);
			model[model_size] = value;
			++model_size;
		}
		else if (model_size != 0u)
		{
			const athena::vector_handle removed =
				values.handle_at(model_size - 1u);
			values.pop_back();
			--model_size;
			ATHENA_TEST_CHECK(values.is_valid(removed) == 0u);
		}
		if (((iteration & 127u) == 127u) && (model_size > 2u))
		{
			model_size = (uint16_t)(model_size / 2u);
			ATHENA_TEST_CHECK(
				values.resize(model_size) == ATHENA_STATUS_SUCCESS);
		}
		ATHENA_TEST_CHECK(values.size() == model_size);
		if ((iteration & 31u) == 0u)
		{
			for (uint16_t index = 0u; index < model_size; ++index)
			{
				ATHENA_TEST_CHECK(values[index] == model[index]);
			}
		}
	}
	for (uint16_t index = 0u; index < model_size; ++index)
	{
		ATHENA_TEST_CHECK(values[index] == model[index]);
	}
	ATHENA_TEST_CHECK(values.counters().invalidations != 0u);
	ATHENA_TEST_CHECK(values.counters().peak_size != 0u);
	values.clear();
	values.release();
	ATHENA_TEST_CHECK(upstream.stats().used_bytes == 0u);

	ATHENA_ALIGNAS(16) uint8_t fixed_bytes[512];
	athena::fixed_buffer_resource fixed_resource(
		fixed_bytes, sizeof(fixed_bytes));
	athena::vector<uint32_t> fixed_vector(fixed_resource);
	ATHENA_TEST_CHECK(fixed_vector.enable_growth(1u) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(
		fixed_vector.enable_counters(1u) == ATHENA_STATUS_SUCCESS);
	for (uint32_t index = 0u; index < 128u; ++index)
	{
		if (fixed_vector.push_back(index) != ATHENA_STATUS_SUCCESS)
		{
			break;
		}
	}
	const uint16_t retained_size = fixed_vector.size();
	ATHENA_TEST_CHECK(retained_size < 128u);
	ATHENA_TEST_CHECK(
		fixed_vector.push_back(999u) == ATHENA_STATUS_OUT_OF_MEMORY);
	ATHENA_TEST_CHECK(fixed_vector.size() == retained_size);
	ATHENA_TEST_CHECK(fixed_vector.counters().peak_size == retained_size);
	ATHENA_TEST_CHECK(fixed_resource.stats().failures != 0u);
	ATHENA_TEST_CHECK(fixed_resource.stats().peak_bytes <= sizeof(fixed_bytes));
	fixed_vector.release();
	fixed_resource.reset();
	ATHENA_TEST_CHECK(fixed_resource.stats().used_bytes == 0u);

	athena::system_memory_resource first_upstream;
	athena::system_memory_resource second_upstream;
	athena::vector<uint16_t> first(first_upstream);
	athena::vector<uint16_t> second(second_upstream);
	ATHENA_TEST_CHECK(first.enable_growth(1u) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(second.enable_growth(1u) == ATHENA_STATUS_SUCCESS);
	for (uint16_t index = 0u; index < 8u; ++index)
	{
		ATHENA_TEST_CHECK(first.push_back(index) == ATHENA_STATUS_SUCCESS);
	}
	for (uint16_t index = 0u; index < 2u; ++index)
	{
		ATHENA_TEST_CHECK(second.push_back(index) == ATHENA_STATUS_SUCCESS);
	}
	ATHENA_TEST_CHECK(first.data() != second.data());
	ATHENA_TEST_CHECK(first_upstream.stats().peak_bytes == 24u);
	ATHENA_TEST_CHECK(second_upstream.stats().peak_bytes == 8u);
	ATHENA_TEST_CHECK(first_upstream.allocate(0u, 16u) == 0);
	ATHENA_TEST_CHECK(first_upstream.stats().failures == 1u);
	ATHENA_TEST_CHECK(second_upstream.stats().failures == 0u);
	first.release();
	ATHENA_TEST_CHECK(first_upstream.stats().used_bytes == 0u);
	ATHENA_TEST_CHECK(second_upstream.stats().used_bytes != 0u);
	second.release();
	ATHENA_TEST_CHECK(second_upstream.stats().used_bytes == 0u);

	std::printf("athena memory stress smoke: success\n");
	return 0;
}
