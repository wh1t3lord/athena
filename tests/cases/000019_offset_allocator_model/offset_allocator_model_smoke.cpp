#define ATHENA_OFFSET_ALLOCATOR_ENABLED 1
#include "athena.h"

#include <cstdio>

#define ATHENA_TEST_CHECK(expression)                                    \
	if (!(expression))                                                   \
	{                                                                    \
		std::printf("offset model check failed at line %d\n", __LINE__); \
		return 1;                                                        \
	}                                                                    \
	else                                                                 \
		((void)0)

namespace
{
	struct model_slot
	{
		athena::offset_allocation allocation;
		uint32_t size;
		uint8_t active;
	};

	uint32_t next_random(uint32_t& state)
	{
		state ^= state << 13;
		state ^= state >> 17;
		state ^= state << 5;
		return state;
	}

	uint32_t model_largest_gap(const model_slot* slots, uint32_t capacity)
	{
		athena::offset_allocation ordered[32];
		uint16_t count = 0u;
		for (uint16_t index = 0u; index < 32u; ++index)
		{
			if (slots[index].active != 0u)
			{
				ordered[count] = slots[index].allocation;
				++count;
			}
		}
		for (uint16_t index = 1u; index < count; ++index)
		{
			athena::offset_allocation value = ordered[index];
			uint16_t position = index;
			while ((position != 0u) &&
				(ordered[position - 1u].offset > value.offset))
			{
				ordered[position] = ordered[position - 1u];
				--position;
			}
			ordered[position] = value;
		}
		uint32_t previous = 0u;
		uint32_t largest = 0u;
		for (uint16_t index = 0u; index < count; ++index)
		{
			const uint32_t gap = ordered[index].offset - previous;
			if (gap > largest)
			{
				largest = gap;
			}
			for (uint16_t slot = 0u; slot < 32u; ++slot)
			{
				if ((slots[slot].active != 0u) &&
					(slots[slot].allocation.offset == ordered[index].offset))
				{
					previous = ordered[index].offset + slots[slot].size;
					break;
				}
			}
		}
		const uint32_t tail = capacity - previous;
		return tail > largest ? tail : largest;
	}

	uint32_t model_used_bytes(const model_slot* slots)
	{
		uint32_t result = 0u;
		for (uint16_t index = 0u; index < 32u; ++index)
		{
			if (slots[index].active != 0u)
			{
				result += slots[index].size;
			}
		}
		return result;
	}
} // namespace

int main()
{
	const uint32_t capacity = 8192u;
	athena::system_memory_resource upstream;
	athena::offset_allocator allocator(upstream);
	ATHENA_TEST_CHECK(allocator.init(capacity, 32u) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(allocator.metadata_capacity() == 65u);
	model_slot slots[32] = {};
	uint16_t live = 0u;
	uint32_t random = 0x9E3779B9u;
	uint32_t allocations = 0u;
	uint32_t deallocations = 0u;
	uint32_t failures = 0u;
	uint32_t peak = 0u;

	for (uint16_t iteration = 0u; iteration < 4096u; ++iteration)
	{
		const uint32_t sample = next_random(random);
		if ((sample & 3u) != 0u)
		{
			uint16_t slot = (uint16_t)(sample & 31u);
			while ((slot < 32u) && (slots[slot].active != 0u))
			{
				++slot;
			}
			if (slot < 32u)
			{
				const uint32_t bytes = (next_random(random) & 511u) + 1u;
				athena::offset_allocation allocation;
				const athena_status_t status =
					allocator.allocate(bytes, allocation);
				if (status == ATHENA_STATUS_SUCCESS)
				{
					ATHENA_TEST_CHECK(allocation.offset + bytes <= capacity);
					ATHENA_TEST_CHECK(allocator.is_valid(allocation) != 0u);
					ATHENA_TEST_CHECK(
						allocator.allocation_size(allocation) == bytes);
					for (uint16_t other = 0u; other < 32u; ++other)
					{
						if ((slots[other].active != 0u) && (other != slot))
						{
							const uint32_t other_begin =
								slots[other].allocation.offset;
							const uint32_t other_end =
								other_begin + slots[other].size;
							ATHENA_TEST_CHECK(
								(allocation.offset + bytes <= other_begin) ||
								(allocation.offset >= other_end));
						}
					}
					slots[slot].allocation = allocation;
					slots[slot].size = bytes;
					slots[slot].active = 1u;
					++live;
					++allocations;
				}
				else
				{
					ATHENA_TEST_CHECK(status == ATHENA_STATUS_OUT_OF_MEMORY);
					ATHENA_TEST_CHECK((live == 32u) ||
						(model_largest_gap(slots, capacity) < bytes));
					++failures;
				}
			}
		}
		else
		{
			uint16_t slot = (uint16_t)(sample & 31u);
			uint16_t steps = 0u;
			while ((steps < 32u) && (slots[slot].active == 0u))
			{
				slot = (uint16_t)((slot + 1u) & 31u);
				++steps;
			}
			if (steps < 32u)
			{
				ATHENA_TEST_CHECK(allocator.free(slots[slot].allocation) ==
					ATHENA_STATUS_SUCCESS);
				ATHENA_TEST_CHECK(
					allocator.is_valid(slots[slot].allocation) == 0u);
				slots[slot].active = 0u;
				--live;
				++deallocations;
			}
		}
		const uint32_t used = model_used_bytes(slots);
		if (used > peak)
		{
			peak = used;
		}
		ATHENA_TEST_CHECK(allocator.stats().active_allocations == live);
		ATHENA_TEST_CHECK(allocator.stats().allocated_bytes == used);
		ATHENA_TEST_CHECK(allocator.stats().free_bytes == capacity - used);
		ATHENA_TEST_CHECK(allocator.stats().peak_allocated_bytes == peak);
		ATHENA_TEST_CHECK(allocator.largest_free_region() ==
			model_largest_gap(slots, capacity));
		ATHENA_TEST_CHECK(allocator.validate() != 0u);
	}

	for (uint16_t index = 0u; index < 32u; ++index)
	{
		if (slots[index].active != 0u)
		{
			ATHENA_TEST_CHECK(allocator.free(slots[index].allocation) ==
				ATHENA_STATUS_SUCCESS);
			++deallocations;
		}
	}
	ATHENA_TEST_CHECK(allocator.stats().free_bytes == capacity);
	ATHENA_TEST_CHECK(allocator.stats().allocations == allocations);
	ATHENA_TEST_CHECK(allocator.stats().deallocations == deallocations);
	ATHENA_TEST_CHECK(allocator.stats().failures == failures);
	ATHENA_TEST_CHECK(allocator.stats().active_allocations == 0u);
	ATHENA_TEST_CHECK(allocator.largest_free_region() == capacity);
	ATHENA_TEST_CHECK(allocator.validate() != 0u);

	allocator.release();
	ATHENA_TEST_CHECK(upstream.stats().used_bytes == 0u);
	std::printf("athena offset allocator model smoke: success\n");
	return 0;
}
