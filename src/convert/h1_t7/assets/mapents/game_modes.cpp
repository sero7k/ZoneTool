#include <std_include.hpp>
#include "game_modes.hpp"
#include "zone_markers.hpp"
#include "../xmodel.hpp"

#include <utils/string.hpp>

namespace zonetool::h1::converter::t7::mapents::game_modes
{
	namespace
	{
		const std::map<std::string, std::string>& get_target_names() // dem.gsc
		{
			static const std::map<std::string, std::string> names
			{
				{"dd_bombzone", "bombzone_dem"},
				{"dd_bombzone_clip_a", "bombzone_clip_a"},
				{"dd_bombzone_clip_b", "bombzone_clip_b"},
				{"dd_bombzone_clip_c", "bombzone_clip_overtime"},
			};

			return names;
		}

		bool has_mode(const entity& source, const std::string_view mode)
		{
			return std::ranges::contains(utils::string::split(source.get("script_gameobjectname"), ' '), mode);
		}

		bool is_bomb_mode(const entity& source)
		{
			return has_mode(source, "bombzone") || has_mode(source, "dd_bombzone") || has_mode(source, "sd");
		}

		const entity* find_wreck_owner(const entity& wreck, const std::vector<entity>& entities) // bomb site whose explosion shows the wreck
		{
			if (!wreck.is("targetname", "exploder") || wreck.get("script_exploder").empty())
			{
				return nullptr;
			}

			const auto owner = std::ranges::find_if(entities, [&](const entity& candidate)
			{
				return candidate.is("script_exploder", wreck.get("script_exploder")) && is_bomb_mode(candidate);
			});

			return owner != entities.end() ? &*owner : nullptr;
		}

		std::string get_exploder_name(const std::string& name) // pf1953_1, stock maps have 3109-1
		{
			auto result = name.starts_with("pf") ? name.substr(2) : name;
			std::ranges::replace(result, '_', '-');
			return result;
		}

		entity convert_bomb_part(const entity& source, const std::vector<entity>& entities)
		{
			const auto* owner = find_wreck_owner(source, entities);
			const auto& classname = source.get("classname");
			auto converted = classname == "script_model" ? convert_model(source)
				: classname == "script_brushmodel" ? copy_keys(source, {"classname", "model", "origin", "angles", "targetname", "script_gameobjectname"}) : convert_trigger(source);
			if (owner)
			{
				converted.set("script_gameobjectname", owner->get("script_gameobjectname"));
			}

			if (classname != "trigger_use_touch" && classname != "trigger_multiple")
			{
				converted.set("spawnflags", "1"); // stock bomb sites (mp_apartments)
			}

			if (converted.is("script_gameobjectname", "dd_bombzone"))
			{
				converted.set("script_gameobjectname", "bombzone_dem");
			}

			if (const auto name = get_target_names().find(source.get("targetname")); name != get_target_names().end())
			{
				converted.set("targetname", name->second);
			}

			if (has_mode(source, "dd_bombzone") && source.is("script_label", "_c"))
			{
				converted.set("script_label", "_overtime");
			}

			if (const auto& exploder = source.get("script_exploder"); !exploder.empty())
			{
				converted.set("script_exploder", get_exploder_name(exploder));
			}

			return converted;
		}

		entity convert_flag_part(const entity& source) // ctf.gsc
		{
			const auto& targetname = source.get("targetname");
			auto converted = source.is("classname", "script_model") ? convert_model(source) : convert_trigger(source);
			converted.set("script_team", targetname.ends_with("_axis") ? "axis" : "allies");
			if (targetname.starts_with("ctf_trig_"))
			{
				converted.set("targetname", "ctf_flag_pickup_trig");
			}
			else if (targetname.starts_with("ctf_zone_"))
			{
				converted.set("targetname", "ctf_flag_zone_trig");
			}

			return converted;
		}

		std::vector<entity> convert_domination_flag(const entity& source) // MWR holds the trigger and the flag in one entity
		{
			const auto name = "flag_trigger" + source.get("script_label");
			auto trigger = copy_keys(source, {"classname", "origin", "radius", "height", "script_gameobjectname"});
			trigger.set("targetname", name);

			auto flag = convert_model(source);
			flag.set("classname", "script_model");
			flag.set("target", name);
			flag.set("script_index", "1");
			return {trigger, flag};
		}

