#include <std_include.hpp>
#include "material.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
{
	namespace
	{
		void read_physical_data(zone_reader& reader, MaterialPhysicalData& data)
		{
			check_pointers(reader, &data, offsetof(MaterialPhysicalData, entrySets), {});
			for (auto& field : data.entrySets)
			{
				if (const auto entry_set = reader.read_array(field, 7))
				{
					for (auto& entry : entry_set->entries)
					{
						reader.read_array(entry, 3);
					}
				}
			}

			reader.push_stream(XFILE_BLOCK_PHYSICAL);
			reader.read_array(data.data, 0xFF, data.dataSize);
			reader.pop_stream();
		}
	}

	void material::read(zone_reader& reader, Material* asset)
	{
		check_pointers(reader, asset, offsetof(Material, physicalData), {&asset->techniqueSet, &asset->textureTable, &asset->samplerTable});
		read_physical_data(reader, asset->physicalData);
		reader.read_asset(ASSET_TYPE_TECHSET, asset->techniqueSet);

		const auto textures = reader.read_array(asset->textureTable, 7, asset->textureCount);
		for (auto i = 0u; textures && i < asset->textureCount; i++)
		{
			check_layout(reader, textures[i], {&textures[i].image});
			reader.read_asset(ASSET_TYPE_IMAGE, textures[i].image);
		}

		reader.read_array(asset->samplerTable, 0xF, asset->samplerCount);
	}
}
