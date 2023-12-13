#include "athena.h"

#include <etl/array.h>
#include <etl/vector.h>
#include <etl/unordered_map.h>
#include <etl/unordered_set.h>
#include <etl/string.h>
#include <etl/string_view.h>

/* FROM OTHER LIBRARIES */

/* OFFSET ALLOCATOR */
// (C) Sebastian Aaltonen 2023
// MIT License (see file: LICENSE)

// #define USE_16_BIT_OFFSETS

namespace OffsetAllocator
{
	typedef unsigned char uint8;
	typedef unsigned short uint16;
	typedef unsigned int uint32;

	// 16 bit offsets mode will halve the metadata storage cost
	// But it only supports up to 65536 maximum allocation count
#ifdef USE_16_BIT_NODE_INDICES
	typedef uint16 NodeIndex;
#else
	typedef uint32 NodeIndex;
#endif

	static constexpr uint32 NUM_TOP_BINS = 32;
	static constexpr uint32 BINS_PER_LEAF = 8;
	static constexpr uint32 TOP_BINS_INDEX_SHIFT = 3;
	static constexpr uint32 LEAF_BINS_INDEX_MASK = 0x7;
	static constexpr uint32 NUM_LEAF_BINS = NUM_TOP_BINS * BINS_PER_LEAF;

	struct Allocation
	{
		static constexpr uint32 NO_SPACE = 0xffffffff;

		uint32 offset = NO_SPACE;
		NodeIndex metadata = NO_SPACE; // internal: node index
	};

	struct StorageReport
	{
		uint32 totalFreeSpace;
		uint32 largestFreeRegion;
	};

	struct StorageReportFull
	{
		struct Region
		{
			uint32 size;
			uint32 count;
		};

		Region freeRegions[NUM_LEAF_BINS];
	};

	class Allocator
	{
	public:
		Allocator(uint32 size, uint32 maxAllocs = 128 * 1024);
		Allocator(Allocator&& other);
		~Allocator();
		void reset();

		Allocation allocate(uint32 size);
		void free(Allocation allocation);

		uint32 allocationSize(Allocation allocation) const;
		StorageReport storageReport() const;
		StorageReportFull storageReportFull() const;

	private:
		uint32 insertNodeIntoBin(uint32 size, uint32 dataOffset);
		void removeNodeFromBin(uint32 nodeIndex);

		struct Node
		{
			static constexpr NodeIndex unused = 0xffffffff;

			uint32 dataOffset = 0;
			uint32 dataSize = 0;
			NodeIndex binListPrev = unused;
			NodeIndex binListNext = unused;
			NodeIndex neighborPrev = unused;
			NodeIndex neighborNext = unused;
			bool used = false; // TODO: Merge as bit flag
		};

		uint32 m_size;
		uint32 m_maxAllocs;
		uint32 m_freeStorage;

		uint32 m_usedBinsTop;
		uint8 m_usedBins[NUM_TOP_BINS];
		NodeIndex m_binIndices[NUM_LEAF_BINS];

		Node* m_nodes;
		NodeIndex* m_freeNodes;
		uint32 m_freeOffset;
	};
} // namespace OffsetAllocator

#ifdef DEBUG
	#include <assert.h>
	#define ASSERT(x) assert(x)
// #define DEBUG_VERBOSE
#else
	#define ASSERT(x)
#endif

#ifdef DEBUG_VERBOSE
	#include <stdio.h>
#endif

#ifdef _MSC_VER
	#include <intrin.h>
#endif

#include <cstring>

namespace OffsetAllocator
{
	inline uint32 lzcnt_nonzero(uint32 v)
	{
#ifdef _MSC_VER
		unsigned long retVal;
		_BitScanReverse(&retVal, v);
		return 31 - retVal;
#else
		return __builtin_clz(v);
#endif
	}

	inline uint32 tzcnt_nonzero(uint32 v)
	{
#ifdef _MSC_VER
		unsigned long retVal;
		_BitScanForward(&retVal, v);
		return retVal;
#else
		return __builtin_ctz(v);
#endif
	}