		entity convert_flag_descriptor(const entity& source, const std::vector<entity>& entities)
		{
			const entity* nearest = nullptr;
			const auto get_reach = [&](const entity& flag) { return get_distance(flag.get_vector("origin"), source.get_vector("origin")); };
			for (const auto& candidate : entities)
			{
				if (candidate.is("targetname", "flag_primary") && (!nearest || get_reach(candidate) < get_reach(*nearest)))
				{
					nearest = &candidate;
				}
			}

			const std::string label = nearest ? nearest->get("script_label") : "";
			auto converted = copy_keys(source, {"classname", "targetname", "origin", "angles"});
			converted.set("script_gameobjectname", "dom onslaught");
			converted.set("script_linkname", label == "_a" ? "flag1" : label == "_b" ? "flag2" : "flag3"); // names of every stock map, MWR links to names that do not exist
			converted.set("script_linkto", label == "_b" ? "flag1 flag3" : "flag2");
			return converted;
		}

		std::vector<entity> convert_zone_center(const entity& source, const std::vector<entity>& entities, const map_source& map) // koth.gsc
		{
			const auto index = source.get("script_index");
			auto center = copy_keys(source, {"origin", "angles", "script_index"});
			center.set("targetname", "koth_zone_center");
			center.set("target", "visuals_" + index);
			center.set("script_gameobjectname", "koth");

			auto zone = center;
			zone.set("classname", "script_origin");
			center.set("classname", "script_struct"); // read by the client
			std::vector<entity> converted{zone, center};
			const auto markers = zone_markers::make(source, entities, map);
			ZONETOOL_INFO("mapents \"%s\": %zu edge markers for hardpoint zone %s", map.name.data(), markers.size(), index.data());
			converted.insert(converted.end(), markers.begin(), markers.end());
			return converted;
		}
	}

	entity copy_keys(const entity& source, const std::vector<std::string>& keys)
	{
		entity copy;
		for (const auto& key : keys)
		{
			if (const auto& value = source.get(key); !value.empty())
			{
				copy.set(key, value);
			}
		}

		return copy;
	}

	entity convert_trigger(const entity& source)
	{
		auto converted = copy_keys(source, {"classname", "model", "origin", "targetname", "target", "radius", "height", "dmg", "script_label", "script_gameobjectname", "script_bombmode_original"});
		if (source.is("classname", "trigger_use_touch"))
		{
			converted.set("cursorhint", "HINT_ACTIVATE");
		}

		if (source.is("classname", "trigger_radius"))
		{
			converted.erase("model");
		}

		return converted;
	}

	entity convert_model(const entity& source)
	{
		auto converted = copy_keys(source, {"classname", "model", "origin", "angles", "targetname", "target", "script_label", "script_gameobjectname", "script_exploder"});
		const auto& name = source.get("model");
		const auto* model = static_cast<const XModel*>(db_find_asset(ASSET_TYPE_XMODEL, name));
		const auto written = model ? xmodel::dump(model) : std::string{};
		if (written.empty())
		{
			ZONETOOL_WARNING("mapents: model \"%s\" of an entity is not converted", name.data());
			return converted;
		}

		converted.set("model", written);
		add_run_time_asset(zonetool::t7::BGCACHE_XMODEL, written);
		return converted;
	}

	bool is_objective(const entity& source, const std::vector<entity>& entities)
	{
		const auto& targetname = source.get("targetname");
		return is_bomb_mode(source) || find_wreck_owner(source, entities) || has_mode(source, "ctf") || targetname == "flag_primary" || targetname == "flag_descriptor"
			|| targetname == "hp_zone_center" || targetname == "hp_zone_trigger";
	}

