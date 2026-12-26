#define ATHENA_REALLOCATION_ENABLED 1
#include "athena.h"

#include <cstdio>

#define ATHENA_TEST_CHECK(expression)                                      \
	if (!(expression))                                                     \
	{                                                                      \
		std::printf("chunked vector check failed at line %d\n", __LINE__); \
		return 1;                                                          \
	}                                                                      \
	else                                                                   \
		((void)0)

namespace
{
	struct test_item
	{
		test_item() : alive(0), value(0u) {}
		test_item(uint32_t* counter, uint16_t item_value) :
			alive(counter), value(item_value)
		{
			++(*alive);
		}
		test_item(const test_item& other) :
			alive(other.alive), value(other.value)
		{
			if (alive != 0)
			{
				++(*alive);
			}
		}
		test_item(test_item&& other) : alive(other.alive), value(other.value)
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
		uint16_t value;
	};
} // namespace

int main()
{
	ATHENA_STATIC_ASSERT(sizeof(athena::chunked_index) == 4u,
		"chunk addresses must contain two 16-bit indices");

	athena::system_memory_resource upstream;
	athena::chunked_vector<uint32_t, 4u> values(upstream);
	ATHENA_TEST_CHECK(values.push_back(1u) == ATHENA_STATUS_OUT_OF_MEMORY);
	ATHENA_TEST_CHECK(values.enable_growth(1u) == ATHENA_STATUS_SUCCESS);
	for (uint32_t index = 0u; index < 4u; ++index)
	{
		ATHENA_TEST_CHECK(values.push_back(index) == ATHENA_STATUS_SUCCESS);
	}
	const uint32_t* stable_first_chunk = values.chunk_data(0u);
	for (uint32_t index = 4u; index < 18u; ++index)
	{
		ATHENA_TEST_CHECK(values.push_back(index) == ATHENA_STATUS_SUCCESS);
	}
	ATHENA_TEST_CHECK(values.chunk_data(0u) == stable_first_chunk);
	ATHENA_TEST_CHECK(values.size() == 18u);
	ATHENA_TEST_CHECK(values.chunk_count() == 5u);
	ATHENA_TEST_CHECK(values.chunk_allocation_count() == 5u);
	ATHENA_TEST_CHECK(values.directory_capacity() >= 5u);
	ATHENA_TEST_CHECK(values.chunk_size(0u) == values.chunk_capacity());
	ATHENA_TEST_CHECK(values.chunk_size(4u) == 2u);
	ATHENA_TEST_CHECK(values.size() == 18u);
	ATHENA_TEST_CHECK(values.back_index().chunk == 4u);
	ATHENA_TEST_CHECK(values.back_index().element == 1u);
	ATHENA_TEST_CHECK(values.chunk_data(0u)[0] == 0u);
	ATHENA_TEST_CHECK(values.chunk_data(4u)[1] == 17u);
	for (uint16_t chunk = 0u; chunk < values.chunk_count(); ++chunk)
	{
		for (uint16_t element = 0u; element < values.chunk_size(chunk);
			++element)
		{
			athena::chunked_index position;
			position.chunk = chunk;
			position.element = element;
			ATHENA_TEST_CHECK(
				values[position] == (uint32_t)chunk * 4u + element);
		}
	}
	athena::chunked_index invalid = values.back_index();
	invalid.element = (uint16_t)ATHENA_INVALID_ID16;
	ATHENA_TEST_CHECK(values.get(invalid) == 0);

	ATHENA_TEST_CHECK(values.push_back(18u) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(values.push_back(19u) == ATHENA_STATUS_SUCCESS);
	uint32_t external[4];
	ATHENA_TEST_CHECK(values.attach_chunk(external) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(values.push_back(20u) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(values.chunk_count() == 6u);
	ATHENA_TEST_CHECK(values.chunk_allocation_count() == 5u);
	ATHENA_TEST_CHECK(values.owns_chunk(5u) == 0u);
	ATHENA_TEST_CHECK(values.chunk_data(5u) == external && external[0] == 20u);
	values.pop_back();
	ATHENA_TEST_CHECK(values.size() == 20u);
	ATHENA_TEST_CHECK(values.back_index().chunk == 4u);
	values.clear();
	ATHENA_TEST_CHECK(values.size() == 0u);
	ATHENA_TEST_CHECK(values.empty() != 0u && values.chunk_count() == 6u);
	ATHENA_TEST_CHECK(values.push_back(200u) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(values.chunk_allocation_count() == 5u);
	ATHENA_TEST_CHECK(values.back_index().chunk == 0u);
	ATHENA_TEST_CHECK(stable_first_chunk[0] == 200u);
	values.clear();
	values.release_chunks();
	ATHENA_TEST_CHECK(values.chunk_count() == 0u);
	ATHENA_TEST_CHECK(values.chunk_allocation_count() == 0u);
	ATHENA_TEST_CHECK(upstream.stats().used_bytes != 0u);
	values.release();
	ATHENA_TEST_CHECK(upstream.stats().used_bytes == 0u);
	{
		athena::chunked_vector<uint32_t, 4u> sized(upstream);
		ATHENA_TEST_CHECK(sized.enable_growth(1u) == ATHENA_STATUS_SUCCESS);
		for (uint32_t index = 0u; index < 3u; ++index)
			ATHENA_TEST_CHECK(sized.push_back(index) == ATHENA_STATUS_SUCCESS);
		ATHENA_TEST_CHECK(sized.resize(6u) == ATHENA_STATUS_SUCCESS);
		ATHENA_TEST_CHECK(sized.size() == 6u && sized.chunk_count() == 2u &&
			sized.chunk_size(1u) == 2u && sized.chunk_data(1u)[0] == 0u &&
			sized.chunk_data(1u)[1] == 0u);
		ATHENA_TEST_CHECK(sized.resize(4u) == ATHENA_STATUS_SUCCESS);
		ATHENA_TEST_CHECK(sized.size() == 4u && sized.chunk_size(1u) == 0u);
		ATHENA_TEST_CHECK(sized.resize(0u) == ATHENA_STATUS_SUCCESS && sized.empty() != 0u);
		sized.release();
		ATHENA_TEST_CHECK(upstream.stats().used_bytes == 0u);
	}

	uint32_t alive = 0u;
	{
		athena::chunked_vector<test_item, 2u> objects(upstream);
		ATHENA_TEST_CHECK(objects.enable_growth(1u) == ATHENA_STATUS_SUCCESS);
		for (uint16_t index = 0u; index < 5u; ++index)
		{
			ATHENA_TEST_CHECK(
				objects.emplace_back(&alive, index) == ATHENA_STATUS_SUCCESS);
		}
		ATHENA_TEST_CHECK(alive == 5u && objects.chunk_count() == 3u);
		athena::chunked_vector<test_item, 2u> moved(std::move(objects));
		ATHENA_TEST_CHECK(objects.chunk_count() == 0u);
		ATHENA_TEST_CHECK(moved.chunk_allocation_count() == 3u);
		moved.pop_back();
		ATHENA_TEST_CHECK(alive == 4u && moved.size() == 4u);
		ATHENA_TEST_CHECK(moved.resize(1u) == ATHENA_STATUS_SUCCESS);
		ATHENA_TEST_CHECK(alive == 1u && moved.size() == 1u);
		ATHENA_TEST_CHECK(moved.resize(3u) == ATHENA_STATUS_SUCCESS);
		ATHENA_TEST_CHECK(alive == 1u && moved.size() == 3u);
		moved.release_chunks();
		ATHENA_TEST_CHECK(alive == 0u);
		objects = std::move(moved);
		ATHENA_TEST_CHECK(objects.emplace_back(&alive, (uint16_t)7u) ==
						  ATHENA_STATUS_SUCCESS);
		ATHENA_TEST_CHECK(alive == 1u);
		objects.release();
		ATHENA_TEST_CHECK(alive == 0u);
	}
	ATHENA_TEST_CHECK(upstream.stats().used_bytes == 0u);

	std::printf("athena chunked vector smoke: success\n");
	return 0;
}
