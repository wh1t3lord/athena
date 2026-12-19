#include "athena.h"

#include <cstdio>
#include <cstring>

#define ATHENA_TEST_CHECK(expression)                                  \
	if (!(expression))                                                 \
	{                                                                  \
		std::printf("GPU stream check failed at line %d\n", __LINE__); \
		return 1;                                                      \
	}                                                                  \
	else                                                               \
		((void)0)

namespace
{
	uint8_t stage_and_complete(athena_gpu_stream_t* stream,
		athena_gpu_stream_request_t request, uint64_t fence, uint8_t fill)
	{
		for (uint16_t step = 0u; step < 16u; ++step)
		{
			athena_gpu_stream_packet_t packet;
			const athena_status_t status =
				athena_gpu_stream_next_packet(stream, request, &packet);
			if (status == ATHENA_STATUS_END_OF_STREAM)
			{
				return 1u;
			}
			ATHENA_TEST_CHECK(status == ATHENA_STATUS_SUCCESS);
			std::memset(packet.staging_data, fill, packet.bytes);
			ATHENA_TEST_CHECK(athena_gpu_stream_submit(stream, request,
								  fence) == ATHENA_STATUS_SUCCESS);
			uint16_t reclaimed = 0u;
			uint16_t ready = 0u;
			ATHENA_TEST_CHECK(athena_gpu_stream_poll(stream, fence, &reclaimed,
								  &ready) == ATHENA_STATUS_SUCCESS);
		}
		return 0u;
	}
} // namespace

