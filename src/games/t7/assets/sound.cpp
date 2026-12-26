#include <std_include.hpp>
#include "sound.hpp"

namespace zonetool::t7
{
	namespace
	{
		void read_alias(auto& reader, SndAlias* alias)
		{
			reader.read_string(alias->name);
			reader.read_string(alias->unknown10);
			reader.read_string(alias->secondary);
			reader.read_string(alias->unknown28);
			reader.read_script_string(alias->animName);
			reader.read_string(alias->assetFileName);
			reader.read_string(alias->loopAssetFileName);
			reader.read_string(alias->stopAssetFileName);
		}

		void read_alias_list(auto& reader, SndAliasList* list)
		{
			reader.read_string(list->name);
			if (const auto aliases = reader.read_array(list->head, 7, list->count))
			{
				for (auto i = 0; i < list->count; i++)
				{
					read_alias(reader, &aliases[i]);
				}
			}
		}
	}

	void sound_bank::read(auto& reader, SndBank* asset)
	{
		reader.read_string(asset->name);
		reader.read_string(asset->unknown8);
		reader.read_string(asset->unknown10);
		reader.read_string(asset->unknown18);

		if (const auto lists = reader.read_array(asset->alias, 7, asset->aliasCount))
		{
			for (auto i = 0; i < asset->aliasCount; i++)
			{
				read_alias_list(reader, &lists[i]);
			}
		}

		reader.read_array(asset->aliasIndex, 3, asset->aliasCount);
		reader.read_array(asset->reverbs, 3, asset->reverbCount);

		if (const auto entries = reader.read_array(asset->unknown50, 7, asset->unknown48Count))
		{
			for (auto i = 0; i < asset->unknown48Count; i++)
			{
				reader.read_stream(entries[i].unknown60, 31, 0x100);
				reader.read_stream(entries[i].unknown68, 31, 0x100);
			}
		}

		reader.read_array(asset->rooms, 3, asset->roomCount);
		reader.read_array(asset->unknown70, 3, asset->unknown68Count);

		if (const auto sets = reader.read_array(asset->unknown220A8, 7, asset->unknown220A0Count))
		{
			for (auto i = 0; i < asset->unknown220A0Count; i++)
			{
				if (const auto groups = reader.read_array(sets[i].groups, 7, sets[i].groupCount))
				{
					for (auto j = 0; j < sets[i].groupCount; j++)
					{
						reader.read_array(groups[j].entries, 3, groups[j].entryCount);
					}
				}
			}
		}
	}
}

namespace zonetool::t7
{
	template void sound_bank::read(zone_reader&, SndBank*);
	template void sound_bank::read(zone_script_writer&, SndBank*);
}
