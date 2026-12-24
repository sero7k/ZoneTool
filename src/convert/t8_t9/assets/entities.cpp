#include <std_include.hpp>
#include "entities.hpp"

namespace zonetool::t8::converter::t9::entities
{
	namespace
	{
		const char* find_string(const TriggerGroup& group, const std::string_view key)
		{
			for (auto i = 0u; group.entries && i < group.entryCount; i++)
			{
				const auto& entry = group.entries[i];
				if (entry.key && entry.key == key && entry.type == TRIGGER_ENTRY_TYPE_STRING)
				{
					return entry.value.string;
				}
			}

			return nullptr;
		}

		bool is_set(const TriggerGroup& group, const std::string_view key)
		{
			for (auto i = 0u; group.entries && i < group.entryCount; i++)
			{
				const auto& entry = group.entries[i];
				if (entry.key && entry.key == key)
				{
					return entry.type == TRIGGER_ENTRY_TYPE_STRING ? entry.value.string && std::string_view(entry.value.string) == "1"
						: entry.type == TRIGGER_ENTRY_TYPE_INT ? entry.value.integer == 1 : entry.type == TRIGGER_ENTRY_TYPE_FLOAT && entry.value.number == 1.0f;
				}
			}

			return false;
		}

		bool is_specialist_training(const TriggerGroup& group) // solo training rooms, multiplayer deletes them
		{
			const auto* modes = find_string(group, "script_gameobjectname");
			return modes && std::string_view(modes).starts_with("ct_");
		}

		void set_string(std::vector<TriggerEntry>& entries, const char* key, const std::string& value, utils::memory::allocator& allocator)
		{
			std::erase_if(entries, [key](const TriggerEntry& entry) { return entry.key && std::string_view(entry.key) == key; });
			auto& entry = entries.emplace_back();
			entry.key = allocator.duplicate_string(key);
			entry.type = TRIGGER_ENTRY_TYPE_STRING;
			entry.value.string = allocator.duplicate_string(value);
		}

		void convert_spawn(TriggerGroup& group, const std::string_view classname, utils::memory::allocator& allocator)
		{
			std::vector<TriggerEntry> entries(group.entries, group.entries + group.entryCount);
			set_string(entries, "classname", "mp_spawn_point", allocator);
			if (classname.ends_with("_allies") || classname.ends_with("_axis"))
			{
				set_string(entries, "group_index", classname.ends_with("_allies") ? "1" : "2", allocator); // the allies attack
			}

			if (is_set(group, "hardpoint"))
			{
				set_string(entries, "koth_zone_1", "1", allocator);
			}

			if (is_set(group, "useAsStartSpawn"))
			{
				std::string modes;
				for (const auto& [key, mode] : std::initializer_list<std::pair<const char*, const char*>>{{"tdm", "tdm"}, {"domination", "dom"}, {"ctf", "ctf"}, {"sd", "sd"}})
				{
					modes += is_set(group, key) ? std::string(modes.empty() ? "" : " ") + mode : std::string();
				}

				set_string(entries, "script_gameobjectname", modes, allocator);
			}

			group.entryCount = static_cast<std::uint32_t>(entries.size());
			group.entries = allocator.allocate_array<TriggerEntry>(entries.size());
			std::ranges::copy(entries, group.entries);
		}
	}

	EntityList* convert(const EntityList* source, converted_assets& assets)
	{
		if (!source)
		{
			return nullptr;
		}

		auto* converted = assets.allocator.allocate<EntityList>();
		*converted = *source;
		converted->groups = assets.allocator.allocate_array<TriggerGroup>(source->groupCount);
		auto training = 0u;
		for (auto i = 0ull; i < source->groupCount; i++)
		{
			auto& group = converted->groups[i] = source->groups[i];
			const auto* classname = find_string(group, "classname");
			if (is_specialist_training(group))
			{
				group.entryCount = 0;
				group.clipModel = -1;
				training++;
			}
			else if (classname && std::string_view(classname).starts_with("mp_t8_spawn_point"))
			{
				convert_spawn(group, classname, assets.allocator);
			}
		}

		ZONETOOL_INFO("entities: %u of the specialist training are left out", training);
		return converted;
	}

	void convert_models(const EntityList* source, converted_assets& assets)
	{
		for (auto i = 0ull; source && i < source->groupCount; i++)
		{
			const auto& group = source->groups[i];
			for (auto j = 0u; group.entries && j < group.entryCount; j++)
			{
				const auto& entry = group.entries[j];
				if (!entry.key || std::string_view(entry.key) != "model")
				{
					continue;
				}

				const auto name = entry.type == TRIGGER_ENTRY_TYPE_HASH ? xhash_name(entry.value.hash) : entry.type == TRIGGER_ENTRY_TYPE_STRING && entry.value.string ? entry.value.string : "";
				if (const auto* model = name.empty() ? nullptr : static_cast<const XModel*>(db_find_asset(ASSET_TYPE_XMODEL, name)))
				{
					xmodel::convert(model, assets);
				}
			}
		}
	}

	TriggerList* convert(const TriggerList* source, converted_assets& assets)
	{
		if (!source)
		{
			return nullptr;
		}

		auto* converted = assets.allocator.allocate<TriggerList>();
		*converted = *source;
		converted->groups = assets.allocator.allocate_array<TriggerGroup>(source->groupCount);
		for (auto i = 0ull; i < source->groupCount; i++)
		{
			auto& group = converted->groups[i] = source->groups[i];
			const auto* classname = find_string(group, "classname");
			if (is_specialist_training(group))
			{
				group.entryCount = 0;
			}
			else if (classname && std::string_view(classname).ends_with("_new"))
			{
				std::vector<TriggerEntry> entries(group.entries, group.entries + group.entryCount);
				set_string(entries, "classname", std::string(classname, std::strlen(classname) - 4), assets.allocator);
				group.entryCount = static_cast<std::uint32_t>(entries.size());
				group.entries = assets.allocator.allocate_array<TriggerEntry>(entries.size());
				std::ranges::copy(entries, group.entries);
			}
		}

		return converted;
	}
}