int main()
{
	ATHENA_ALIGNAS(16) uint8_t memory[16384];
	athena_gpu_stream_config_t config;
	memset(&config, 0, sizeof(config));
	config.struct_size = (uint16_t)sizeof(config);
	config.struct_version = (uint16_t)ATHENA_GPU_STREAM_CONFIG_VERSION;
	config.resident_slots = 1u;
	config.max_requests = 4u;
	config.staging_slots = 2u;
	config.page_bytes = 64u;
	config.staging_bytes = 16u;
	config.runtime_flags = ATHENA_STREAM_RUNTIME_GPU;

	uint32_t layout_bytes = 0u;
	uint16_t alignment = 0u;
	ATHENA_TEST_CHECK(athena_gpu_stream_layout(&config, &layout_bytes,
						  &alignment) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(layout_bytes <= sizeof(memory) && alignment == 16u);
	athena_gpu_stream_t stream;
	ATHENA_TEST_CHECK(athena_gpu_stream_init(&stream, memory, sizeof(memory),
						  &config) == ATHENA_STATUS_SUCCESS);
	athena_gpu_stream_stats_t stats;
	ATHENA_TEST_CHECK(
		athena_gpu_stream_get_stats(&stream, &stats) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(
		stats.resident_bytes == 64u && stats.staging_bytes == 32u);
	ATHENA_TEST_CHECK(
		stats.free_resident_slots == 1u && stats.free_staging_slots == 2u);

	athena_gpu_stream_request_t request;
	ATHENA_TEST_CHECK(
		athena_gpu_stream_upload_begin(&stream, 1u, 0u, 40u, 7u,
			ATHENA_STREAM_HINT_SEQUENTIAL, &request) == ATHENA_STATUS_SUCCESS);
	athena_gpu_stream_request_t other;
	ATHENA_TEST_CHECK(athena_gpu_stream_upload_begin(&stream, 2u, 0u, 16u, 0u,
						  0u, &other) == ATHENA_STATUS_BUSY);
	athena_gpu_stream_packet_t packet;
	ATHENA_TEST_CHECK(athena_gpu_stream_next_packet(
						  &stream, request, &packet) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(packet.source_offset == 0u && packet.bytes == 16u);
	ATHENA_TEST_CHECK(packet.last_chunk == 0u && packet.priority == 7u);
	packet.staging_data[0] = 0x11u;
	ATHENA_TEST_CHECK(athena_gpu_stream_next_packet(
						  &stream, request, &packet) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(packet.source_offset == 16u && packet.bytes == 16u);
	packet.staging_data[0] = 0x22u;
	ATHENA_TEST_CHECK(athena_gpu_stream_next_packet(
						  &stream, request, &packet) == ATHENA_STATUS_BUSY);
	ATHENA_TEST_CHECK(athena_gpu_stream_submit(&stream, request, 10u) ==
		ATHENA_STATUS_SUCCESS);
	uint16_t reclaimed = 0u;
	uint16_t ready = 0u;
	ATHENA_TEST_CHECK(athena_gpu_stream_poll(&stream, 5u, &reclaimed, &ready) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(reclaimed == 0u && ready == 0u);
	ATHENA_TEST_CHECK(athena_gpu_stream_next_packet(
						  &stream, request, &packet) == ATHENA_STATUS_BUSY);
	ATHENA_TEST_CHECK(athena_gpu_stream_poll(&stream, 10u, &reclaimed,
						  &ready) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(reclaimed == 2u && ready == 0u);
	ATHENA_TEST_CHECK(athena_gpu_stream_next_packet(
						  &stream, request, &packet) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(packet.source_offset == 32u && packet.bytes == 8u);
	ATHENA_TEST_CHECK(packet.last_chunk != 0u);
	packet.staging_data[0] = 0x33u;
	ATHENA_TEST_CHECK(athena_gpu_stream_submit(&stream, request, 20u) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_gpu_stream_poll(&stream, 15u, &reclaimed,
						  &ready) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(reclaimed == 0u && ready == 0u);
	athena_gpu_stream_view_t view;
	ATHENA_TEST_CHECK(athena_gpu_stream_consume(&stream, request, &view) ==
		ATHENA_STATUS_PENDING);
	ATHENA_TEST_CHECK(athena_gpu_stream_poll(&stream, 20u, &reclaimed,
						  &ready) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(reclaimed == 1u && ready == 1u);
	ATHENA_TEST_CHECK(athena_gpu_stream_consume(&stream, request, &view) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(view.resource_id == 1u && view.resident_slot == 0u);
	ATHENA_TEST_CHECK(view.offset == 0u && view.bytes == 40u);
	ATHENA_TEST_CHECK(view.generation == request.generation);
	ATHENA_TEST_CHECK((view.flags & ATHENA_STREAM_HINT_SEQUENTIAL) != 0u);
	ATHENA_TEST_CHECK(athena_gpu_stream_release_request(&stream, request) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_gpu_stream_consume(&stream, request, &view) ==
		ATHENA_STATUS_INVALID_ARGUMENT);
	ATHENA_TEST_CHECK(athena_gpu_stream_upload_begin(&stream, 2u, 0u, 65u, 0u,
						  0u, &other) == ATHENA_STATUS_INVALID_ARGUMENT);

	athena_gpu_stream_range_t range;
	ATHENA_TEST_CHECK(
		athena_gpu_stream_range_start(&stream, 4u, 0u, 80u, 3u,
			ATHENA_STREAM_HINT_SEQUENTIAL, &range) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_gpu_stream_range_next(&stream, &range, &request) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(range.next_offset == 64u && range.remaining_bytes == 16u);
	ATHENA_TEST_CHECK(athena_gpu_stream_range_next(&stream, &range, &other) ==
		ATHENA_STATUS_BUSY);
	ATHENA_TEST_CHECK(range.next_offset == 64u && range.remaining_bytes == 16u);
	ATHENA_TEST_CHECK(stage_and_complete(&stream, request, 30u, 0x44u) != 0u);
	ATHENA_TEST_CHECK(athena_gpu_stream_consume(&stream, request, &view) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_gpu_stream_release_request(&stream, request) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_gpu_stream_range_next(&stream, &range, &request) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(range.next_offset == 80u && range.remaining_bytes == 0u);
	ATHENA_TEST_CHECK(stage_and_complete(&stream, request, 40u, 0x55u) != 0u);
	ATHENA_TEST_CHECK(athena_gpu_stream_consume(&stream, request, &view) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_gpu_stream_release_request(&stream, request) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_gpu_stream_range_next(&stream, &range, &request) ==
		ATHENA_STATUS_END_OF_STREAM);

	ATHENA_TEST_CHECK(athena_gpu_stream_upload_begin(&stream, 5u, 0u, 16u, 0u,
						  0u, &request) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_gpu_stream_next_packet(
						  &stream, request, &packet) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(
		athena_gpu_stream_cancel(&stream, request) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_gpu_stream_consume(&stream, request, &view) ==
		ATHENA_STATUS_CANCELLED);
	ATHENA_TEST_CHECK(athena_gpu_stream_submit(&stream, request, 60u) ==
		ATHENA_STATUS_CANCELLED);
	ATHENA_TEST_CHECK(athena_gpu_stream_poll(&stream, 60u, &reclaimed,
						  &ready) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(reclaimed == 1u && ready == 0u);
	ATHENA_TEST_CHECK(athena_gpu_stream_consume(&stream, request, &view) ==
		ATHENA_STATUS_INVALID_ARGUMENT);
	ATHENA_TEST_CHECK(
		athena_gpu_stream_get_stats(&stream, &stats) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(
		stats.free_resident_slots == 1u && stats.free_staging_slots == 2u);

	ATHENA_TEST_CHECK(athena_gpu_stream_upload_begin(&stream, 6u, 0u, 32u, 0u,
						  0u, &request) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_gpu_stream_next_packet(
						  &stream, request, &packet) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_gpu_stream_submit(&stream, request, 50u) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(
		athena_gpu_stream_cancel(&stream, request) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_gpu_stream_next_packet(&stream, request,
						  &packet) == ATHENA_STATUS_CANCELLED);
	ATHENA_TEST_CHECK(athena_gpu_stream_poll(&stream, 49u, &reclaimed,
						  &ready) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(reclaimed == 0u && ready == 0u);
	ATHENA_TEST_CHECK(athena_gpu_stream_poll(&stream, 50u, &reclaimed,
						  &ready) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(reclaimed == 1u && ready == 0u);
	ATHENA_TEST_CHECK(athena_gpu_stream_upload_begin(&stream, 7u, 0u, 16u, 0u,
						  0u, &request) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(
		athena_gpu_stream_cancel(&stream, request) == ATHENA_STATUS_SUCCESS);

	athena_gpu_stream_release(&stream);
	config.resident_slots = 2u;
	ATHENA_TEST_CHECK(athena_gpu_stream_init(&stream, memory, sizeof(memory),
						  &config) == ATHENA_STATUS_SUCCESS);
	athena_gpu_stream_request_t first;
	athena_gpu_stream_request_t second;
	ATHENA_TEST_CHECK(athena_gpu_stream_upload_begin(&stream, 10u, 0u, 16u, 0u,
						  0u, &first) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_gpu_stream_upload_begin(&stream, 11u, 0u, 16u, 0u,
						  0u, &second) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_gpu_stream_next_packet(&stream, first, &packet) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_gpu_stream_next_packet(&stream, second, &packet) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_gpu_stream_submit(&stream, first, 100u) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_gpu_stream_submit(&stream, second, 90u) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_gpu_stream_next_packet(&stream, first, &packet) ==
		ATHENA_STATUS_END_OF_STREAM);
	ATHENA_TEST_CHECK(athena_gpu_stream_poll(&stream, 90u, &reclaimed,
						  &ready) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(reclaimed == 1u && ready == 1u);
	ATHENA_TEST_CHECK(athena_gpu_stream_consume(&stream, first, &view) ==
		ATHENA_STATUS_PENDING);
	ATHENA_TEST_CHECK(athena_gpu_stream_consume(&stream, second, &view) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_gpu_stream_release_request(&stream, second) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_gpu_stream_poll(&stream, 100u, &reclaimed,
						  &ready) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(reclaimed == 1u && ready == 1u);
	ATHENA_TEST_CHECK(athena_gpu_stream_consume(&stream, first, &view) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_gpu_stream_release_request(&stream, first) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(
		athena_gpu_stream_get_stats(&stream, &stats) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(stats.active_requests == 0u);
	ATHENA_TEST_CHECK(
		stats.free_resident_slots == 2u && stats.free_staging_slots == 2u);
	ATHENA_TEST_CHECK(stats.peak_staging_bytes <= stats.staging_bytes);

	athena_gpu_stream_release(&stream);
	ATHENA_TEST_CHECK(stream.state == 0);
	athena_gpu_stream_t invalid_stream;
	ATHENA_TEST_CHECK(
		athena_gpu_stream_init(&invalid_stream, memory + 1u,
			sizeof(memory) - 1u, &config) == ATHENA_STATUS_INVALID_ARGUMENT);
	ATHENA_TEST_CHECK(invalid_stream.state == 0);

	std::printf("athena GPU stream smoke: success\n");
	return 0;
}
