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
	}

	void sound_bank::read(zone_reader& reader, SndBank* asset)
	{
		check_layout(reader, *asset, {&asset->name, &asset->zone, &asset->gameLanguage, &asset->soundLanguage, &asset->aliases,
			&asset->aliasIndex, &asset->reverbs, &asset->ducks, &asset->ambients, &asset->scriptIdLookups, &asset->unknown98,
			&asset->unknownA8, &asset->unknownB8, &asset->unknownC8, &asset->streamKeys[0].streamKey, &asset->streamKeys[0].data,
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
		require_empty("reverbs", asset->reverbCount, asset->reverbs);

		const auto ducks = reader.read_array(asset->ducks, 7, asset->duckCount);
		for (auto i = 0u; ducks && i < asset->duckCount; i++)
		{
			check_layout(reader, ducks[i], {&ducks[i].attenuation, &ducks[i].filter, &ducks[i].unknown98});
			reader.read_array(ducks[i].attenuation, 15, 32);
			reader.read_array(ducks[i].filter, 15, 32);
			reader.read_array(ducks[i].unknown98, 15, 32);
		}

		const auto ambients = reader.read_array(asset->ambients, 7, asset->ambientCount);
		for (auto i = 0u; ambients && i < asset->ambientCount; i++)
		{
			check_layout(reader, ambients[i], {});
		}

		reader.read_array(asset->scriptIdLookups, 7, asset->scriptIdLookupCount);
		require_empty("unknown98", asset->unknown90Count, asset->unknown98);
		require_empty("unknownA8", asset->unknownA0Count, asset->unknownA8);
		require_empty("unknownB8", asset->unknownB0Count, asset->unknownB8);
		require_empty("unknownC8", asset->unknownC0Count, asset->unknownC8);

		for (auto& keys : asset->streamKeys)
		{
			read_stream_keys(reader, keys);
		}
	}
}
