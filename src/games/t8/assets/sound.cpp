#include <std_include.hpp>
#include "sound.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
{
	namespace
	{
		void read_stream_keys(zone_reader& reader, SndBankStreamKeys& keys)
		{
			reader.read_asset(ASSET_TYPE_STREAMKEY, keys.streamKey);
			reader.read_array(keys.data, 0, keys.dataSize);
			reader.read_asset(ASSET_TYPE_STREAMKEY, keys.fileKey);
			reader.read_array(keys.fileData, 0, keys.fileDataSize);
		}

		void read_music_sets(zone_reader& reader, SndBank* asset)
		{
			const auto sets = reader.read_array(asset->musicSets, 7, asset->musicSetCount);
			for (auto i = 0u; sets && i < asset->musicSetCount; i++)
			{
				check_layout(reader, sets[i], {&sets[i].states});
				const auto states = reader.read_array(sets[i].states, 7, sets[i].stateCount);
				for (auto j = 0u; states && j < sets[i].stateCount; j++)
				{
					check_layout(reader, states[j], {&states[j].loops});
					reader.read_array(states[j].loops, 7, states[j].loopCount);
				}
			}
		}
	}

	void sound_bank::read(zone_reader& reader, SndBank* asset)
	{
		check_layout(reader, *asset, {&asset->name, &asset->zone, &asset->gameLanguage, &asset->soundLanguage, &asset->aliases,
			&asset->aliasIndex, &asset->reverbs, &asset->ducks, &asset->ambients, &asset->scriptIdLookups, &asset->unknown98,
			&asset->unknownA8, &asset->musicSets, &asset->unknownC8, &asset->streamKeys[0].streamKey, &asset->streamKeys[0].data,
			&asset->streamKeys[0].fileKey, &asset->streamKeys[0].fileData, &asset->streamKeys[1].streamKey, &asset->streamKeys[1].data,
			&asset->streamKeys[1].fileKey, &asset->streamKeys[1].fileData});

		reader.read_string(asset->name);
		reader.read_string(asset->zone);
		reader.read_string(asset->gameLanguage);
		reader.read_string(asset->soundLanguage);

		const auto lists = reader.read_array(asset->aliases, 7, asset->aliasCount);
		for (auto i = 0u; lists && i < asset->aliasCount; i++)
		{
			check_layout(reader, lists[i], {&lists[i].aliases});
			const auto aliases = reader.read_array(lists[i].aliases, 7, lists[i].count);
			for (auto j = 0; aliases && j < lists[i].count; j++)
			{
				check_layout(reader, aliases[j], {});
			}
		}

		reader.read_array(asset->aliasIndex, 1, asset->aliasCount);
		reader.read_array(asset->reverbs, 7, asset->reverbCount);

		const auto ducks = reader.read_array(asset->ducks, 7, asset->duckCount);
		for (auto i = 0u; ducks && i < asset->duckCount; i++)
		{
			check_layout(reader, ducks[i], {&ducks[i].attenuation, &ducks[i].filter, &ducks[i].unknown98});
			reader.read_array(ducks[i].attenuation, 15, 64);
			reader.read_array(ducks[i].filter, 15, 64);
			reader.read_array(ducks[i].unknown98, 15, 64);
		}

		const auto ambients = reader.read_array(asset->ambients, 7, asset->ambientCount);
		for (auto i = 0u; ambients && i < asset->ambientCount; i++)
		{
			check_layout(reader, ambients[i], {});
		}

		reader.read_array(asset->scriptIdLookups, 7, asset->scriptIdLookupCount);
		require_empty("unknown98", asset->unknown90Count, asset->unknown98);
		require_empty("unknownA8", asset->unknownA0Count, asset->unknownA8);
		read_music_sets(reader, asset);
		require_empty("unknownC8", asset->unknownC0Count, asset->unknownC8);

		for (auto& keys : asset->streamKeys)
		{
			read_stream_keys(reader, keys);
		}
	}

	void snd_driver_globals::read(zone_reader& reader, SndDriverGlobals* asset)
	{
		reader.read_array(asset->unknown18, 7, asset->unknown18Count);
		reader.read_array(asset->unknown28, 7, asset->unknown28Count);
		reader.read_array(asset->unknown38, 7, asset->unknown38Count);
		reader.read_array(asset->unknown48, 7, asset->unknown48Count);
		reader.read_array(asset->unknown58, 7, asset->unknown58Count);
		reader.read_array(asset->unknown68, 7, asset->unknown68Count);
		reader.read_array(asset->unknown78, 7, asset->unknown78Count);
	}
}
