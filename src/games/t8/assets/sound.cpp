#include <std_include.hpp>
#include "sound.hpp"

#include "../xpak.hpp"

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
				const auto states = reader.read_array(sets[i].states, 7, sets[i].stateCount);
				for (auto j = 0u; states && j < sets[i].stateCount; j++)
				{
					reader.read_array(states[j].loops, 7, states[j].loopCount);
				}
			}
		}
	}

	void sound_bank::read(zone_reader& reader, SndBank* asset)
	{
		reader.read_string(asset->name);
		reader.read_string(asset->zone);
		reader.read_string(asset->gameLanguage);
		reader.read_string(asset->soundLanguage);

		const auto lists = reader.read_array(asset->aliases, 7, asset->aliasCount);
		for (auto i = 0u; lists && i < asset->aliasCount; i++)
		{
			const auto aliases = reader.read_array(lists[i].aliases, 7, lists[i].count);
			for (auto j = 0; aliases && j < lists[i].count; j++)
			{
			}
		}

		reader.read_array(asset->aliasIndex, 1, asset->aliasCount);
		reader.read_array(asset->reverbs, 7, asset->reverbCount);

		const auto ducks = reader.read_array(asset->ducks, 7, asset->duckCount);
		for (auto i = 0u; ducks && i < asset->duckCount; i++)
		{
			reader.read_array(ducks[i].attenuation, 31, 64);
			reader.read_array(ducks[i].filter, 31, 64);
			reader.read_array(ducks[i].unknown98, 31, 64);
		}

		const auto ambients = reader.read_array(asset->ambients, 7, asset->ambientCount);
		for (auto i = 0u; ambients && i < asset->ambientCount; i++)
		{
		}

		reader.read_array(asset->scriptIdLookups, 7, asset->scriptIdLookupCount);
		reader.read_array(asset->unknown90, 7, asset->unknown88Count);
		reader.read_array(asset->unknownA0, 7, asset->unknown98Count);
		read_music_sets(reader, asset);

		const auto blobs = reader.read_array(asset->unknownC0, 7, asset->unknownB8Count);
		for (auto i = 0u; blobs && i < asset->unknownB8Count; i++)
		{
			reader.read_array(blobs[i].data, 15, blobs[i].size);
		}

		for (auto& keys : asset->streamKeys)
		{
			read_stream_keys(reader, keys);
		}
	}

	void sound_bank::dump(SndBank* asset)
	{
		for (auto i = 0u; i < std::size(asset->streamKeys); i++) // the asset bank file: header in the zone, sounds in an xpak
		{
			const auto& keys = asset->streamKeys[i];
			for (const auto* key : {keys.streamKey, keys.fileKey})
			{
				if (!key)
				{
					continue;
				}

				const auto data = xpak::read(key->pakEntry.key, key->size);
				filesystem::file file(std::format("sound/{}.{}.{}", asset->name, i, key == keys.streamKey ? "index" : "data"));
				file.open("wb");
				file.write(data ? *data : key->data ? std::string(reinterpret_cast<const char*>(key->data), key->size) : std::string());
				file.close();
			}
		}

		auto found = 0u;
		auto count = 0u;
		for (auto i = 0u; asset->aliases && i < asset->aliasCount; i++)
		{
			for (auto k = 0; asset->aliases[i].aliases && k < asset->aliases[i].count; k++)
			{
				const auto id = asset->aliases[i].aliases[k].assetId;
				const auto data = id && count < 600 ? xpak::read_whole(id) : std::nullopt;
				count += id != 0;
				found += data.has_value();
				if (data && found < 6)
				{
					filesystem::file file(std::format("sound/{:016x}.bin", id));
					file.open("wb");
					file.write(*data);
					file.close();
				}
			}
		}

		ZONETOOL_INFO("sound bank \"%s\": %u of %u sounds are xpak entries", asset->name, found, count);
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
