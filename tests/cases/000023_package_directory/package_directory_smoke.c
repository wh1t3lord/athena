#include "athena.h"

#include <stdio.h>
#include <string.h>

#define ATHENA_TEST_CHECK(expression)                                    \
	if (!(expression))                                                   \
	{                                                                    \
		printf("package directory check failed at line %d\n", __LINE__); \
		return 1;                                                        \
	}                                                                    \
	else                                                                 \
		((void)0)

static athena_package_section_t make_section(uint16_t id, uint16_t flags,
	uint16_t stride, uint32_t offset, uint32_t size, uint16_t count,
	uint16_t chunks, uint16_t alignment)
{
	athena_package_section_t record;
	memset(&record, 0, sizeof(record));
	record.id = id;
	record.flags = flags;
	record.version = ATHENA_PACKAGE_SECTION_VERSION;
	record.stride = stride;
	record.offset = offset;
	record.size = size;
	record.count = count;
	record.chunk_count = chunks;
	record.alignment = alignment;
	return record;
}

static void put_section(
	uint8_t* payload, uint16_t index, const athena_package_section_t* record)
{
	memcpy(payload + (size_t)index * ATHENA_PACKAGE_SECTION_RECORD_SIZE, record,
		sizeof(*record));
}

static athena_package_section_t get_section(
	const uint8_t* payload, uint16_t index)
{
	athena_package_section_t record;
	memcpy(&record,
		payload + (size_t)index * ATHENA_PACKAGE_SECTION_RECORD_SIZE,
		sizeof(record));
	return record;
}

