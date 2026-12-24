#include <std_include.hpp>
#include "world.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
{
	void com_world::read(zone_reader& reader, ComWorld* asset)
	{
		check_layout(reader, *asset, {&asset->primaryLights, &asset->lightExploders, &asset->sunVolumeProbeCounts, &asset->probeGuids, &asset->probeExploders});

		const auto lights = reader.read_array(asset->primaryLights, 15, asset->primaryLightCount);
		for (auto i = 0u; lights && i < asset->primaryLightCount; i++)
		{
			check_layout(reader, lights[i], {});
		}

		const auto light_exploders = reader.read_array(asset->lightExploders, 7, asset->lightExploderCount);
		for (auto i = 0u; light_exploders && i < asset->lightExploderCount; i++)
		{
			check_layout(reader, light_exploders[i], {&light_exploders[i].triggerData});
			reader.read_array(light_exploders[i].triggerData, 3, light_exploders[i].triggerCount);
		}

		reader.read_array(asset->sunVolumeProbeCounts, 3, asset->sunVolumeCount);
		reader.read_array(asset->probeGuids, 3, asset->probeCount);

		const auto probe_exploders = reader.read_array(asset->probeExploders, 7, asset->probeExploderCount);
		for (auto i = 0u; probe_exploders && i < asset->probeExploderCount; i++)
		{
			check_layout(reader, probe_exploders[i], {&probe_exploders[i].triggerData});
			reader.read_array(probe_exploders[i].triggerData, 3, probe_exploders[i].triggerCount);
		}
	}

	void cpu_occlusion_data::read(zone_reader& reader, CpuOcclusionData* asset)
	{
		check_layout(reader, *asset, {&asset->entries, &asset->unknown28, &asset->unknown38, &asset->names, &asset->runtimeData1, &asset->runtimeData2});

		const auto entries = reader.read_array(asset->entries, 7, asset->entryCount);
		for (auto i = 0; entries && i < asset->entryCount; i++)
		{
			check_layout(reader, entries[i], {&entries[i].vertices, &entries[i].indices, &entries[i].planes});
			reader.read_array(entries[i].vertices, 3, entries[i].vertexCount);
			reader.read_array(entries[i].indices, 3, entries[i].indexCount);
			reader.read_array(entries[i].planes, 3, entries[i].planeCount);
		}

		require_empty("unknown28", asset->unknown28Count, asset->unknown28);
		require_empty("unknown38", asset->unknown38Count, asset->unknown38);
		reader.read_array(asset->names, 3, asset->nameCount);

		reader.push_stream(XFILE_BLOCK_RUNTIME_VIRTUAL);
		reader.read_array(asset->runtimeData1, 63, asset->entryCount);
		reader.pop_stream();

		reader.push_stream(XFILE_BLOCK_RUNTIME_VIRTUAL);
		reader.read_array(asset->runtimeData2, 63, asset->entryCount);
		reader.pop_stream();
	}

	void glasses::read(zone_reader& reader, Glasses* asset)
	{
		check_layout(reader, *asset, {&asset->entries, &asset->data});
		const auto entries = reader.read_array(asset->entries, 7, asset->entryCount);
		for (auto i = 0u; entries && i < asset->entryCount; i++)
		{
			check_layout(reader, entries[i], {&entries[i].def, &entries[i].outline});
			if (const auto def = reader.read_array(entries[i].def, 7))
			{
				check_layout(reader, *def, {&def->materials[0], &def->materials[1], &def->materials[2], &def->effects[0], &def->effects[1]});
				for (auto& material : def->materials)
				{
					reader.read_asset(ASSET_TYPE_MATERIAL, material);
				}

				for (auto& effect : def->effects)
				{
					reader.read_asset(ASSET_TYPE_FX, effect);
				}
			}

			reader.read_array(entries[i].outline, 3, entries[i].outlineCount);
		}

		reader.push_stream(XFILE_BLOCK_MEMMAPPED);
		reader.read_array(asset->data, 0, asset->dataSize);
		reader.pop_stream();
	}

	void static_level_fx_list::read(zone_reader& reader, StaticLevelFxList* asset)
	{
		check_layout(reader, *asset, {&asset->effects, &asset->strings});
		const auto effects = reader.read_array(asset->effects, 7, asset->effectCount);
		for (auto i = 0u; effects && i < asset->effectCount; i++)
		{
			auto& effect = effects[i];
			check_layout(reader, effect, {&effect.effect, &effect.name, &effect.targets});
			reader.read_asset(ASSET_TYPE_FX, effect.effect);
			reader.read_string(effect.name);

			const auto targets = reader.read_array(effect.targets, 7, effect.targetCount);
			for (auto j = 0u; targets && j < effect.targetCount; j++)
			{
				check_layout(reader, targets[j], {&targets[j].name});
				reader.read_string(targets[j].name);
			}
		}

		const auto strings = reader.read_array(asset->strings, 7, asset->stringCount);
		for (auto i = 0u; strings && i < asset->stringCount; i++)
		{
			reader.read_string(strings[i]);
		}
	}

	void streamer_world::read(zone_reader& reader, StreamerWorld* asset)
	{
		check_layout(reader, *asset, {&asset->tables[0].indices, &asset->tables[1].indices, &asset->tables[2].indices,
			&asset->tables[3].indices, &asset->triples, &asset->groups, &asset->valueLists, &asset->records, &asset->values1, &asset->values2});
		for (auto& table : asset->tables)
		{
			reader.read_array(table.indices, 3, table.indexCount);
		}

		reader.read_array(asset->triples, 3, asset->triplesCount);

		const auto groups = reader.read_array(asset->groups, 7, asset->groupCount);
		for (auto i = 0ull; groups && i < asset->groupCount; i++)
		{
			check_layout(reader, groups[i], {&groups[i].records});
			const auto records = reader.read_array(groups[i].records, 7, groups[i].recordCount);
			for (auto j = 0ull; records && j < groups[i].recordCount; j++)
			{
				check_layout(reader, records[j], {&records[j].values});
				reader.read_array(records[j].values, 3, records[j].valueCount);
			}
		}

		const auto lists = reader.read_array(asset->valueLists, 7, asset->valueListCount);
		for (auto i = 0ull; lists && i < asset->valueListCount; i++)
		{
			check_layout(reader, lists[i], {&lists[i].values});
			reader.read_array(lists[i].values, 7, lists[i].valueCount);
		}

		reader.read_array(asset->records, 7, asset->recordCount);
		reader.read_array(asset->values1, 3, asset->values1Count);
		reader.read_array(asset->values2, 3, asset->values2Count);
	}

	void streamer_hint::read(zone_reader& reader, StreamerHint* asset)
	{
		check_layout(reader, *asset, {&asset->records, &asset->groups});
		reader.read_array(asset->records, 7, asset->recordCount);

		const auto groups = reader.read_array(asset->groups, 7, asset->groupCount);
		for (auto i = 0; groups && i < asset->groupCount; i++)
		{
			check_layout(reader, groups[i], {&groups[i].entries, &groups[i].indices, &groups[i].values});
			reader.read_array(groups[i].entries, 3, groups[i].entryCount);
			reader.read_array(groups[i].indices, 1, groups[i].indexCount);
			reader.read_array(groups[i].values, 3, groups[i].valueCount);
		}
	}

	void nav_volume::read(zone_reader& reader, NavVolume* asset)
	{
		check_layout(reader, *asset, {&asset->blobs[0].data, &asset->blobs[1].data, &asset->blobs[2].data, &asset->blobs[3].data});
		for (auto& blob : asset->blobs)
		{
			reader.read_array(blob.data, 31, blob.size);
		}
	}
}
