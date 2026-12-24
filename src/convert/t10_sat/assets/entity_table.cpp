#include <std_include.hpp>
#include "entity_table.hpp"

namespace zonetool::t10::converter::sat::entity_table
{
	target::MapEntsEntityTable convert(const MapEntsEntityTable& source, utils::memory::allocator& allocator)
	{
		target::MapEntsEntityTable result{};
		result.itemCount = source.itemCount;
		result.keyCount = source.keyCount;
		result.guidCount = source.guidCount;
		result.vectorCount = source.vectorCount;
		result.stringPoolSize = source.stringPoolSize;
		result.items = convert_array<unsigned int>(source.items, source.itemCount, allocator, [](const unsigned int item, unsigned int& packed)
		{
			const auto first = item >> 31;
			const auto type = item >> 28 & 7;
			const auto key = item >> 20 & 0xFF;
			const auto data = item & 0xFFFFF;
			packed = first << 31 | type << 29 | key << 21 | data;
		});
		result.keys = source.keys;
		result.guids = same_layout<target::MapEntsGuid>(source.guids);
		result.vectors = source.vectors;
		result.stringPool = source.stringPool;
		return result;
	}
}
