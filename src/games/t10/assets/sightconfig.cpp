#include <std_include.hpp>
#include "sightconfig.hpp"

namespace zonetool::t10
{
	namespace
	{
		template <typename Walk, typename T>
		void walk_element_key(Walk& walk, T& element) // sub_28A1560
		{
			if constexpr (std::is_same_v<Walk, read_walk>)
			{
				walk.push_stream(XFILE_BLOCK_TEMP);
				walk.reader.align(7);
				const auto key = *walk.reader.template read<std::uint64_t>();
				walk.pop_stream();

				if (!(key >> 62 & 1))
				{
					add_keyed_pointer(key & 0x1FFFFFFFFFFFFFFFull, &element);
				}
			}
			else if constexpr (std::is_same_v<Walk, write_walk>)
			{
				auto key = 3ull << 61; // no key
				walk.push_stream(XFILE_BLOCK_TEMP);
				walk.buf->align(7);
				walk.buf->write(&key);
				walk.pop_stream();
			}
		}

		template <typename Walk, typename T>
		void walk_element_reference(Walk& walk, T*& field)
		{
			if constexpr (std::is_same_v<Walk, read_walk>)
			{
				if (field)
				{
					field = static_cast<T*>(find_keyed_pointer(reinterpret_cast<std::uint64_t>(field) & 0x1FFFFFFFFFFFFFFFull));
				}
			}
			else if constexpr (std::is_same_v<Walk, write_walk>)
			{
				if (field)
				{
					ZONETOOL_WARNING("dropped a sightconfig entry reference");
					field = nullptr;
				}
			}
		}
	}

	template <typename Walk>
	void sight_config::walk(Walk walk, SightConfig& asset)
	{
		if (const auto entries = walk.array(asset.entries, asset.entryCount, 7))
		{
			for (auto i = 0; i < asset.entryCount; i++)
			{
				auto& data = entries[i].data;
				walk_element_key(walk, entries[i]);

				if (entries[i].type == 1)
				{
					walk_element_reference(walk, data.unknown0);
				}
				else if (entries[i].type == 2)
				{
					walk_element_reference(walk, data.shapeList.unknown0);
					walk.array(data.shapeList.unknown10, data.shapeList.count, 3);
				}
			}
		}
	}

	template class walked_asset<sight_config, SightConfig, ASSET_TYPE_SIGHTCONFIG>;
}
