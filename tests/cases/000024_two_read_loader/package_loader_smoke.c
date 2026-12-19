#include "athena.h"

#include <stdio.h>
#include <string.h>

#define ATHENA_TEST_CHECK(expression)                                 \
	if (!(expression))                                                \
	{                                                                 \
		printf("package loader check failed at line %d\n", __LINE__); \
		return 1;                                                     \
	}                                                                 \
	else                                                              \
		((void)0)

typedef struct io_state
{
	const athena_binary_header_t* header;
	const uint8_t* payload;
	uint32_t payload_size;
	uint32_t cursor;
	uint32_t read_calls;
	uint32_t max_read;
	uint32_t max_payload_read;
} io_state;

static size_t read_callback(void* user_data, void* destination, uint32_t bytes)
{
	io_state* io = (io_state*)user_data;
	uint32_t count = bytes;
	if (count > io->max_read)
	{
		count = io->max_read;
	}
	if ((io->read_calls != 0u) && (count > io->max_payload_read))
	{
		count = io->max_payload_read;
	}
	if (io->read_calls == 0u)
	{
		if (count > (uint32_t)sizeof(athena_binary_header_t))
		{
			count = (uint32_t)sizeof(athena_binary_header_t);
		}
		if (count != 0u)
		{
			memcpy(destination, io->header, count);
		}
	}
	else
	{
		const uint32_t remaining = io->payload_size - io->cursor;
		if (count > remaining)
		{
			count = remaining;
		}
		if (count != 0u)
		{
			memcpy(destination, io->payload + io->cursor, count);
		}
		io->cursor += count;
	}
	++io->read_calls;
	return count;
}

static athena_package_section_t make_section(void)
{
	athena_package_section_t record;
	memset(&record, 0, sizeof(record));
	record.id = ATHENA_PACKAGE_SECTION_DOM;
	record.flags = ATHENA_PACKAGE_SECTION_REQUIRED;
	record.version = ATHENA_PACKAGE_SECTION_VERSION;
	record.stride = 4u;
	record.offset = ATHENA_PACKAGE_SECTION_RECORD_SIZE;
	record.size = 8u;
	record.count = 2u;
	record.chunk_count = 1u;
	record.alignment = 8u;
	return record;
}

static void init_fixture(athena_package_reader_t* reader, io_state* io,
	athena_binary_header_t* header, uint8_t* payload, uint32_t payload_size)
{
	const athena_package_section_t record = make_section();
	*header = athena_binary_header_create();
	header->section_count = 1u;
	header->payload_size = payload_size;
	header->payload_alignment = 16u;
	header->reserved[0] = ATHENA_PACKAGE_SECTION_RECORD_SIZE;
	memset(payload, 0, payload_size);
	memcpy(payload, &record, sizeof(record));
	memset(reader, 0, sizeof(*reader));
	reader->memory = payload;
	reader->memory_size = payload_size;
	reader->read_callback = read_callback;
	reader->user_data = io;
	reader->runtime_flags = ATHENA_PACKAGE_RUNTIME_READ;
	memset(io, 0, sizeof(*io));
	io->header = header;
	io->payload = payload;
	io->payload_size = payload_size;
	io->max_read = 0xFFFFFFFFu;
	io->max_payload_read = 0xFFFFFFFFu;
}