	namespace SmallFloat
	{
		static constexpr uint32 MANTISSA_BITS = 3;
		static constexpr uint32 MANTISSA_VALUE = 1 << MANTISSA_BITS;
		static constexpr uint32 MANTISSA_MASK = MANTISSA_VALUE - 1;

		// Bin sizes follow floating point (exponent + mantissa) distribution
		// (piecewise linear log approx) This ensures that for each size class,
		// the average overhead percentage stays the same
		uint32 uintToFloatRoundUp(uint32 size)
		{
			uint32 exp = 0;
			uint32 mantissa = 0;

			if (size < MANTISSA_VALUE)
			{
				// Denorm: 0..(MANTISSA_VALUE-1)
				mantissa = size;
			}
			else
			{
				// Normalized: Hidden high bit always 1. Not stored. Just like
				// float.
				uint32 leadingZeros = lzcnt_nonzero(size);
				uint32 highestSetBit = 31 - leadingZeros;

				uint32 mantissaStartBit = highestSetBit - MANTISSA_BITS;
				exp = mantissaStartBit + 1;
				mantissa = (size >> mantissaStartBit) & MANTISSA_MASK;

				uint32 lowBitsMask = (1 << mantissaStartBit) - 1;

				// Round up!
				if ((size & lowBitsMask) != 0)
					mantissa++;
			}

			return (exp << MANTISSA_BITS) +
				mantissa; // + allows mantissa->exp overflow for round up
		}

		uint32 uintToFloatRoundDown(uint32 size)
		{
			uint32 exp = 0;
			uint32 mantissa = 0;

			if (size < MANTISSA_VALUE)
			{
				// Denorm: 0..(MANTISSA_VALUE-1)
				mantissa = size;
			}
			else
			{
				// Normalized: Hidden high bit always 1. Not stored. Just like
				// float.
				uint32 leadingZeros = lzcnt_nonzero(size);
				uint32 highestSetBit = 31 - leadingZeros;

				uint32 mantissaStartBit = highestSetBit - MANTISSA_BITS;
				exp = mantissaStartBit + 1;
				mantissa = (size >> mantissaStartBit) & MANTISSA_MASK;
			}

			return (exp << MANTISSA_BITS) | mantissa;
		}

		uint32 floatToUint(uint32 floatValue)
		{
			uint32 exponent = floatValue >> MANTISSA_BITS;
			uint32 mantissa = floatValue & MANTISSA_MASK;
			if (exponent == 0)
			{
				// Denorms
				return mantissa;
			}
			else
			{
				return (mantissa | MANTISSA_VALUE) << (exponent - 1);
			}
		}
	} // namespace SmallFloat

	// Utility functions
	uint32 findLowestSetBitAfter(uint32 bitMask, uint32 startBitIndex)
	{
		uint32 maskBeforeStartIndex = (1 << startBitIndex) - 1;
		uint32 maskAfterStartIndex = ~maskBeforeStartIndex;
		uint32 bitsAfter = bitMask & maskAfterStartIndex;
		if (bitsAfter == 0)
			return Allocation::NO_SPACE;
		return tzcnt_nonzero(bitsAfter);
	}

	// Allocator...
	Allocator::Allocator(uint32 size, uint32 maxAllocs) :
		m_size(size), m_maxAllocs(maxAllocs), m_nodes(nullptr),
		m_freeNodes(nullptr)
	{
		if (sizeof(NodeIndex) == 2)
		{
			ASSERT(maxAllocs <= 65536);
		}
		reset();
	}

	Allocator::Allocator(Allocator&& other) :
		m_size(other.m_size), m_maxAllocs(other.m_maxAllocs),
		m_freeStorage(other.m_freeStorage), m_usedBinsTop(other.m_usedBinsTop),
		m_nodes(other.m_nodes), m_freeNodes(other.m_freeNodes),
		m_freeOffset(other.m_freeOffset)
	{
		memcpy(m_usedBins, other.m_usedBins, sizeof(uint8) * NUM_TOP_BINS);
		memcpy(m_binIndices, other.m_binIndices,
			sizeof(NodeIndex) * NUM_LEAF_BINS);

		other.m_nodes = nullptr;
		other.m_freeNodes = nullptr;
		other.m_freeOffset = 0;
		other.m_maxAllocs = 0;
		other.m_usedBinsTop = 0;
	}

