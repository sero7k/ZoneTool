#include <std_include.hpp>
#include "world.hpp"

namespace zonetool::t8
{
	void com_world::read(zone_reader& reader, ComWorld* asset)
	{
		const auto lights = reader.read_array(asset->primaryLights, 15, asset->primaryLightCount);
		for (auto i = 0u; lights && i < asset->primaryLightCount; i++)
		{
		}

		const auto light_exploders = reader.read_array(asset->lightExploders, 7, asset->lightExploderCount);
		for (auto i = 0u; light_exploders && i < asset->lightExploderCount; i++)
		{
			reader.read_array(light_exploders[i].triggerData, 3, light_exploders[i].triggerCount);
		}

		reader.read_array(asset->sunVolumeProbeCounts, 3, asset->sunVolumeCount);
		reader.read_array(asset->probeGuids, 3, asset->probeCount);

		const auto probe_exploders = reader.read_array(asset->probeExploders, 7, asset->probeExploderCount);
		for (auto i = 0u; probe_exploders && i < asset->probeExploderCount; i++)
		{
			reader.read_array(probe_exploders[i].triggerData, 3, probe_exploders[i].triggerCount);
		}
	}

	void cpu_occlusion_data::read(zone_reader& reader, CpuOcclusionData* asset)
	{
		const auto entries = reader.read_array(asset->entries, 7, asset->entryCount);
		for (auto i = 0; entries && i < asset->entryCount; i++)
		{
			reader.read_array(entries[i].vertices, 3, entries[i].vertexCount);
			reader.read_array(entries[i].indices, 3, entries[i].indexCount);
			reader.read_array(entries[i].planes, 15, entries[i].planeCount);
		}

		reader.read_array(asset->unknown28, 7, asset->unknown20Count);
		reader.read_array(asset->unknown38, 7, asset->unknown30Count);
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
		const auto entries = reader.read_array(asset->entries, 7, asset->entryCount);
		for (auto i = 0u; entries && i < asset->entryCount; i++)
		{
			if (const auto def = reader.read_array(entries[i].def, 7))
			{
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

		reader.read_array(asset->unknown28, 3, asset->unknown20Count);
	}

	void static_level_fx_list::read(zone_reader& reader, StaticLevelFxList* asset)
	{
		const auto effects = reader.read_array(asset->effects, 7, asset->effectCount);
		for (auto i = 0u; effects && i < asset->effectCount; i++)
		{
			auto& effect = effects[i];
			reader.read_asset(ASSET_TYPE_FX, effect.effect);
			reader.read_string(effect.name);

			const auto targets = reader.read_array(effect.targets, 7, effect.targetCount);
			for (auto j = 0u; targets && j < effect.targetCount; j++)
			{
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
		for (auto& table : asset->tables)
		{
			reader.read_array(table.indices, 3, table.indexCount);
		}

		reader.read_array(asset->triples, 3, asset->triplesCount);

		const auto groups = reader.read_array(asset->groups, 7, asset->groupCount);
		for (auto i = 0ull; groups && i < asset->groupCount; i++)
		{
			const auto records = reader.read_array(groups[i].records, 7, groups[i].recordCount);
			for (auto j = 0ull; records && j < groups[i].recordCount; j++)
			{
				reader.read_array(records[j].values, 3, records[j].valueCount);
			}
		}

		const auto lists = reader.read_array(asset->valueLists, 7, asset->valueListCount);
		for (auto i = 0ull; lists && i < asset->valueListCount; i++)
		{
			reader.read_array(lists[i].values, 7, lists[i].valueCount);
		}

		reader.read_array(asset->records, 7, asset->recordCount);
		reader.read_array(asset->values1, 3, asset->values1Count);
		reader.read_array(asset->values2, 3, asset->values2Count);
	}

	void streamer_hint::read(zone_reader& reader, StreamerHint* asset)
	{
		reader.read_array(asset->records, 7, asset->recordCount);

		const auto groups = reader.read_array(asset->groups, 7, asset->groupCount);
		for (auto i = 0; groups && i < asset->groupCount; i++)
		{
			reader.read_array(groups[i].entries, 3, groups[i].entryCount);
			reader.read_array(groups[i].indices, 1, groups[i].indexCount);
			reader.read_array(groups[i].values, 3, groups[i].valueCount);
		}
	}

	void nav_volume::read(zone_reader& reader, NavVolume* asset)
	{
		for (auto& blob : asset->blobs)
		{
			reader.read_array(blob.data, 31, blob.size);
		}
	}
}
