#include "athena.h"

#include <atomic>
#include <cstdio>
#include <cstring>
#if defined(_MSC_VER) && (_MSC_VER < 1900)
	#include <windows.h>
#else
	#include <thread>
#endif

#define ATHENA_TEST_CHECK(expression)                                  \
	if (!(expression))                                                 \
	{                                                                  \
		std::printf("CPU stream check failed at line %d\n", __LINE__); \
		return 1;                                                      \
	}                                                                  \
	else                                                               \
		((void)0)

namespace
{
	struct io_state
	{
		io_state() :
			stream(0), reads(0u), entered(0), finish(0), fail_resource(13u)
		{
		}

		athena_cpu_stream_t* stream;
		std::atomic<unsigned> reads;
		std::atomic<int> entered;
		std::atomic<int> finish;
		uint16_t fail_resource;
	};

	void yield_worker();

	athena_status_t read_callback(void* user_data, uint16_t resource_id,
		uint32_t, void* destination, uint32_t bytes)
	{
		io_state* state = (io_state*)user_data;
		if (resource_id == 99u)
		{
			state->entered.store(1);
			while (state->finish.load() == 0)
			{
				yield_worker();
			}
		}
		std::memset(destination, (int)(resource_id & 0xFFu), bytes);
		++state->reads;
		return resource_id == state->fail_resource
			? (athena_status_t)ATHENA_STATUS_IO_ERROR
			: (athena_status_t)ATHENA_STATUS_SUCCESS;
	}

	void pump_one(athena_cpu_stream_t* stream)
	{
		uint16_t completed = 0u;
		(void)athena_cpu_stream_pump_io(stream, 1u, &completed);
	}

#if defined(_MSC_VER) && (_MSC_VER < 1900)
	typedef HANDLE worker_t;

	void yield_worker()
	{
		SwitchToThread();
	}

	DWORD WINAPI pump_one_win32(void* data)
	{
		pump_one((athena_cpu_stream_t*)data);
		return 0u;
	}

	worker_t start_worker(athena_cpu_stream_t* stream)
	{
		return CreateThread(0, 0, pump_one_win32, stream, 0, 0);
	}

	uint8_t join_worker(worker_t worker)
	{
		const DWORD result = WaitForSingleObject(worker, INFINITE);
		CloseHandle(worker);
		return result == WAIT_OBJECT_0 ? 1u : 0u;
	}
#else
	typedef std::thread worker_t;

	void yield_worker()
	{
		std::this_thread::yield();
	}

	worker_t start_worker(athena_cpu_stream_t* stream)
	{
		return worker_t(pump_one, stream);
	}

	uint8_t join_worker(worker_t& worker)
	{
		worker.join();
		return 1u;
	}
#endif
} // namespace

