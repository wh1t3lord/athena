#define ATHENA_FEATURES_DEFAULT 0
#include "athena.h"

#include <cstdio>

#define ATHENA_TEST_CHECK(expression)                                    \
	if (!(expression))                                                   \
	{                                                                    \
		std::printf("inplace/span check failed at line %d\n", __LINE__); \
		return 1;                                                        \
	}                                                                    \
	else                                                                 \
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

	struct ATHENA_ALIGNAS(16) aligned_item
	{
		uint8_t bytes[16];
	};
} // namespace

int main()
{
	ATHENA_STATIC_ASSERT(ATHENA_REALLOCATION_ENABLED == 0,
		"inline storage must work without reallocation support");
	typedef athena::inplace_vector<aligned_item, 2u> aligned_vector;
	ATHENA_STATIC_ASSERT(ATHENA_ALIGNOF(aligned_vector) >= 16u,
		"inline storage must preserve element alignment");

	athena::inplace_vector<uint16_t, 4u> values;
	ATHENA_TEST_CHECK(values.capacity() == 4u && values.empty() != 0u);
	ATHENA_TEST_CHECK(values.push_back(10u) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(values.push_back(20u) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(
		values.emplace_back((uint16_t)30u) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(values.push_back(40u) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(values.push_back(50u) == ATHENA_STATUS_OUT_OF_MEMORY);
	ATHENA_TEST_CHECK(values.resize(2u) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(values.resize(5u) == ATHENA_STATUS_OUT_OF_MEMORY);
	ATHENA_TEST_CHECK(values.size() == 2u && values.back() == 20u);

	athena::inplace_vector<uint16_t, 4u> other;
	ATHENA_TEST_CHECK(other.push_back(90u) == ATHENA_STATUS_SUCCESS);
	values.swap(other);
	ATHENA_TEST_CHECK(values.size() == 1u && values[0] == 90u);
	ATHENA_TEST_CHECK(other.size() == 2u && other[0] == 10u && other[1] == 20u);
	other = std::move(values);
	ATHENA_TEST_CHECK(other.size() == 1u && other[0] == 90u);
	ATHENA_TEST_CHECK(values.empty() != 0u);

	aligned_vector aligned;
	ATHENA_TEST_CHECK(((uintptr_t)aligned.data() & 15u) == 0u);

	uint16_t elements[6] = {1u, 2u, 3u, 4u, 5u, 6u};
	athena::span<uint16_t> view = athena::make_span(elements);
	athena::span<const uint16_t> read_only(view);
	ATHENA_TEST_CHECK(view.size() == 6u && view.size_bytes() == 12u);
	ATHENA_TEST_CHECK(read_only.data() == elements && read_only.back() == 6u);
	ATHENA_TEST_CHECK(view.subspan(1u, 3u).size() == 3u);
	ATHENA_TEST_CHECK(view.subspan(1u, 3u)[2] == 4u);
	ATHENA_TEST_CHECK(view.last(2u)[0] == 5u);
	ATHENA_TEST_CHECK(view.first(100u).size() == 6u);
	ATHENA_TEST_CHECK(view.subspan(6u).empty() != 0u);
	ATHENA_TEST_CHECK(athena::span<uint16_t>(0, 12u).empty() != 0u);

	uint16_t external_storage[3];
	athena::vector<uint16_t> dynamic_view_source(external_storage, 3u);
	ATHENA_TEST_CHECK(
		dynamic_view_source.push_back(7u) == ATHENA_STATUS_SUCCESS);
	athena::span<const uint16_t> vector_view(dynamic_view_source);
	ATHENA_TEST_CHECK(vector_view.size() == 1u && vector_view[0] == 7u);
	athena::vector<uint16_t> empty_vector;
	athena::span<const uint16_t> empty_view(empty_vector);
	ATHENA_TEST_CHECK(empty_view.begin() == empty_view.end());

	athena::chunked_index invalid;
	invalid.chunk = (uint16_t)ATHENA_INVALID_ID16;
	invalid.element = (uint16_t)ATHENA_INVALID_ID16;
	athena::chunked_vector<uint16_t, 3u>::chunk directory[2];
	uint16_t first_chunk[3];
	uint16_t second_chunk[3];
	athena::chunked_vector<uint16_t, 3u> chunks(directory, 2u);
	ATHENA_TEST_CHECK(chunks.empty() != 0u);
	ATHENA_TEST_CHECK(chunks.enable_growth(1u) == ATHENA_STATUS_NOT_COMPILED);
	ATHENA_TEST_CHECK(chunks.allocate_chunk() == ATHENA_STATUS_OUT_OF_MEMORY);
	ATHENA_TEST_CHECK(chunks.attach_chunk(0) == ATHENA_STATUS_INVALID_ARGUMENT);
	ATHENA_TEST_CHECK(chunks.back_index().chunk == invalid.chunk);
	ATHENA_TEST_CHECK(chunks.get(invalid) == 0);
	ATHENA_TEST_CHECK(
		chunks.attach_chunk(first_chunk) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(
		chunks.attach_chunk(second_chunk) == ATHENA_STATUS_SUCCESS);
	for (uint16_t index = 0u; index < 6u; ++index)
	{
		ATHENA_TEST_CHECK(chunks.push_back(index) == ATHENA_STATUS_SUCCESS);
	}
	ATHENA_TEST_CHECK(chunks.push_back(6u) == ATHENA_STATUS_OUT_OF_MEMORY);
	ATHENA_TEST_CHECK(
		chunks.chunk_count() == 2u && chunks.chunk_size(1u) == 3u);
	ATHENA_TEST_CHECK(chunks.chunk_span(1u)[2] == 5u);
	ATHENA_TEST_CHECK(chunks.back_index().chunk == 1u);
	ATHENA_TEST_CHECK(chunks.back_index().element == 2u);
	ATHENA_TEST_CHECK(chunks.owns_chunk(0u) == 0u);
	chunks.pop_back();
	ATHENA_TEST_CHECK(chunks.back_index().element == 1u);
	chunks.clear();
	ATHENA_TEST_CHECK(chunks.empty() != 0u && chunks.chunk_count() == 2u);
	ATHENA_TEST_CHECK(chunks.push_back(9u) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(chunks.chunk_data(0u)[0] == 9u);
	chunks.clear();
	chunks.release_chunks();
	ATHENA_TEST_CHECK(
		chunks.chunk_count() == 0u && chunks.directory_capacity() == 2u);
	chunks.release();

	uint32_t alive = 0u;
	{
		athena::inplace_vector<test_item, 4u> objects;
		ATHENA_TEST_CHECK(objects.emplace_back(&alive, (uint16_t)11u) ==
			ATHENA_STATUS_SUCCESS);
		ATHENA_TEST_CHECK(objects.emplace_back(&alive, (uint16_t)22u) ==
			ATHENA_STATUS_SUCCESS);
		ATHENA_TEST_CHECK(alive == 2u);
		athena::inplace_vector<test_item, 4u> copied(objects);
		ATHENA_TEST_CHECK(alive == 4u && copied[1].value == 22u);
		athena::inplace_vector<test_item, 4u> moved(std::move(copied));
		ATHENA_TEST_CHECK(alive == 4u && copied.empty() != 0u);
		copied = moved;
		ATHENA_TEST_CHECK(alive == 6u);
		moved.clear();
		ATHENA_TEST_CHECK(alive == 4u);
	}
	ATHENA_TEST_CHECK(alive == 0u);

	std::printf("athena inplace/span smoke: success\n");
	return 0;
}