	void Allocator::reset()
	{
		m_freeStorage = 0;
		m_usedBinsTop = 0;
		m_freeOffset = m_maxAllocs - 1;

		for (uint32 i = 0; i < NUM_TOP_BINS; i++)
			m_usedBins[i] = 0;

		for (uint32 i = 0; i < NUM_LEAF_BINS; i++)
			m_binIndices[i] = Node::unused;

		if (m_nodes)
			delete[] m_nodes;
		if (m_freeNodes)
			delete[] m_freeNodes;

		m_nodes = new Node[m_maxAllocs];
		m_freeNodes = new NodeIndex[m_maxAllocs];

		// Freelist is a stack. Nodes in inverse order so that [0] pops first.
		for (uint32 i = 0; i < m_maxAllocs; i++)
		{
			m_freeNodes[i] = m_maxAllocs - i - 1;
		}

		// Start state: Whole storage as one big node
		// Algorithm will split remainders and push them back as smaller nodes
		insertNodeIntoBin(m_size, 0);
	}

	Allocator::~Allocator()
	{
		delete[] m_nodes;
		delete[] m_freeNodes;
	}

	Allocation Allocator::allocate(uint32 size)
	{
		// Out of allocations?
		if (m_freeOffset == 0)
		{
			return {.offset = Allocation::NO_SPACE,
				.metadata = Allocation::NO_SPACE};
		}

		// Round up to bin index to ensure that alloc >= bin
		// Gives us min bin index that fits the size
		uint32 minBinIndex = SmallFloat::uintToFloatRoundUp(size);

		uint32 minTopBinIndex = minBinIndex >> TOP_BINS_INDEX_SHIFT;
		uint32 minLeafBinIndex = minBinIndex & LEAF_BINS_INDEX_MASK;

		uint32 topBinIndex = minTopBinIndex;
		uint32 leafBinIndex = Allocation::NO_SPACE;

		// If top bin exists, scan its leaf bin. This can fail (NO_SPACE).
		if (m_usedBinsTop & (1 << topBinIndex))
		{
			leafBinIndex =
				findLowestSetBitAfter(m_usedBins[topBinIndex], minLeafBinIndex);
		}

		// If we didn't find space in top bin, we search top bin from +1
		if (leafBinIndex == Allocation::NO_SPACE)
		{
			topBinIndex =
				findLowestSetBitAfter(m_usedBinsTop, minTopBinIndex + 1);

			// Out of space?
			if (topBinIndex == Allocation::NO_SPACE)
			{
				return {.offset = Allocation::NO_SPACE,
					.metadata = Allocation::NO_SPACE};
			}

			// All leaf bins here fit the alloc, since the top bin was rounded
			// up. Start leaf search from bit 0. NOTE: This search can't fail
			// since at least one leaf bit was set because the top bit was set.
			leafBinIndex = tzcnt_nonzero(m_usedBins[topBinIndex]);
		}

		uint32 binIndex = (topBinIndex << TOP_BINS_INDEX_SHIFT) | leafBinIndex;

		// Pop the top node of the bin. Bin top = node.next.
		uint32 nodeIndex = m_binIndices[binIndex];
		Node& node = m_nodes[nodeIndex];
		uint32 nodeTotalSize = node.dataSize;
		node.dataSize = size;
		node.used = true;
		m_binIndices[binIndex] = node.binListNext;
		if (node.binListNext != Node::unused)
			m_nodes[node.binListNext].binListPrev = Node::unused;
		m_freeStorage -= nodeTotalSize;
#ifdef DEBUG_VERBOSE
		printf("Free storage: %u (-%u) (allocate)\n", m_freeStorage,
			nodeTotalSize);
#endif

		// Bin empty?
		if (m_binIndices[binIndex] == Node::unused)
		{
			// Remove a leaf bin mask bit
			m_usedBins[topBinIndex] &= ~(1 << leafBinIndex);

			// All leaf bins empty?
			if (m_usedBins[topBinIndex] == 0)
			{
				// Remove a top bin mask bit
				m_usedBinsTop &= ~(1 << topBinIndex);
			}
		}

		// Push back reminder N elements to a lower bin
		uint32 reminderSize = nodeTotalSize - size;
		if (reminderSize > 0)
		{
			uint32 newNodeIndex =
				insertNodeIntoBin(reminderSize, node.dataOffset + size);

			// Link nodes next to each other so that we can merge them later if
			// both are free And update the old next neighbor to point to the
			// new node (in middle)
			if (node.neighborNext != Node::unused)
				m_nodes[node.neighborNext].neighborPrev = newNodeIndex;
			m_nodes[newNodeIndex].neighborPrev = nodeIndex;
			m_nodes[newNodeIndex].neighborNext = node.neighborNext;
			node.neighborNext = newNodeIndex;
		}

		return {.offset = node.dataOffset, .metadata = nodeIndex};
	}

