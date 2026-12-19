#define ATHENA_OFFSET_ALLOCATOR_ENABLED 1
#include "athena.h"

#include <cstdio>

#define ATHENA_TEST_CHECK(expression)                                        \
	if (!(expression))                                                       \
	{                                                                        \
		std::printf("offset allocator check failed at line %d\n", __LINE__); \
		return 1;                                                            \
	}                                                                        \
	else                                                                     \
		((void)0)

int main()
{
	athena::system_memory_resource upstream;
	athena::offset_allocator allocator(upstream);
	ATHENA_TEST_CHECK(allocator.init(324u, 4u) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(allocator.metadata_capacity() == 9u);
	ATHENA_TEST_CHECK(allocator.metadata_size() ==
		athena::offset_allocator::metadata_bytes(4u));
	ATHENA_TEST_CHECK(allocator.stats().free_bytes == 324u);
	ATHENA_TEST_CHECK(allocator.largest_free_region() == 324u);
	ATHENA_TEST_CHECK(allocator.validate() != 0u);

	athena::offset_allocation first;
	athena::offset_allocation second;
	athena::offset_allocation third;
	ATHENA_TEST_CHECK(allocator.allocate(255u, first) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(first.offset == 0u);
	ATHENA_TEST_CHECK(allocator.allocation_size(first) == 255u);
	ATHENA_TEST_CHECK(allocator.stats().free_bytes == 69u);
	ATHENA_TEST_CHECK(allocator.largest_free_region() == 69u);
	ATHENA_TEST_CHECK(allocator.allocate(67u, second) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(second.offset == 255u);
	ATHENA_TEST_CHECK(allocator.stats().free_bytes == 2u);
	ATHENA_TEST_CHECK(allocator.validate() != 0u);
	ATHENA_TEST_CHECK(allocator.free(first) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(allocator.largest_free_region() == 255u);
	ATHENA_TEST_CHECK(allocator.free(second) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(allocator.stats().free_bytes == 324u);
	ATHENA_TEST_CHECK(allocator.largest_free_region() == 324u);
	ATHENA_TEST_CHECK(allocator.validate() != 0u);
	ATHENA_TEST_CHECK(allocator.is_valid(second) == 0u);
	ATHENA_TEST_CHECK(allocator.allocation_size(second) == 0u);
	ATHENA_TEST_CHECK(allocator.free(second) == ATHENA_STATUS_INVALID_ARGUMENT);

	ATHENA_TEST_CHECK(allocator.init(34u, 3u) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(allocator.allocate(16u, first) == ATHENA_STATUS_SUCCESS);
	athena::offset_allocation separator;
	ATHENA_TEST_CHECK(
		allocator.allocate(1u, separator) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(allocator.allocate(17u, second) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(allocator.free(second) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(allocator.free(first) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(allocator.allocate(17u, third) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(third.offset == 17u);
	ATHENA_TEST_CHECK(allocator.validate() != 0u);
	ATHENA_TEST_CHECK(allocator.free(separator) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(allocator.free(third) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(allocator.validate() != 0u);

	ATHENA_TEST_CHECK(allocator.init(52u, 6u) == ATHENA_STATUS_SUCCESS);
	athena::offset_allocation slots[6];
	const uint32_t sizes[6] = {16u, 1u, 17u, 1u, 16u, 1u};
	for (uint16_t index = 0u; index < 6u; ++index)
	{
		ATHENA_TEST_CHECK(allocator.allocate(sizes[index], slots[index]) ==
			ATHENA_STATUS_SUCCESS);
	}
	ATHENA_TEST_CHECK(allocator.free(slots[0]) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(allocator.free(slots[2]) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(allocator.free(slots[4]) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(allocator.allocate(17u, third) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(third.offset == 17u);
	ATHENA_TEST_CHECK(allocator.validate() != 0u);
	ATHENA_TEST_CHECK(allocator.allocate(16u, first) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(allocator.allocate(16u, second) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(allocator.validate() != 0u);
	for (uint16_t index = 0u; index < 6u; ++index)
	{
		if ((index & 1u) != 0u)
		{
			ATHENA_TEST_CHECK(
				allocator.free(slots[index]) == ATHENA_STATUS_SUCCESS);
		}
	}
	ATHENA_TEST_CHECK(allocator.free(first) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(allocator.free(second) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(allocator.free(third) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(allocator.stats().free_bytes == 52u);
	ATHENA_TEST_CHECK(allocator.validate() != 0u);

	ATHENA_TEST_CHECK(allocator.init(0xFFFFFFFEu, 1u) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(
		allocator.allocate(0xF0000001u, first) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(allocator.free(first) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(allocator.stats().free_bytes == 0xFFFFFFFEu);
	ATHENA_TEST_CHECK(allocator.validate() != 0u);

	ATHENA_TEST_CHECK(allocator.init(64u, 2u) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(allocator.metadata_capacity() == 5u);
	ATHENA_TEST_CHECK(allocator.allocate(8u, first) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(allocator.allocate(16u, second) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(allocator.stats().active_allocations == 2u);
	ATHENA_TEST_CHECK(allocator.validate() != 0u);
	ATHENA_TEST_CHECK(
		allocator.allocate(1u, third) == ATHENA_STATUS_OUT_OF_MEMORY);
	ATHENA_TEST_CHECK(allocator.free(first) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(allocator.allocate(24u, third) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(third.offset == 24u);
	ATHENA_TEST_CHECK(allocator.validate() != 0u);
	ATHENA_TEST_CHECK(allocator.free(second) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(allocator.free(third) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(allocator.stats().free_bytes == 64u);
	ATHENA_TEST_CHECK(allocator.validate() != 0u);

	ATHENA_TEST_CHECK(allocator.allocate(4u, first) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(allocator.set_enabled(0u) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(
		allocator.allocate(1u, second) == ATHENA_STATUS_INVALID_STATE);
	ATHENA_TEST_CHECK(allocator.free(first) == ATHENA_STATUS_INVALID_STATE);
	ATHENA_TEST_CHECK(allocator.is_valid(first) != 0u);
	ATHENA_TEST_CHECK(allocator.set_enabled(1u) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(allocator.free(first) == ATHENA_STATUS_SUCCESS);
	const uint32_t metadata_size = allocator.metadata_size();
	allocator.clear();
	ATHENA_TEST_CHECK(allocator.metadata_size() == metadata_size);
	ATHENA_TEST_CHECK(allocator.stats().free_bytes == 64u);
	ATHENA_TEST_CHECK(allocator.validate() != 0u);
	ATHENA_TEST_CHECK(
		allocator.allocate(0u, first) == ATHENA_STATUS_INVALID_ARGUMENT);
	ATHENA_TEST_CHECK(first.metadata == (uint16_t)ATHENA_INVALID_ID16);
	ATHENA_TEST_CHECK(
		allocator.allocate(65u, first) == ATHENA_STATUS_OUT_OF_MEMORY);
	ATHENA_TEST_CHECK(allocator.init(0u, 1u) == ATHENA_STATUS_INVALID_ARGUMENT);
	ATHENA_TEST_CHECK(allocator.init(1u, 0u) == ATHENA_STATUS_INVALID_ARGUMENT);
	ATHENA_TEST_CHECK(
		allocator.init(1u, 32768u) == ATHENA_STATUS_INVALID_ARGUMENT);

	ATHENA_TEST_CHECK(allocator.init(128u, 4u) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(allocator.allocate(32u, first) == ATHENA_STATUS_SUCCESS);
	athena::offset_allocator moved(std::move(allocator));
	ATHENA_TEST_CHECK(moved.is_valid(first) != 0u);
	ATHENA_TEST_CHECK(allocator.enabled() == 0u);
	ATHENA_TEST_CHECK(
		allocator.allocate(1u, second) == ATHENA_STATUS_INVALID_STATE);
	athena::offset_allocator assigned(upstream);
	ATHENA_TEST_CHECK(assigned.init(16u, 1u) == ATHENA_STATUS_SUCCESS);
	assigned = std::move(moved);
	ATHENA_TEST_CHECK(assigned.is_valid(first) != 0u);
	ATHENA_TEST_CHECK(moved.enabled() == 0u);
	ATHENA_TEST_CHECK(assigned.free(first) == ATHENA_STATUS_SUCCESS);
	assigned.release();
	moved.release();
	allocator.release();
	ATHENA_TEST_CHECK(upstream.stats().used_bytes == 0u);

	ATHENA_ALIGNAS(16) uint8_t fixed_bytes[64];
	athena::fixed_buffer_resource fixed_resource(
		fixed_bytes, sizeof(fixed_bytes));
	athena::offset_allocator fixed_allocator(fixed_resource);
	ATHENA_TEST_CHECK(
		fixed_allocator.init(1024u, 16u) == ATHENA_STATUS_OUT_OF_MEMORY);
	ATHENA_TEST_CHECK(fixed_allocator.enabled() == 0u);
	ATHENA_TEST_CHECK(fixed_resource.stats().used_bytes == 0u);
	ATHENA_TEST_CHECK(fixed_resource.stats().failures != 0u);

	std::printf("athena offset allocator smoke: success\n");
	return 0;
}