	std::vector<entity> convert(const entity& source, const std::vector<entity>& entities, const map_source& map)
	{
		const auto& targetname = source.get("targetname");
		if (targetname == "flag_primary")
		{
			return convert_domination_flag(source);
		}

		if (targetname == "flag_descriptor")
		{
			return {convert_flag_descriptor(source, entities)};
		}

		if (targetname == "hp_zone_center")
		{
			return convert_zone_center(source, entities, map);
		}

		if (targetname == "hp_zone_trigger")
		{
			auto trigger = convert_trigger(source);
			trigger.set("targetname", "koth_zone_trigger");
			trigger.set("script_gameobjectname", "koth");
			return {trigger};
		}

		return {has_mode(source, "ctf") ? convert_flag_part(source) : convert_bomb_part(source, entities)};
	}

	void check(const std::vector<entity>& entities, const std::string& map_name) // what the BO3 mode scripts ask for
	{
		struct wanted
		{
			std::string key;
			std::string value;
			std::ptrdiff_t lowest;
			std::ptrdiff_t highest;
		};

		constexpr auto any = std::numeric_limits<std::ptrdiff_t>::max();
		const std::vector<std::pair<std::string, std::vector<wanted>>> modes
		{
			{"tdm", {{"classname", "mp_tdm_spawn", 1, 127}, {"classname", "mp_tdm_spawn_allies_start", 1, any}, {"classname", "mp_tdm_spawn_axis_start", 1, any}}},
			{"dm", {{"classname", "mp_dm_spawn", 1, 255}, {"classname", "mp_dm_spawn_start", 1, any}}},
			{"dom", {{"targetname", "flag_primary", 3, 3}, {"targetname", "flag_descriptor", 3, 3}, {"targetname", "flag_trigger_a", 1, 1}, {"targetname", "flag_trigger_b", 1, 1},
				{"targetname", "flag_trigger_c", 1, 1}, {"classname", "mp_dom_spawn", 1, 127}, {"classname", "mp_dom_spawn_allies_start", 1, any}, {"classname", "mp_dom_spawn_axis_start", 1, any}}},
			{"koth", {{"targetname", "koth_zone_trigger", 2, any}, {"targetname", "koth_zone_center", 4, any}, {"classname", "mp_tdm_spawn", 1, 127}}},
			{"sd", {{"targetname", "bombzone", 2, 2}, {"targetname", "sd_bomb", 1, 1}, {"targetname", "sd_bomb_pickup_trig", 1, 1}, {"classname", "mp_sd_spawn_attacker", 1, any},
				{"classname", "mp_sd_spawn_defender", 1, any}}},
			{"ctf", {{"targetname", "ctf_flag_pickup_trig", 2, 2}, {"targetname", "ctf_flag_zone_trig", 2, 2}, {"classname", "mp_ctf_spawn_allies", 1, any}, {"classname", "mp_ctf_spawn_axis", 1, any},
				{"classname", "mp_ctf_spawn_allies_start", 1, any}, {"classname", "mp_ctf_spawn_axis_start", 1, any}}},
			{"dem", {{"targetname", "bombzone_dem", 3, 3}, {"classname", "mp_dem_spawn_attacker", 1, any}, {"classname", "mp_dem_spawn_defender", 1, any}, {"classname", "mp_dem_spawn_attacker_start", 1, any},
				{"classname", "mp_dem_spawn_defender_start", 1, any}, {"classname", "mp_dem_spawn_attackerot_start", 1, any}, {"classname", "mp_dem_spawn_defenderot_start", 1, any}}},
			{"map", {{"classname", "mp_global_intermission", 1, any}, {"targetname", "minimap_corner", 2, 2}}},
		};

		for (const auto& [mode, parts] : modes)
		{
			std::string counts;
			auto is_complete = true;
			for (const auto& part : parts)
			{
				const auto count = std::ranges::count_if(entities, [&](const entity& candidate) { return candidate.is(part.key, part.value); });
				counts += std::format("{}{} {}", counts.empty() ? "" : ", ", count, part.value);
				is_complete = is_complete && count >= part.lowest && count <= part.highest;
			}

			if (is_complete)
			{
				ZONETOOL_INFO("mapents \"%s\": mode \"%s\" is complete: %s", map_name.data(), mode.data(), counts.data());
			}
			else
			{
				ZONETOOL_WARNING("mapents \"%s\": mode \"%s\" is not complete: %s", map_name.data(), mode.data(), counts.data());
			}
		}
	}
}