	void Allocator::free(Allocation allocation)
	{
		ASSERT(allocation.metadata != Allocation::NO_SPACE);
		if (!m_nodes)
			return;

		uint32 nodeIndex = allocation.metadata;
		Node& node = m_nodes[nodeIndex];

		// Double delete check
		ASSERT(node.used == true);

		// Merge with neighbors...
		uint32 offset = node.dataOffset;
		uint32 size = node.dataSize;

		if ((node.neighborPrev != Node::unused) &&
			(m_nodes[node.neighborPrev].used == false))
		{
			// Previous (contiguous) free node: Change offset to previous node
			// offset. Sum sizes
			Node& prevNode = m_nodes[node.neighborPrev];
			offset = prevNode.dataOffset;
			size += prevNode.dataSize;

			// Remove node from the bin linked list and put it in the freelist
			removeNodeFromBin(node.neighborPrev);

			ASSERT(prevNode.neighborNext == nodeIndex);
			node.neighborPrev = prevNode.neighborPrev;
		}

		if ((node.neighborNext != Node::unused) &&
			(m_nodes[node.neighborNext].used == false))
		{
			// Next (contiguous) free node: Offset remains the same. Sum sizes.
			Node& nextNode = m_nodes[node.neighborNext];
			size += nextNode.dataSize;

			// Remove node from the bin linked list and put it in the freelist
			removeNodeFromBin(node.neighborNext);

			ASSERT(nextNode.neighborPrev == nodeIndex);
			node.neighborNext = nextNode.neighborNext;
		}

		uint32 neighborNext = node.neighborNext;
		uint32 neighborPrev = node.neighborPrev;

		// Insert the removed node to freelist
#ifdef DEBUG_VERBOSE
		printf("Putting node %u into freelist[%u] (free)\n", nodeIndex,
			m_freeOffset + 1);
#endif
		m_freeNodes[++m_freeOffset] = nodeIndex;

		// Insert the (combined) free node to bin
		uint32 combinedNodeIndex = insertNodeIntoBin(size, offset);

		// Connect neighbors with the new combined node
		if (neighborNext != Node::unused)
		{
			m_nodes[combinedNodeIndex].neighborNext = neighborNext;
			m_nodes[neighborNext].neighborPrev = combinedNodeIndex;
		}
		if (neighborPrev != Node::unused)
		{
			m_nodes[combinedNodeIndex].neighborPrev = neighborPrev;
			m_nodes[neighborPrev].neighborNext = combinedNodeIndex;
		}
	}

	uint32 Allocator::insertNodeIntoBin(uint32 size, uint32 dataOffset)
	{
		// Round down to bin index to ensure that bin >= alloc
		uint32 binIndex = SmallFloat::uintToFloatRoundDown(size);

		uint32 topBinIndex = binIndex >> TOP_BINS_INDEX_SHIFT;
		uint32 leafBinIndex = binIndex & LEAF_BINS_INDEX_MASK;

		// Bin was empty before?
		if (m_binIndices[binIndex] == Node::unused)
		{
			// Set bin mask bits
			m_usedBins[topBinIndex] |= 1 << leafBinIndex;
			m_usedBinsTop |= 1 << topBinIndex;
		}

		// Take a freelist node and insert on top of the bin linked list (next =
		// old top)
		uint32 topNodeIndex = m_binIndices[binIndex];
		uint32 nodeIndex = m_freeNodes[m_freeOffset--];
#ifdef DEBUG_VERBOSE
		printf(
			"Getting node %u from freelist[%u]\n", nodeIndex, m_freeOffset + 1);
#endif
		m_nodes[nodeIndex] = {.dataOffset = dataOffset,
			.dataSize = size,
			.binListNext = topNodeIndex};
		if (topNodeIndex != Node::unused)
			m_nodes[topNodeIndex].binListPrev = nodeIndex;
		m_binIndices[binIndex] = nodeIndex;

		m_freeStorage += size;
#ifdef DEBUG_VERBOSE
		printf("Free storage: %u (+%u) (insertNodeIntoBin)\n", m_freeStorage,
			size);
#endif

		return nodeIndex;
	}

