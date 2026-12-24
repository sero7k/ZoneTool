#include <std_include.hpp>
#include "triggerlist.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
{
	namespace
	{
		void read_groups(zone_reader& reader, TriggerGroup*& field, const std::uint64_t count)
		{
			const auto groups = reader.read_array(field, 7, count);
			for (auto i = 0ull; groups && i < count; i++)
			{
				check_layout(reader, groups[i], {&groups[i].entries});
				const auto entries = reader.read_array(groups[i].entries, 7, groups[i].entryCount);
				for (auto j = 0u; entries && j < groups[i].entryCount; j++)
				{
					auto& entry = entries[j];
					if (entry.type < TRIGGER_ENTRY_TYPE_STRING || entry.type > TRIGGER_ENTRY_TYPE_INT)
					{
						throw std::runtime_error(std::format("entity {} key {} has type {}", i, j, static_cast<int>(entry.type)));
					}

					const auto is_string = entry.type == TRIGGER_ENTRY_TYPE_STRING;
					check_layout(reader, entry, {&entry.key, is_string ? &entry.value.string : nullptr});
					reader.read_string(entry.key);
					if (is_string)
					{
						reader.read_string(entry.value.string);
					}
				}
			}
		}

		std::string entry_value(const TriggerEntry& entry)
		{
			switch (entry.type)
			{
			case TRIGGER_ENTRY_TYPE_STRING:
				return entry.value.string ? entry.value.string : "";
			case TRIGGER_ENTRY_TYPE_VECTOR:
				return std::format("{} {} {}", entry.value.vector[0], entry.value.vector[1], entry.value.vector[2]);
			case TRIGGER_ENTRY_TYPE_HASH:
				return xhash_name(entry.value.hash);
			case TRIGGER_ENTRY_TYPE_FLOAT:
				return std::format("{}", entry.value.number);
			default:
				return std::format("{}", static_cast<std::int32_t>(entry.value.integer));
			}
		}

		void write_entities(const std::string& path, const TriggerGroup* groups, const std::uint64_t count)
		{
			std::string text;
			for (auto i = 0ull; groups && i < count; i++)
			{
				text += "{\n";
				for (auto j = 0u; groups[i].entries && j < groups[i].entryCount; j++)
				{
					const auto& entry = groups[i].entries[j];
					text += std::format("\"{}\" \"{}\"\n", entry.key ? entry.key : "", entry_value(entry));
				}

				text += "}\n";
			}

			filesystem::file file(path);
			file.open("wb");
			file.write(text);
			file.close();
		}
	}

	void trigger_list::read(zone_reader& reader, TriggerList* asset)
	{
		check_layout(reader, *asset, {&asset->models, &asset->hulls, &asset->slabs, &asset->groups});
		reader.read_array(asset->models, 3, asset->modelCount);
		reader.read_array(asset->hulls, 3, asset->hullCount);
		reader.read_array(asset->slabs, 3, asset->slabCount);
		read_groups(reader, asset->groups, asset->groupCount);
	}

	void trigger_list::dump(TriggerList* asset)
	{
		write_entities(std::format("maps/{}.triggerlist.ents", xhash_name(asset->name)), asset->groups, asset->groupCount);
	}

	void entity_list::read(zone_reader& reader, EntityList* asset)
	{
		check_layout(reader, *asset, {&asset->groups});
		read_groups(reader, asset->groups, asset->groupCount);
	}

	void entity_list::dump(EntityList* asset)
	{
		write_entities(std::format("maps/{}.entitylist.ents", xhash_name(asset->name)), asset->groups, asset->groupCount);
	}
}
