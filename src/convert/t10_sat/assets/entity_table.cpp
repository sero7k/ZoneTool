#include <std_include.hpp>
#include "entity_table.hpp"

namespace zonetool::t10::converter::sat::entity_table
{
	namespace
	{
		bool is_script_vehicle(const MapEntsEntityTable& source, const std::span<const unsigned int> entity)
		{
			return std::ranges::any_of(entity, [&](const unsigned int item)
			{
				const auto type = item >> 28 & 7;
				const auto key = item >> 20 & 0xFF;
				return type == 0 && source.keys[key] == MAPENTS_ENTITY_KEY_CLASSNAME
					&& source.stringPool + (item & 0xFFFFF) == "script_vehicle"sv;
			});
		}

		std::vector<unsigned int> remove_script_vehicles(const MapEntsEntityTable& source)
		{
			std::vector<unsigned int> items;
			auto removed = 0u;
			for (auto begin = 0u; begin < source.itemCount;)
			{
				auto end = begin + 1;
				while (end < source.itemCount && !(source.items[end] >> 31))
				{
					end++;
				}

				const std::span<const unsigned int> entity(source.items + begin, end - begin);
				if (is_script_vehicle(source, entity))
				{
					removed++;
				}
				else
				{
					items.insert(items.end(), entity.begin(), entity.end());
				}

				begin = end;
			}

			if (removed)
			{
				ZONETOOL_WARNING("%u script_vehicle entities are lost, vehicles are not converted", removed);
			}

			return items;
		}
	}

	target::MapEntsEntityTable convert(const MapEntsEntityTable& source, utils::memory::allocator& allocator)
	{
		target::MapEntsEntityTable result{};
		const auto items = remove_script_vehicles(source);
		result.itemCount = static_cast<unsigned int>(items.size());
		result.keyCount = source.keyCount;
		result.guidCount = source.guidCount;
		result.vectorCount = source.vectorCount;
		result.stringPoolSize = source.stringPoolSize;
		result.items = convert_array<unsigned int>(items.data(), result.itemCount, allocator, [](const unsigned int item, unsigned int& packed)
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
