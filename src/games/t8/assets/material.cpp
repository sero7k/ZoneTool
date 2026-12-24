#include <std_include.hpp>
#include "material.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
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
					reader.read_array(entry, 15);
				}
			}
		}

		reader.push_stream(XFILE_BLOCK_PHYSICAL);
		reader.read_array(data.data, 0xFF, data.dataSize);
		reader.pop_stream();
	}

	void read_texture_table(zone_reader& reader, MaterialTextureDef*& field, const std::uint8_t count)
	{
		const auto textures = reader.read_array(field, 7, count);
		for (auto i = 0u; textures && i < count; i++)
		{
			check_layout(reader, textures[i], {&textures[i].image});
			reader.read_asset(ASSET_TYPE_IMAGE, textures[i].image);
		}
	}

	namespace
	{
		void read_image_set(zone_reader& reader, MaterialImageSet*& field)
		{
			const auto set = reader.read_array(field, 7);
			if (!set)
			{
				return;
			}

			reader.read_array(set->indices, 63, set->indexCount);
			const auto images = reader.read_array(set->images, 7, set->imageCount);
			for (auto i = 0u; images && i < set->imageCount; i++)
			{
				reader.read_asset(ASSET_TYPE_IMAGE, images[i].image);
			}
		}
	}

	void material::read(zone_reader& reader, Material* asset)
	{
		read_physical_data(reader, asset->physicalData);
		reader.read_asset(ASSET_TYPE_TECHSET, asset->techniqueSet);

		read_texture_table(reader, asset->textureTable, asset->textureCount);
		reader.read_array(asset->samplerTable, 0xF, asset->samplerCount);

		for (auto& sets : asset->imageSets)
		{
			for (auto& set : sets)
			{
				read_image_set(reader, set);
			}
		}
	}
}