	void Allocator::removeNodeFromBin(uint32 nodeIndex)
	{
		Node& node = m_nodes[nodeIndex];

		if (node.binListPrev != Node::unused)
		{
			// Easy case: We have previous node. Just remove this node from the
			// middle of the list.
			m_nodes[node.binListPrev].binListNext = node.binListNext;
			if (node.binListNext != Node::unused)
				m_nodes[node.binListNext].binListPrev = node.binListPrev;
		}
		else
		{
			// Hard case: We are the first node in a bin. Find the bin.

			// Round down to bin index to ensure that bin >= alloc
			uint32 binIndex = SmallFloat::uintToFloatRoundDown(node.dataSize);

			uint32 topBinIndex = binIndex >> TOP_BINS_INDEX_SHIFT;
			uint32 leafBinIndex = binIndex & LEAF_BINS_INDEX_MASK;

			m_binIndices[binIndex] = node.binListNext;
			if (node.binListNext != Node::unused)
				m_nodes[node.binListNext].binListPrev = Node::unused;

			// Bin empty?
			if (m_binIndices[binIndex] == Node::unused)
			{
				// Remove a leaf bin mask bit
				m_usedBins[topBinIndex] &= ~(1 << leafBinIndex);

				// All leaf bins empty?
				if (m_usedBins[topBinIndex] == 0)
				{
					// Remove a top bin mask bit
					m_usedBinsTop &= ~(1 << topBinIndex);
				}
			}
		}

		// Insert the node to freelist
#ifdef DEBUG_VERBOSE
		printf("Putting node %u into freelist[%u] (removeNodeFromBin)\n",
			nodeIndex, m_freeOffset + 1);
#endif
		m_freeNodes[++m_freeOffset] = nodeIndex;

		m_freeStorage -= node.dataSize;
#ifdef DEBUG_VERBOSE
		printf("Free storage: %u (-%u) (removeNodeFromBin)\n", m_freeStorage,
			node.dataSize);
#endif
	}

	uint32 Allocator::allocationSize(Allocation allocation) const
	{
		if (allocation.metadata == Allocation::NO_SPACE)
			return 0;
		if (!m_nodes)
			return 0;

		return m_nodes[allocation.metadata].dataSize;
	}

	StorageReport Allocator::storageReport() const
	{
		uint32 largestFreeRegion = 0;
		uint32 freeStorage = 0;

		// Out of allocations? -> Zero free space
		if (m_freeOffset > 0)
		{
			freeStorage = m_freeStorage;
			if (m_usedBinsTop)
			{
				uint32 topBinIndex = 31 - lzcnt_nonzero(m_usedBinsTop);
				uint32 leafBinIndex =
					31 - lzcnt_nonzero(m_usedBins[topBinIndex]);
				largestFreeRegion = SmallFloat::floatToUint(
					(topBinIndex << TOP_BINS_INDEX_SHIFT) | leafBinIndex);
				ASSERT(freeStorage >= largestFreeRegion);
			}
		}

		return {.totalFreeSpace = freeStorage,
			.largestFreeRegion = largestFreeRegion};
	}

	StorageReportFull Allocator::storageReportFull() const
	{
		StorageReportFull report;
		for (uint32 i = 0; i < NUM_LEAF_BINS; i++)
		{
			uint32 count = 0;
			uint32 nodeIndex = m_binIndices[i];
			while (nodeIndex != Node::unused)
			{
				nodeIndex = m_nodes[nodeIndex].binListNext;
				count++;
			}
			report.freeRegions[i] = {
				.size = SmallFloat::floatToUint(i), .count = count};
		}
		return report;
	}
} // namespace OffsetAllocator

