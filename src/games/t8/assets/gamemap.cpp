#include <std_include.hpp>
#include "gamemap.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
{
	namespace
	{
		void read_links(zone_reader& reader, GameMapLink*& field, const std::uint32_t count)
		{
			const auto links = reader.read_array(field, 7, count);
			for (auto i = 0u; links && i < count; i++)
			{
				if (links[i].type < 0)
				{
					reader.read_array(links[i].data.values.values, 1, links[i].data.values.count);
				}
			}
		}

		void read_grid(zone_reader& reader, TacticalGrid*& field)
		{
			const auto grid = reader.read_array(field, 7);
			if (!grid)
			{
				return;
			}

			check_layout(reader, *grid, {&grid->points, &grid->distances, &grid->nodes, &grid->regions});
			reader.read_array(grid->points, 3, grid->pointCount);
			reader.read_array(grid->distances, 1, grid->pointCount);
			read_links(reader, grid->nodes, grid->nodeCount);

			const auto regions = reader.read_array(grid->regions, 7, grid->regionCount);
			for (auto i = 0u; regions && i < grid->regionCount; i++)
			{
				reader.read_array(regions[i].points, 1, regions[i].pointCount);
			}
		}
	}

	void game_map::read(zone_reader& reader, GameMap* asset)
	{
		auto& data = asset->data;
		check_layout(reader, *asset, {&data.entities, &data.runtimeData, &data.data, &data.links, &asset->grid, &asset->tables[0], &asset->tables[1]});

		const auto entity_count = data.entityCount + 0x80;
		const auto entities = reader.read_array(data.entities, 7, entity_count);
		for (auto i = 0u; entities && i < entity_count; i++)
		{
			reader.read_array(entities[i].values, 3, entities[i].valueCount);
		}

		reader.push_stream(XFILE_BLOCK_RUNTIME_VIRTUAL);
		reader.read_array(data.runtimeData, 15, entity_count);
		reader.pop_stream();

		reader.read_array(data.data, 0, data.dataSize);

		read_links(reader, data.links, data.linkCount);
		read_grid(reader, asset->grid);

		for (auto& table : asset->tables)
		{
			reader.read_array(table, 7);
		}
	}
}