int main(void)
{
	ATHENA_ALIGNAS(16) uint8_t payload[80];
	athena_package_section_t first = make_section(ATHENA_PACKAGE_SECTION_DOM,
		ATHENA_PACKAGE_SECTION_REQUIRED | ATHENA_PACKAGE_SECTION_CHUNKED, 8u,
		48u, 16u, 2u, 2u, 8u);
	athena_package_section_t second =
		make_section(ATHENA_PACKAGE_SECTION_USER, 0u, 4u, 64u, 8u, 2u, 1u, 8u);
	athena_package_section_t valid = first;
	athena_binary_header_t header = athena_binary_header_create();
	header.section_count = 2u;
	header.payload_size = sizeof(payload);
	header.payload_alignment = 16u;
	header.reserved[0] = 2u * ATHENA_PACKAGE_SECTION_RECORD_SIZE;
	memset(payload, 0, sizeof(payload));
	put_section(payload, 0u, &first);
	put_section(payload, 1u, &second);

	ATHENA_TEST_CHECK(header.format_minor == 1u);
	ATHENA_TEST_CHECK(athena_package_directory_validate(&header, payload,
						  sizeof(payload)) == ATHENA_STATUS_SUCCESS);
	athena_package_section_t found;
	ATHENA_TEST_CHECK(athena_package_section_find(&header, payload,
						  ATHENA_PACKAGE_SECTION_USER, &found) != 0u);
	ATHENA_TEST_CHECK(found.offset == 64u && found.size == 8u);
	ATHENA_TEST_CHECK(
		athena_package_section_find(&header, payload, 0x9999u, &found) == 0u);
	athena_package_section_view_t view;
	ATHENA_TEST_CHECK(athena_package_section_view(&header, payload, &second,
						  &view) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(view.data == payload + 64u && view.size == 8u);
	ATHENA_TEST_CHECK(view.count == 2u && view.stride == 4u);
	found = second;
	found.offset += 1u;
	ATHENA_TEST_CHECK(athena_package_section_view(&header, payload, &found,
						  &view) == ATHENA_STATUS_INVALID_ARGUMENT);

	put_section(payload, 0u, &valid);
	second = get_section(payload, 0u);
	second.offset = 0u;
	put_section(payload, 0u, &second);
	ATHENA_TEST_CHECK(athena_package_directory_validate(&header, payload,
						  sizeof(payload)) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
	put_section(payload, 0u, &valid);
	second = valid;
	second.stride = 0u;
	put_section(payload, 0u, &second);
	ATHENA_TEST_CHECK(athena_package_directory_validate(&header, payload,
						  sizeof(payload)) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
	put_section(payload, 0u, &valid);
	second = valid;
	second.size = 12u;
	put_section(payload, 0u, &second);
	ATHENA_TEST_CHECK(athena_package_directory_validate(&header, payload,
						  sizeof(payload)) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
	put_section(payload, 0u, &valid);
	second = valid;
	second.id = ATHENA_PACKAGE_SECTION_CSS;
	second.version++;
	put_section(payload, 0u, &second);
	ATHENA_TEST_CHECK(athena_package_directory_validate(&header, payload,
						  sizeof(payload)) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
	put_section(payload, 0u, &valid);
	second = valid;
	second.chunk_count = 0u;
	put_section(payload, 0u, &second);
	ATHENA_TEST_CHECK(athena_package_directory_validate(&header, payload,
						  sizeof(payload)) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
	put_section(payload, 0u, &valid);
	second = valid;
	second.chunk_count = 3u;
	put_section(payload, 0u, &second);
	ATHENA_TEST_CHECK(athena_package_directory_validate(&header, payload,
						  sizeof(payload)) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
	put_section(payload, 0u, &valid);
	second = valid;
	second.alignment = 3u;
	put_section(payload, 0u, &second);
	ATHENA_TEST_CHECK(athena_package_directory_validate(&header, payload,
						  sizeof(payload)) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
	put_section(payload, 0u, &valid);
	second = valid;
	second.offset = 0xFFFFFFFFu;
	put_section(payload, 0u, &second);
	ATHENA_TEST_CHECK(athena_package_directory_validate(&header, payload,
						  sizeof(payload)) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
	put_section(payload, 0u, &valid);
	second = valid;
	second.reserved = 1u;
	put_section(payload, 0u, &second);
	ATHENA_TEST_CHECK(athena_package_directory_validate(&header, payload,
						  sizeof(payload)) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
	put_section(payload, 0u, &valid);
	second = get_section(payload, 1u);
	second.id = ATHENA_PACKAGE_SECTION_DOM;
	put_section(payload, 1u, &second);
	ATHENA_TEST_CHECK(athena_package_directory_validate(&header, payload,
						  sizeof(payload)) == ATHENA_STATUS_UNSUPPORTED_FORMAT);

	second = get_section(payload, 1u);
	put_section(payload, 0u, &valid);
	second.id = ATHENA_PACKAGE_SECTION_USER;
	second.flags = ATHENA_PACKAGE_SECTION_REQUIRED;
	put_section(payload, 1u, &second);
	ATHENA_TEST_CHECK(
		athena_package_directory_validate(&header, payload, sizeof(payload)) ==
		ATHENA_STATUS_UNSUPPORTED_SECTION);
	second.flags = ATHENA_PACKAGE_SECTION_REQUIRED | 0x8000u;
	put_section(payload, 1u, &second);
	ATHENA_TEST_CHECK(
		athena_package_directory_validate(&header, payload, sizeof(payload)) ==
		ATHENA_STATUS_UNSUPPORTED_SECTION);
	second.id = ATHENA_PACKAGE_SECTION_DOM;
	put_section(payload, 1u, &second);
	ATHENA_TEST_CHECK(
		athena_package_directory_validate(&header, payload, sizeof(payload)) ==
		ATHENA_STATUS_UNSUPPORTED_FEATURE);

	second = get_section(payload, 1u);
	second.id = ATHENA_PACKAGE_SECTION_USER;
	second.flags = 0x4000u;
	put_section(payload, 1u, &second);
	ATHENA_TEST_CHECK(athena_package_directory_validate(&header, payload,
						  sizeof(payload)) == ATHENA_STATUS_SUCCESS);
	second.flags = ATHENA_PACKAGE_SECTION_COMPRESSED;
	second.size = 7u;
	put_section(payload, 1u, &second);
	ATHENA_TEST_CHECK(athena_package_directory_validate(&header, payload,
						  sizeof(payload)) == ATHENA_STATUS_SUCCESS);
	second.flags = ATHENA_PACKAGE_SECTION_EXTERNAL;
	second.size = 8u;
	put_section(payload, 1u, &second);
	ATHENA_TEST_CHECK(athena_package_directory_validate(&header, payload,
						  sizeof(payload)) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
	header.package_flags = ATHENA_PACKAGE_HAS_EXTERNAL_RESOURCES;
	ATHENA_TEST_CHECK(athena_package_directory_validate(&header, payload,
						  sizeof(payload)) == ATHENA_STATUS_SUCCESS);
	second.flags = ATHENA_PACKAGE_SECTION_RUNTIME_SOURCE;
	put_section(payload, 1u, &second);
	ATHENA_TEST_CHECK(
		athena_package_directory_validate(&header, payload, sizeof(payload)) ==
		ATHENA_STATUS_UNSUPPORTED_FEATURE);
	header.package_flags = ATHENA_PACKAGE_HAS_RUNTIME_SOURCES;
	ATHENA_TEST_CHECK(athena_package_directory_validate(&header, payload,
						  sizeof(payload)) == ATHENA_STATUS_SUCCESS);

	put_section(payload, 0u, &valid);
	second = get_section(payload, 1u);
	second.flags = 0u;
	put_section(payload, 1u, &second);
	header.package_flags = ATHENA_PACKAGE_SELF_CONTAINED;
	header.reserved[0] = ATHENA_PACKAGE_SECTION_RECORD_SIZE;
	ATHENA_TEST_CHECK(athena_package_directory_validate(&header, payload,
						  sizeof(payload)) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
	header.reserved[0] = 2u * ATHENA_PACKAGE_SECTION_RECORD_SIZE;
	header.payload_size = 16u;
	ATHENA_TEST_CHECK(athena_package_directory_validate(&header, payload,
						  sizeof(payload)) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
	header.payload_size = sizeof(payload);
	header.format_minor++;
	ATHENA_TEST_CHECK(athena_package_directory_validate(&header, payload,
						  sizeof(payload)) == ATHENA_STATUS_UNSUPPORTED_FORMAT);
	header.format_minor--;
	header.reserved[1] = 1u;
	ATHENA_TEST_CHECK(athena_package_directory_validate(&header, payload,
						  sizeof(payload)) == ATHENA_STATUS_INVALID_ARGUMENT);
	header.reserved[1] = 0u;
	header.section_count = 0u;
	header.payload_size = 0u;
	header.reserved[0] = 0u;
	ATHENA_TEST_CHECK(athena_package_directory_validate(&header, 0, 0u) ==
		ATHENA_STATUS_SUCCESS);

	printf("athena package directory smoke: success\n");
	return 0;
}