/* OFFSET ALLOCATOR */

/* FROM OTHER LIBRARIES */

#define ATHENA_CAST_TO_CONTEXT(ctx) static_cast<athena_context_t*>(ctx.m_p_data)
#define ATHENA_CAST_TO_SESSION(ctx) static_cast<athena_session_t*>(ctx.m_p_data)

class athena_string_streamer_t;
class athena_string_manager_t;
class athena_parser_html_t;
class athena_parser_css_t;
class athena_session_t;
class athena_context_t;

/* TYPEDEF */

using athena_string_streaming_t = etl::string<ATHENA_DEF_STREAMING_STRING_SIZE>;
using athena_string_path_t = etl::string<ATHENA_DEF_OS_PATH_LENGTH>;
using athena_string_tag_t = etl::string<ATHENA_DEF_HTML_MAX_TAG_LENGTH>;
using athena_string_tag_attribute_t =
	etl::string<ATHENA_DEF_HTML_MAX_TAG_ATTRIBUTE_LENGTH>;

/* TYPEDEF */

/* ENUM */

enum athena_validation_type_e
{
	kType_Context,
	kType_Session,
	kType_Unknown = -1
};

enum athena_html_tag_type_e
{
	kTag_TITLE,
	kTag_NEXTID,
	kTag_A,
	kTag_ISINDEX,
	kTag_PLAINTEXT,
	kTag_LISTING,
	kTag_P,
	kTag_H1,
	kTag_H2,
	kTag_H3,
	kTag_H4,
	kTag_H5,
	kTag_H6,
	kTag_ADDRESS,
	kTag_UL,
	kTag_LI,
	kTag_HP1,
	kTag_HP2,
	kTag_HP3,
	kTag_HP4,
	kTag_HP5,
	kTag_HP6,
	kTag_EndOfEnum
};

/* ENUM */

/* FUNCTION */

athena_string_tag_t athena_tag_to_string(athena_html_tag_type_e type)
{
	switch (type)
	{
	case athena_html_tag_type_e::kTag_A:
	{
		return "a";
	}
	case athena_html_tag_type_e::kTag_ADDRESS:
	{
		return "address";
	}
	case athena_html_tag_type_e::kTag_H1:
	{
		return "h1";
	}
	case athena_html_tag_type_e::kTag_H2:
	{
		return "h2";
	}
	case athena_html_tag_type_e::kTag_H3:
	{
		return "h3";
	}
	case athena_html_tag_type_e::kTag_H4:
	{
		return "h4";
	}
	case athena_html_tag_type_e::kTag_H5:
	{
		return "h5";
	}
	case athena_html_tag_type_e::kTag_H6:
	{
		return "h6";
	}
	case athena_html_tag_type_e::kTag_HP1:
	{
		return "hp1";
	}
	case athena_html_tag_type_e::kTag_HP2:
	{
		return "hp2";
	}
	case athena_html_tag_type_e::kTag_HP3:
	{
		return "hp3";
	}
	case athena_html_tag_type_e::kTag_HP4:
	{
		return "hp4";
	}
	case athena_html_tag_type_e::kTag_HP5:
	{
		return "hp5";
	}
	case athena_html_tag_type_e::kTag_HP6:
	{
		return "hp6";
	}
	case athena_html_tag_type_e::kTag_ISINDEX:
	{
		return "isindex";
	}
	case athena_html_tag_type_e::kTag_LI:
	{
		return "li";
	}
	case athena_html_tag_type_e::kTag_LISTING:
	{
		return "listing";
	}
	case athena_html_tag_type_e::kTag_NEXTID:
	{
		return "nextid";
	}
	case athena_html_tag_type_e::kTag_P:
	{
		return "p";
	}
	case athena_html_tag_type_e::kTag_PLAINTEXT:
	{
		return "plaintext";
	}
	case athena_html_tag_type_e::kTag_TITLE:
	{
		return "title";
	}
	case athena_html_tag_type_e::kTag_UL:
	{
		return "ul";
	}
	default:
	{
		return "";
	}
	}
}

