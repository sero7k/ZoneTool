#include <std_include.hpp>
#include "terraingfx.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
{
	namespace
	{
		void read_terrain_gfx_unknown18_unknown8_unknown0(zone_reader& reader, TerrainGfxUnknown18Unknown8Unknown0& value)
		{
			reader.read_array(value.unknown0, 0x7F, value.unknown0Count);
			reader.read_array(value.unknown28, 0x7F, value.unknown28Count);
			reader.read_array(value.unknown60, 1, value.unknown60Count);
			reader.read_asset(ASSET_TYPE_STREAMKEY, value.unknown88);
		}

		void read_terrain_gfx_unknown18_unknown10(zone_reader& reader, TerrainGfxUnknown18Unknown10& value)
		{
			reader.read_asset(ASSET_TYPE_MATERIAL, value.unknown48);
		}

		void read_terrain_gfx_unknown18_unknown48_unknown8_unknown8_unknown0(zone_reader& reader, TerrainGfxUnknown18Unknown48Unknown8Unknown8Unknown0& value)
		{
			reader.read_asset(ASSET_TYPE_MATERIAL, value.unknown48);
		}

		void read_terrain_gfx_unknown18_unknown48(zone_reader& reader, TerrainGfxUnknown18Unknown48& value)
		{
			const auto unknown8 = reader.read_array(value.unknown8, 7, value.unknown8Count);
			for (auto i = 0ull; unknown8 && i < value.unknown8Count; i++)
			{
				const auto unknown8_data = reader.read_array(unknown8[i].unknown8, 15, unknown8[i].unknown8Count * unknown8[i].unknown0);
				for (auto j = 0ull; unknown8_data && j < unknown8[i].unknown8Count * unknown8[i].unknown0; j++)
				{
					if (const auto unknown0 = reader.read_array(unknown8_data[j].unknown0, 15))
					{
						read_terrain_gfx_unknown18_unknown48_unknown8_unknown8_unknown0(reader, *unknown0);
					}
					read_terrain_gfx_unknown18_unknown8_unknown0(reader, unknown8_data[j].unknown8);
				}
			}
		}

		void read_terrain_gfx_unknown18(zone_reader& reader, TerrainGfxUnknown18& value)
		{
			const auto unknown8 = reader.read_array(value.unknown8, 15, value.unknown8Count);
			for (auto i = 0ull; unknown8 && i < value.unknown8Count; i++)
			{
				read_terrain_gfx_unknown18_unknown8_unknown0(reader, unknown8[i]);
			}

			const auto unknown10 = reader.read_array(value.unknown10, 15, value.unknown8Count);
			for (auto i = 0ull; unknown10 && i < value.unknown8Count; i++)
			{
				read_terrain_gfx_unknown18_unknown10(reader, unknown10[i]);
			}

			reader.read_array(value.unknown20, 1, value.unknown20Count);
			read_terrain_gfx_unknown18_unknown48(reader, value.unknown48);
			reader.read_array(value.unknownD8, 3, value.unknownD8Count);
			reader.read_array(value.unknown130, 3, value.unknown130Count);

			const auto unknown118 = reader.read_array(value.unknown118, 7, value.unknown118Count);
			for (auto i = 0ull; unknown118 && i < value.unknown118Count; i++)
			{
				reader.read_asset(ASSET_TYPE_MATERIAL, unknown118[i].unknown0);
				reader.read_array(unknown118[i].unknown8, 1);
			}

			reader.read_array(value.unknown140, 1, value.unknown140Count);
		}

		void read_terrain_gfx_unknown28(zone_reader& reader, TerrainGfxUnknown28& value)
		{
			reader.read_asset(ASSET_TYPE_IMAGE, value.unknown0);
			reader.read_asset(ASSET_TYPE_IMAGE, value.unknown8);
			reader.read_asset(ASSET_TYPE_IMAGE, value.unknown10);
		}
	}

	void terrain_gfx::read(zone_reader& reader, TerrainGfx* asset)
	{
		const auto unknown18 = reader.read_array(asset->unknown18, 7, asset->unknown18Count);
		for (auto i = 0ull; unknown18 && i < asset->unknown18Count; i++)
		{
			read_terrain_gfx_unknown18(reader, unknown18[i]);
		}

		const auto unknown28 = reader.read_array(asset->unknown28, 7, asset->unknown28Count);
		for (auto i = 0ull; unknown28 && i < asset->unknown28Count; i++)
		{
			read_terrain_gfx_unknown28(reader, unknown28[i]);
		}

		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown30);
		for (auto& entry : asset->unknown38)
		{
			reader.read_asset(ASSET_TYPE_IMAGE, entry.unknown0);
		}

		const auto unknown90 = reader.read_array(asset->unknown90, 7, asset->unknown90Count);
		for (auto i = 0ull; unknown90 && i < asset->unknown90Count; i++)
		{
			reader.read_asset(ASSET_TYPE_IMAGE, unknown90[i].unknown0);
			reader.read_asset(ASSET_TYPE_IMAGE, unknown90[i].unknown20);
		}

		reader.read_asset_array(ASSET_TYPE_IMAGE, asset->unknownA0, asset->unknownA0Count);
		reader.read_array(asset->unknownB0, 3, asset->unknownB0Count);
	}
}
