#include <std_include.hpp>
#include "clipmap.hpp"

namespace zonetool::sat
{
	template <typename Walk>
	void clip_map::walk(Walk walk, clipMap_t& asset)
	{
		walk.asset(ASSET_TYPE_MAP_ENTS, asset.mapEnts);

		const auto record_count = asset.unknown21FD + asset.unknown21FE;
		if (const auto records = walk.array(asset.unknown10, record_count, 7))
		{
			for (auto i = 0; i < record_count; i++)
			{
				auto& record = records[i];
				if (const auto entries = walk.shared_array(record.entries, record.entryCount, 7))
				{
					for (auto j = 0u; j < record.entryCount; j++)
					{
						walk_bytes(walk, entries[j].data, 0x10 * entries[j].count, 3);
					}
				}

				walk.asset(ASSET_TYPE_MATERIAL, record.material);
				walk.asset(ASSET_TYPE_MATERIAL, record.unknown58);
				walk.asset(ASSET_TYPE_TIMELAPSESKY, record.timeLapseSky);
				walk.asset(ASSET_TYPE_LIGHTSTATE, record.lightState);
			}
		}

		walk.array(asset.havokWorldShapeData, asset.havokWorldShapeDataSize, 15);
		walk_bytes(walk, asset.unknown20, 0x10 * asset.unknown21FC, 7);
		walk_bytes(walk, asset.unknown28, 0x2018, 3);

		if (const auto records = walk.array(asset.unknown60, asset.unknown68, 7))
		{
			for (auto i = 0u; i < asset.unknown68; i++)
			{
				walk_bytes(walk, records[i].unknown10, 0x10 * records[i].count, 7);
				walk.array(records[i].unknown18, records[i].count, 3);
			}
		}

		walk.string(asset.unknown30);
		walk.string(asset.mapName);
		walk.asset(ASSET_TYPE_WEATHERMAP, asset.weatherMap);
		walk_asset_array(walk, ASSET_TYPE_LIGHTSTATE, asset.lightStates, asset.lightStateCount);
		walk.asset(ASSET_TYPE_SNDACOUSTICS, asset.acoustics);

		if (const auto cells = walk.shared_array(asset.indoorExclusionCells, 0x400, 7))
		{
			for (auto i = 0; i < 0x400; i++)
			{
				if (const auto tiles = walk.array(cells[i].tiles, cells[i].tileCount, 7))
				{
					for (auto j = 0u; j < cells[i].tileCount; j++)
					{
						walk.asset(ASSET_TYPE_INDOOREXCLUSIONTILE, tiles[j].tile);
						walk.shared_array(tiles[j].unknown8, 0x10, 3);
					}
				}
			}
		}
	}

	void clip_map::init(const std::string& name, zone_memory* mem)
	{
		walked_asset::init(name, mem);

		auto* asset = static_cast<clipMap_t*>(this->pointer());
		if (!this->referenced() && asset && asset->mapName)
		{
			asset->mapName = mem->duplicate_string(renamed_text_name(asset->mapName));
		}
	}

	template class walked_asset<clip_map, clipMap_t, ASSET_TYPE_CLIPMAP>;
}
