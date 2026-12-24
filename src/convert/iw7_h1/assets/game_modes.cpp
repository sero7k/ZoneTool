#include <std_include.hpp>

#include "game_modes.hpp"

namespace zonetool::iw7::converter::h1::game_modes
{
	namespace
	{
		std::string_view get(const entity& ent, const std::string_view key)
		{
			const auto pair = std::ranges::find(ent, key, &entity::value_type::first);
			return pair == ent.end() ? std::string_view{} : std::string_view(pair->second);
		}

		std::optional<std::string> find_center(const entity& trigger, const MapTriggers& triggers)
		{
			const auto model = get(trigger, "model");
			std::array<float, 3> origin{};
			if (!model.starts_with('?') || std::sscanf(get(trigger, "origin").data(), "%f %f %f", &origin[0], &origin[1], &origin[2]) != 3)
			{
				return {};
			}

			const auto index = std::strtoul(model.data() + 1, nullptr, 10);
			if (index >= triggers.count || !triggers.models[index].hullCount)
			{
				return {};
			}

			const auto& center = triggers.hulls[triggers.models[index].firstHull].bounds.midPoint;
			return std::format("{} {} {}", origin[0] + center[0], origin[1] + center[1], origin[2] + center[2]);
		}

		entity rename_trigger(const entity& zone, const std::string& name, const std::string& mode)
		{
			entity trigger;
			for (const auto& [key, value] : zone)
			{
				if (key != "targetname" && key != "script_gameobjectname" && key != "target")
				{
					trigger.emplace_back(key, value);
				}
			}
			trigger.emplace_back("targetname", name);
			trigger.emplace_back("script_gameobjectname", mode);
			return trigger;
		}
	}

	std::string_view find_spawn_class(const std::string_view name)
	{
		static const std::unordered_map<std::string_view, std::string_view> classes
		{
			{"mp_koth_spawn", "mp_hp_spawn"},
			{"mp_koth_spawn_allies_start", "mp_hp_spawn_allies_start"},
			{"mp_koth_spawn_axis_start", "mp_hp_spawn_axis_start"},
			{"mp_dd_spawn_attacker", "mp_dd_spawn"},
			{"mp_dd_spawn_defender", "mp_dd_spawn"},
		};

		const auto entry = classes.find(name);
		return entry == classes.end() ? name : entry->second;
	}

	void convert_entities(std::vector<entity>& entities, const MapTriggers& triggers)
	{
		std::vector<entity> zones;
		for (const auto& ent : entities)
		{
			if (get(ent, "targetname") == "hardpoint_zone")
			{
				zones.emplace_back(ent);
			}
		}

		std::erase_if(entities, [](const entity& ent)
		{
			const auto name = get(ent, "targetname");
			return name == "hardpoint_zone" || name == "koth_zone_center";
		});

		const auto has_headquarters = std::ranges::any_of(entities, [](const entity& ent) { return get(ent, "targetname") == "hq_hardpoint"; });
		for (const auto& zone : zones)
		{
			const auto center = find_center(zone, triggers);
			const auto label = get(zone, "script_label");
			if (!center || label.empty())
			{
				ZONETOOL_WARNING("mapents: hardpoint zone \"%s\" has no center or label", label.data());
				continue;
			}

			const std::string index(label.substr(label.starts_with('_') ? 1 : 0));
			entities.emplace_back(rename_trigger(zone, "hp_zone_trigger", "hp"));
			entities.push_back({{"classname", "script_origin"}, {"targetname", "hp_zone_center"}, {"origin", *center},
				{"script_index", index}, {"script_gameobjectname", "hp"}});
			if (has_headquarters)
			{
				continue;
			}

			entities.emplace_back(rename_trigger(zone, "radiotrigger", "hq"));
			entities.push_back({{"classname", "script_origin"}, {"targetname", "hq_hardpoint"}, {"origin", *center},
				{"target", "hq_visuals"}, {"script_gameobjectname", "hq"}});
		}
	}
}