int main()
{
	ATHENA_ALIGNAS(16) uint8_t memory[16384];
	athena_cpu_stream_config_t config;
	memset(&config, 0, sizeof(config));
	config.struct_size = (uint16_t)sizeof(config);
	config.struct_version = (uint16_t)ATHENA_CPU_STREAM_CONFIG_VERSION;
	config.slot_count = 2u;
	config.max_requests = 4u;
	config.slot_bytes = 64u;
	config.scratch_bytes = 32u;
	config.runtime_flags = ATHENA_STREAM_RUNTIME_CPU;

	uint32_t layout_bytes = 0u;
	uint16_t alignment = 0u;
	ATHENA_TEST_CHECK(athena_cpu_stream_layout(&config, &layout_bytes,
						  &alignment) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(layout_bytes <= sizeof(memory));
	ATHENA_TEST_CHECK(alignment == 16u);
	io_state io;
	athena_cpu_stream_t stream;
	ATHENA_TEST_CHECK(
		athena_cpu_stream_init(&stream, memory, sizeof(memory), &config,
			read_callback, &io) == ATHENA_STATUS_SUCCESS);
	io.stream = &stream;
	ATHENA_TEST_CHECK(stream.state_bytes == layout_bytes);
	ATHENA_TEST_CHECK(
		athena_cpu_stream_set_enabled(&stream, 0u) == ATHENA_STATUS_SUCCESS);
	athena_cpu_stream_request_t first;
	ATHENA_TEST_CHECK(athena_cpu_stream_enqueue(&stream, 1u, 0u, 64u, 1u, 0u,
						  &first) == ATHENA_STATUS_INVALID_STATE);
	ATHENA_TEST_CHECK(
		athena_cpu_stream_set_enabled(&stream, 1u) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_cpu_stream_enqueue(&stream, 1u, 0u, 64u, 1u, 0u,
						  &first) == ATHENA_STATUS_SUCCESS);
	athena_cpu_stream_request_t second;
	ATHENA_TEST_CHECK(athena_cpu_stream_enqueue(&stream, 2u, 64u, 64u, 9u, 0u,
						  &second) == ATHENA_STATUS_SUCCESS);
	athena_cpu_stream_request_t third;
	ATHENA_TEST_CHECK(athena_cpu_stream_enqueue(&stream, 3u, 128u, 64u, 1u, 0u,
						  &third) == ATHENA_STATUS_BUSY);
	athena_cpu_stream_stats_t stats;
	ATHENA_TEST_CHECK(
		athena_cpu_stream_get_stats(&stream, &stats) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(stats.active_requests == 2u && stats.free_slots == 0u);
	ATHENA_TEST_CHECK(
		stats.payload_bytes == 128u && stats.scratch_bytes == 64u);
	athena_cpu_stream_view_t view;
	ATHENA_TEST_CHECK(athena_cpu_stream_consume(&stream, first, &view) ==
		ATHENA_STATUS_PENDING);
	uint16_t completed = 0u;
	ATHENA_TEST_CHECK(athena_cpu_stream_pump_io(&stream, 1u, &completed) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(completed == 1u && io.reads.load() == 1u);
	ATHENA_TEST_CHECK(athena_cpu_stream_consume(&stream, second, &view) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(view.offset == 64u && view.bytes == 64u);
	ATHENA_TEST_CHECK(view.data[0] == 2u && view.data[63] == 2u);
	ATHENA_TEST_CHECK(athena_cpu_stream_consume(&stream, first, &view) ==
		ATHENA_STATUS_PENDING);
	ATHENA_TEST_CHECK(athena_cpu_stream_release_request(&stream, second) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_cpu_stream_pump_io(&stream, 1u, &completed) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_cpu_stream_consume(&stream, first, &view) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(view.data[0] == 1u && view.data[63] == 1u);
	ATHENA_TEST_CHECK(athena_cpu_stream_release_request(&stream, first) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_cpu_stream_consume(&stream, first, &view) ==
		ATHENA_STATUS_INVALID_ARGUMENT);
	ATHENA_TEST_CHECK(
		athena_cpu_stream_get_stats(&stream, &stats) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(stats.completed == 2u && stats.active_requests == 0u);
	ATHENA_TEST_CHECK(stats.free_slots == 2u);

	athena_cpu_stream_range_t range;
	ATHENA_TEST_CHECK(
		athena_cpu_stream_range_start(&stream, 7u, 128u, 192u, 0u,
			ATHENA_STREAM_HINT_SEQUENTIAL, &range) == ATHENA_STATUS_SUCCESS);
	athena_cpu_stream_request_t chunks[3];
	ATHENA_TEST_CHECK(athena_cpu_stream_range_next(&stream, &range,
						  &chunks[0]) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(
		range.next_offset == 192u && range.remaining_bytes == 128u);
	ATHENA_TEST_CHECK(athena_cpu_stream_range_next(&stream, &range,
						  &chunks[1]) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(
		range.next_offset == 256u && range.remaining_bytes == 64u);
	ATHENA_TEST_CHECK(athena_cpu_stream_range_next(
						  &stream, &range, &chunks[2]) == ATHENA_STATUS_BUSY);
	ATHENA_TEST_CHECK(athena_cpu_stream_pump_io(&stream, 2u, &completed) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(completed == 2u);
	for (uint16_t index = 0u; index < 2u; ++index)
	{
		ATHENA_TEST_CHECK(athena_cpu_stream_consume(&stream, chunks[index],
							  &view) == ATHENA_STATUS_SUCCESS);
		ATHENA_TEST_CHECK(view.offset == 128u + (uint32_t)index * 64u);
		ATHENA_TEST_CHECK(view.data[0] == 7u && view.data[63] == 7u);
		ATHENA_TEST_CHECK(athena_cpu_stream_release_request(
							  &stream, chunks[index]) == ATHENA_STATUS_SUCCESS);
	}
	ATHENA_TEST_CHECK(athena_cpu_stream_range_next(&stream, &range,
						  &chunks[2]) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_cpu_stream_pump_io(&stream, 1u, &completed) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_cpu_stream_consume(&stream, chunks[2], &view) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(view.offset == 256u && view.bytes == 64u);
	ATHENA_TEST_CHECK(athena_cpu_stream_release_request(&stream, chunks[2]) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_cpu_stream_range_next(&stream, &range,
						  &chunks[2]) == ATHENA_STATUS_END_OF_STREAM);

	ATHENA_TEST_CHECK(athena_cpu_stream_enqueue(&stream, 8u, 0u, 64u, 0u, 0u,
						  &first) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(
		athena_cpu_stream_cancel(&stream, first) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_cpu_stream_consume(&stream, first, &view) ==
		ATHENA_STATUS_INVALID_ARGUMENT);
	ATHENA_TEST_CHECK(athena_cpu_stream_pump_io(&stream, 1u, &completed) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(completed == 0u);

	ATHENA_TEST_CHECK(athena_cpu_stream_enqueue(&stream, 99u, 0u, 64u, 0u, 0u,
						  &first) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_cpu_stream_enqueue(&stream, 5u, 64u, 64u, 0u, 0u,
						  &second) == ATHENA_STATUS_SUCCESS);
	worker_t worker = start_worker(&stream);
#if defined(_MSC_VER) && (_MSC_VER < 1900)
	ATHENA_TEST_CHECK(worker != 0);
#else
	ATHENA_TEST_CHECK(worker.joinable());
#endif
	while (io.entered.load() == 0)
	{
		yield_worker();
	}
	ATHENA_TEST_CHECK(
		athena_cpu_stream_cancel(&stream, first) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_cpu_stream_consume(&stream, first, &view) ==
		ATHENA_STATUS_CANCELLED);
	ATHENA_TEST_CHECK(athena_cpu_stream_enqueue(&stream, 4u, 0u, 64u, 0u, 0u,
						  &third) == ATHENA_STATUS_BUSY);
	io.finish.store(1);
	ATHENA_TEST_CHECK(join_worker(worker) != 0u);
	ATHENA_TEST_CHECK(athena_cpu_stream_consume(&stream, first, &view) ==
		ATHENA_STATUS_INVALID_ARGUMENT);
	ATHENA_TEST_CHECK(athena_cpu_stream_enqueue(&stream, 4u, 0u, 64u, 0u, 0u,
						  &third) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(
		athena_cpu_stream_cancel(&stream, second) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(
		athena_cpu_stream_cancel(&stream, third) == ATHENA_STATUS_SUCCESS);

	ATHENA_TEST_CHECK(athena_cpu_stream_enqueue(&stream, 13u, 0u, 64u, 0u, 0u,
						  &first) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_cpu_stream_pump_io(&stream, 1u, &completed) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_cpu_stream_consume(&stream, first, &view) ==
		ATHENA_STATUS_IO_ERROR);
	ATHENA_TEST_CHECK(
		athena_cpu_stream_cancel(&stream, first) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(
		athena_cpu_stream_get_stats(&stream, &stats) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(stats.failures != 0u && stats.cancelled != 0u);

	athena_cpu_stream_scratch_view_t scratch0;
	athena_cpu_stream_scratch_view_t scratch1;
	ATHENA_TEST_CHECK(athena_cpu_stream_scratch_begin_write(
						  &stream, &scratch0) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(scratch0.index == 0u && scratch0.bytes == 32u);
	scratch0.data[0] = 0xABu;
	ATHENA_TEST_CHECK(athena_cpu_stream_scratch_begin_write(
						  &stream, &scratch1) == ATHENA_STATUS_BUSY);
	ATHENA_TEST_CHECK(athena_cpu_stream_scratch_end_write(&stream, 0u) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_cpu_stream_scratch_published_index(&stream) == 0u);
	ATHENA_TEST_CHECK(athena_cpu_stream_scratch_begin_read(
						  &stream, 0u, &scratch0) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(scratch0.data[0] == 0xABu);
	ATHENA_TEST_CHECK(athena_cpu_stream_scratch_begin_write(
						  &stream, &scratch1) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(scratch1.index == 1u && scratch1.data != scratch0.data);
	ATHENA_TEST_CHECK(athena_cpu_stream_scratch_end_write(
						  &stream, scratch1.index) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_cpu_stream_scratch_begin_write(
						  &stream, &scratch1) == ATHENA_STATUS_BUSY);
	ATHENA_TEST_CHECK(athena_cpu_stream_scratch_end_read(&stream, 0u) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_cpu_stream_scratch_begin_write(
						  &stream, &scratch1) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_cpu_stream_scratch_end_write(
						  &stream, scratch1.index) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_cpu_stream_scratch_begin_read(
						  &stream, 1u, &scratch1) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_cpu_stream_scratch_end_read(&stream, 1u) ==
		ATHENA_STATUS_SUCCESS);

	athena_cpu_stream_release(&stream);
	ATHENA_TEST_CHECK(stream.state == 0);
	athena_cpu_stream_t invalid_stream;
	ATHENA_TEST_CHECK(athena_cpu_stream_init(&invalid_stream, memory + 1u,
						  sizeof(memory) - 1u, &config, read_callback,
						  &io) == ATHENA_STATUS_INVALID_ARGUMENT);
	ATHENA_TEST_CHECK(invalid_stream.state == 0);

	std::printf("athena CPU stream smoke: success\n");
	return 0;
}