int main(void)
{
	ATHENA_ALIGNAS(16) uint8_t payload[32];
	athena_binary_header_t header;
	athena_package_reader_t reader;
	athena_package_t package;
	io_state io;
	init_fixture(&reader, &io, &header, payload, sizeof(payload));
	ATHENA_TEST_CHECK(
		athena_package_load(&reader, &package) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(package.read_calls == 2u && io.read_calls == 2u);
	ATHENA_TEST_CHECK(
		package.payload == payload && package.payload_size == 32u);
	ATHENA_TEST_CHECK(package.header.section_count == 1u);
	ATHENA_TEST_CHECK(
		athena_package_directory_validate(&package.header, package.payload,
			package.payload_size) == ATHENA_STATUS_SUCCESS);
	athena_package_section_t section;
	ATHENA_TEST_CHECK(
		athena_package_section_find(&package.header, package.payload,
			ATHENA_PACKAGE_SECTION_DOM, &section) != 0u);
	athena_package_section_view_t view;
	ATHENA_TEST_CHECK(
		athena_package_section_view(&package.header, package.payload, &section,
			&view) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(
		view.data == payload + ATHENA_PACKAGE_SECTION_RECORD_SIZE);
	ATHENA_TEST_CHECK(view.size == 8u && view.count == 2u && view.stride == 4u);

	init_fixture(&reader, &io, &header, payload, sizeof(payload));
	reader.runtime_flags = 0u;
	ATHENA_TEST_CHECK(
		athena_package_load(&reader, &package) == ATHENA_STATUS_INVALID_STATE);
	ATHENA_TEST_CHECK(package.read_calls == 0u && io.read_calls == 0u);

	init_fixture(&reader, &io, &header, payload, sizeof(payload));
	io.max_read = 16u;
	ATHENA_TEST_CHECK(
		athena_package_load(&reader, &package) == ATHENA_STATUS_IO_ERROR);
	ATHENA_TEST_CHECK(package.read_calls == 1u && io.read_calls == 1u);

	init_fixture(&reader, &io, &header, payload, sizeof(payload));
	io.max_payload_read = 16u;
	ATHENA_TEST_CHECK(
		athena_package_load(&reader, &package) == ATHENA_STATUS_IO_ERROR);
	ATHENA_TEST_CHECK(package.read_calls == 2u && io.read_calls == 2u);

	init_fixture(&reader, &io, &header, payload, sizeof(payload));
	reader.memory_size = 16u;
	ATHENA_TEST_CHECK(
		athena_package_load(&reader, &package) == ATHENA_STATUS_OUT_OF_MEMORY);
	ATHENA_TEST_CHECK(package.read_calls == 1u && io.read_calls == 1u);

	init_fixture(&reader, &io, &header, payload, sizeof(payload));
	reader.memory = payload + 1u;
	ATHENA_TEST_CHECK(athena_package_load(&reader, &package) ==
		ATHENA_STATUS_INVALID_ARGUMENT);
	ATHENA_TEST_CHECK(package.read_calls == 1u && io.read_calls == 1u);

	init_fixture(&reader, &io, &header, payload, sizeof(payload));
	header.magic[0] = (uint8_t)'X';
	ATHENA_TEST_CHECK(
		athena_package_load(&reader, &package) == ATHENA_STATUS_BAD_MAGIC);
	ATHENA_TEST_CHECK(package.read_calls == 1u && io.read_calls == 1u);

	init_fixture(&reader, &io, &header, payload, sizeof(payload));
	{
		athena_package_section_t record = make_section();
		record.id = ATHENA_PACKAGE_SECTION_USER;
		record.flags = 0u;
		memcpy(payload, &record, sizeof(record));
	}
	ATHENA_TEST_CHECK(
		athena_package_load(&reader, &package) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(package.read_calls == 2u && io.read_calls == 2u);

	init_fixture(&reader, &io, &header, payload, sizeof(payload));
	{
		athena_package_section_t record = make_section();
		record.id = ATHENA_PACKAGE_SECTION_USER;
		record.flags = ATHENA_PACKAGE_SECTION_REQUIRED;
		memcpy(payload, &record, sizeof(record));
	}
	ATHENA_TEST_CHECK(athena_package_load(&reader, &package) ==
		ATHENA_STATUS_UNSUPPORTED_SECTION);
	ATHENA_TEST_CHECK(package.read_calls == 2u && io.read_calls == 2u);

	printf("athena package loader smoke: success\n");
	return 0;
}