/* FUNCTION */

/* CLASS */

class athena_string_manager_t
{
public:
	athena_string_manager_t() : m_allocated_strings_count{} {}
	~athena_string_manager_t() {}

	const char* allocate_string()
	{
		const char* p_result{};
		if (this->m_allocated_strings_count >=
			ATHENA_DEF_STRING_STORAGE_SIZE - 1)
			return p_result;

		p_result = this->m_storage[this->m_allocated_strings_count].data();

		return p_result;
	}

private:
	int m_allocated_strings_count;
	etl::vector<etl::string<ATHENA_DEF_STRING_STORAGE_LENGTH>,
		ATHENA_DEF_STRING_STORAGE_SIZE>
		m_storage;
};

class athena_parser_html_t
{
public:
	athena_parser_html_t() {}
	~athena_parser_html_t() {}

	void parse(athena_html_parser_type_e type) {}

private:
};

class athena_parser_css_t
{
public:
	athena_parser_css_t() {}
	~athena_parser_css_t() {}

	void parse(athena_css_parser_type_e type) {}

private:
};

class athena_dom_tree_t
{
public:
	athena_dom_tree_t() {}
	~athena_dom_tree_t() {}
};

class athena_session_t
{
public:
	athena_session_t() : m_session_id{-1} {}
	~athena_session_t() {}

	void set_id(int session_id) { this->m_session_id = session_id; }
	int get_id() const noexcept { return this->m_session_id; }

	void clear_my_data()
	{
		std::memset(this->m_csses.data(), 0,
			ATHENA_DEF_OS_PATH_LENGTH * ATHENA_DEF_MAX_CSS_FILES_PER_SESSION);
		std::memset(this->m_html_path.data(), 0, ATHENA_DEF_OS_PATH_LENGTH);
		this->m_session_id = -1;
	}

	bool is_deallocated()
	{
		return this->m_session_id == -1 && this->m_html_path.empty();
	};

private:
	int m_session_id;
	athena_string_path_t m_html_path;
	etl::vector<athena_string_path_t, ATHENA_DEF_MAX_CSS_FILES_PER_SESSION>
		m_csses;
};

class athena_resource_manager_t
{
public:
	athena_resource_manager_t()
	{
		this->init_string_to_tags();
		this->init_tags_to_string();
	}
	~athena_resource_manager_t() {}

	const char* convert_tag_type_to_string(athena_html_tag_type_e tag)
	{
		return this->m_html_tags_type_to_string[tag].c_str();
	}

	athena_html_tag_type_e convert_string_to_tag_type(const char* str)
	{
		assert(str && "must be a valid string!");
		assert(strlen(str) && "must be a not empty string!");

		return this->m_html_string_to_tags_type.at(str);
	}

private:
	void init_tags_to_string()
	{
		this->m_html_tags_type_to_string[athena_html_tag_type_e::kTag_A] = "a";
		this->m_html_tags_type_to_string[athena_html_tag_type_e::kTag_TITLE] =
			"title";
		this->m_html_tags_type_to_string[athena_html_tag_type_e::kTag_NEXTID] =
			"nextid";
		this->m_html_tags_type_to_string[athena_html_tag_type_e::kTag_ISINDEX] =
			"isindex";
		this->m_html_tags_type_to_string[athena_html_tag_type_e::kTag_PLAINTEXT] =
			"plaintext";
		this->m_html_tags_type_to_string[athena_html_tag_type_e::kTag_LISTING] =
			"listing";
		this->m_html_tags_type_to_string[athena_html_tag_type_e::kTag_P] = "p";
		this->m_html_tags_type_to_string[athena_html_tag_type_e::kTag_H1] = "h1";
		this->m_html_tags_type_to_string[athena_html_tag_type_e::kTag_H2] = "h2";
		this->m_html_tags_type_to_string[athena_html_tag_type_e::kTag_H3] = "h3";
		this->m_html_tags_type_to_string[athena_html_tag_type_e::kTag_H4] = "h4";
		this->m_html_tags_type_to_string[athena_html_tag_type_e::kTag_H5] = "h5";
		this->m_html_tags_type_to_string[athena_html_tag_type_e::kTag_H6] = "h6";
		this->m_html_tags_type_to_string[athena_html_tag_type_e::kTag_ADDRESS] =
			"address";
		this->m_html_tags_type_to_string[athena_html_tag_type_e::kTag_UL] = "ul";
		this->m_html_tags_type_to_string[athena_html_tag_type_e::kTag_LI] = "li";
		this->m_html_tags_type_to_string[athena_html_tag_type_e::kTag_HP1] = "hp1";
		this->m_html_tags_type_to_string[athena_html_tag_type_e::kTag_HP2] = "hp2";
		this->m_html_tags_type_to_string[athena_html_tag_type_e::kTag_HP3] = "hp3";
		this->m_html_tags_type_to_string[athena_html_tag_type_e::kTag_HP4] = "hp4";
		this->m_html_tags_type_to_string[athena_html_tag_type_e::kTag_HP5] = "hp5";
		this->m_html_tags_type_to_string[athena_html_tag_type_e::kTag_HP6] = "hp6";
	}

	void init_string_to_tags() {}

private:
	etl::array<athena_string_tag_t, athena_html_tag_type_e::kTag_EndOfEnum>
		m_html_tags_type_to_string;
	etl::unordered_map<athena_string_tag_t, athena_html_tag_type_e,
		athena_html_tag_type_e::kTag_EndOfEnum>
		m_html_string_to_tags_type;
	athena_string_manager_t m_manager_string;
};

class athena_context_t
{
public:
	athena_context_t() : m_active_sessions{} {}
	~athena_context_t() {}

	athena_session_t* allocate_session()
	{
		athena_session_t* p_result{};
		if (this->m_active_sessions >= ATHENA_DEF_SESSION_COUNT - 1)
			return p_result;

		p_result = &this->m_sessions[this->m_active_sessions];

		p_result->set_id(this->m_active_sessions);
		++this->m_active_sessions;

		return p_result;
	}

	void deallocate_session(athena_session_t* p_session)
	{
		assert(p_session && "must pass a valid session");

		if (p_session)
		{
			p_session->clear_my_data();
		}

		--this->m_active_sessions;
	}

	athena_session_t* get_session(int session_id)
	{
		assert((session_id >= 0 && session_id < ATHENA_DEF_SESSION_COUNT) &&
			"session_id must be greater or equal to 0 and less than "
			"ATHENA_DEF_SESSION_COUNT!");

		athena_session_t* p_result = &this->m_sessions[session_id];

		assert(p_result->get_id() == session_id && "class has different data!");

		return p_result;
	}

	void shutdown_all_sessions()
	{
		if (!this->m_active_sessions)
			return;

		int current_sessions = this->m_active_sessions;
		for (int i = 0; i < current_sessions; ++i)
		{
			athena_session_t* p_session = &this->m_sessions[i];
			this->deallocate_session(p_session);
		}

		assert(this->m_active_sessions == 0);
	}

private:
	int m_active_sessions;
	athena_parser_html_t m_parser_html;
	athena_parser_css_t m_parser_css;
	athena_resource_manager_t m_resource_manager;
	etl::array<athena_session_t, ATHENA_DEF_SESSION_COUNT> m_sessions;
};

/* CLASS */

/* API */

athena_handle_t athena_initialize_context()
{
	athena_handle_t library;

	library.m_p_data = new athena_context_t();
	library.m_type = athena_validation_type_e::kType_Context;

	return library;
}

void athena_shutdown_context(athena_handle_t context)
{
	assert(
		context.m_p_data && "can't shutdown context because data is nullptr!");

	athena_shutdown_all_sessions(context);

	athena_context_t* p_context = ATHENA_CAST_TO_CONTEXT(context);

	delete p_context;
}

void athena_shutdown_all_sessions(athena_handle_t context)
{
	assert(context.m_p_data &&
		"can't shutdown all sessions because context contains invalid field "
		"m_p_data");

	athena_context_t* p_context = ATHENA_CAST_TO_CONTEXT(context);

	p_context->shutdown_all_sessions();
}
