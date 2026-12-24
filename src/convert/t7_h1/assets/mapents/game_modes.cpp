#include <std_include.hpp>
#include "game_modes.hpp"

#include <utils/string.hpp>

namespace zonetool::t7::converter::h1::mapents::game_modes
{
	namespace
	{
		struct trigger_box
		{
			std::array<float, 3> mins;
			std::array<float, 3> maxs;
		};

		using name_table = std::unordered_map<std::string, std::string>;

		const name_table mode_names
		{
			{"koth", "hp"},
			{"dem", "dd_bombzone"},
			{"bombzone_dem", "dd_bombzone"},
		};

		const name_table demolition_names
		{
			{"bombzone_dem", "dd_bombzone"},
			{"bombzone_clip_a", "dd_bombzone_clip_a"},
			{"bombzone_clip_b", "dd_bombzone_clip_b"},
			{"bombzone_clip_overtime", "dd_bombzone_clip_c"},
		};

		std::string get(const entity& ent, const std::string& key)
		{
			const auto* value = ent.get(key);
			return value ? *value : "";
		}

		void rename(entity& ent, const std::string& key, const name_table& names)
		{
			if (const auto name = names.find(get(ent, key)); name != names.end())
			{
				ent.set(key, name->second);
			}
		}

		void rename_modes(entity& ent)
		{
			const auto* modes = ent.get("script_gameobjectname");
			if (!modes)
			{
				return;
			}

			std::string renamed;
			for (const auto& mode : utils::string::split(*modes, ' '))
			{
				const auto name = mode_names.find(mode);
				renamed += (renamed.empty() ? "" : " ") + (name == mode_names.end() ? mode : name->second);
			}

			ent.set("script_gameobjectname", renamed);
		}

		std::optional<trigger_box> find_box(const entity& trigger, const target::MapTriggers& triggers)
		{
			const auto origin = read_vector(trigger.get("origin"));
			if (trigger.is("classname", "trigger_radius") && trigger.get("radius"))
			{
				const auto radius = std::strtof(get(trigger, "radius").data(), nullptr);
				const auto height = std::strtof(get(trigger, "height").data(), nullptr);
				return trigger_box{{origin[0] - radius, origin[1] - radius, origin[2]}, {origin[0] + radius, origin[1] + radius, origin[2] + height}};
			}

			const auto model = get(trigger, "model");
			const auto index = model.starts_with('?') ? std::strtoul(model.data() + 1, nullptr, 10) : triggers.count;
			if (index >= triggers.count || !triggers.models[index].hullCount)
			{
				return {};
			}

			trigger_box box{{FLT_MAX, FLT_MAX, FLT_MAX}, {-FLT_MAX, -FLT_MAX, -FLT_MAX}};
			for (const auto& hull : std::span(triggers.hulls + triggers.models[index].firstHull, triggers.models[index].hullCount))
			{
				for (auto axis = 0; axis < 3; axis++)
				{
					box.mins[axis] = std::min(box.mins[axis], origin[axis] + hull.bounds.midPoint[axis] - hull.bounds.halfSize[axis]);
					box.maxs[axis] = std::max(box.maxs[axis], origin[axis] + hull.bounds.midPoint[axis] + hull.bounds.halfSize[axis]);
				}
			}

			return box;
		}

		bool holds(const trigger_box& box, const std::array<float, 3>& point)
		{
			for (auto axis = 0; axis < 3; axis++)
			{
				if (point[axis] < box.mins[axis] || point[axis] > box.maxs[axis])
				{
					return false;
				}
			}

			return true;
		}

		void make_radius_trigger(entity& trigger, const target::MapTriggers& triggers)
		{
			const auto box = find_box(trigger, triggers);
			if (!box || trigger.is("classname", "trigger_radius"))
			{
				return;
			}

			const auto origin = read_vector(trigger.get("origin"));
			trigger.set("classname", "trigger_radius");
			trigger.set("radius", std::format("{:g}", std::max(box->maxs[0] - origin[0], box->maxs[1] - origin[1])));
			trigger.set("height", std::format("{:g}", box->maxs[2] - origin[2]));
			trigger.erase("model");
		}

		void convert_flags(std::vector<entity>& entities, const target::MapTriggers& triggers)
		{
			for (auto& ent : entities)
			{
				const auto team = get(ent, "script_team");
				if (ent.is("targetname", "ctf_flag_pickup_trig") && !team.empty())
				{
					ent.set("targetname", "ctf_trig_" + team);
					make_radius_trigger(ent, triggers);
				}
				else if (ent.is("targetname", "ctf_flag_zone_trig") && !team.empty())
				{
					ent.set("targetname", "ctf_zone_" + team);
					make_radius_trigger(ent, triggers);
				}
				else if (ent.is("targetname", "ball_goal_allies") || ent.is("targetname", "ball_goal_axis") || ent.is("targetname", "ball_start"))
				{
					ent.set("classname", "script_struct");
				}
				else if (ent.is("targetname", "flag_primary") && ent.is("classname", "script_model"))
				{
					const auto name = get(ent, "target");
					const auto trigger = std::ranges::find_if(entities, [&](const entity& other) { return !name.empty() && other.is("targetname", name); });
					if (trigger == entities.end())
					{
						ZONETOOL_WARNING("mapents: domination flag \"%s\" has no trigger", get(ent, "script_label").data());
						continue;
					}

					trigger->set("targetname", "flag_primary");
					trigger->set("target", name);
					trigger->set("script_label", get(ent, "script_label"));
					trigger->set("script_gameobjectname", get(ent, "script_gameobjectname"));
					make_radius_trigger(*trigger, triggers);
					ent.set("classname", "script_origin");
					ent.set("targetname", name);
					ent.erase("target");
					ent.erase("model");
				}
			}
		}

		entity make_zone_trigger(const entity& source, const std::string& name, const std::string& mode)
		{
			auto trigger = source;
			trigger.erase("target");
			trigger.set("targetname", name);
			trigger.set("script_gameobjectname", mode);
			return trigger;
		}

		void convert_zones(std::vector<entity>& entities, const target::MapTriggers& triggers)
		{
			std::vector<entity> centers;
			std::vector<entity> zones;
			std::erase_if(entities, [&](const entity& ent)
			{
				if (ent.is("targetname", "koth_zone_center"))
				{
					const auto index = get(ent, "script_index");
					const auto known = std::ranges::any_of(centers, [&](const entity& other) { return other.is("script_index", index); });
					if (!known && !index.empty())
					{
						centers.push_back(ent);
					}

					return true;
				}

				if (ent.is("targetname", "koth_zone_trigger"))
				{
					zones.push_back(ent);
					return true;
				}

				return false;
			});

			for (const auto& center : centers)
			{
				const auto origin = read_vector(center.get("origin"));
				const auto index = get(center, "script_index");
				const auto zone = std::ranges::find_if(zones, [&](const entity& trigger)
				{
					const auto box = find_box(trigger, triggers);
					return box && holds(*box, origin);
				});

				if (zone == zones.end())
				{
					ZONETOOL_WARNING("mapents: no trigger holds hardpoint zone %s", index.data());
					continue;
				}

				entities.push_back(make_zone_trigger(*zone, "hp_zone_trigger", "hp"));
				entities.push_back({{{"classname", "script_origin"}, {"targetname", "hp_zone_center"}, {"origin", get(center, "origin")},
					{"script_index", index}, {"script_gameobjectname", "hp"}}});
				entities.push_back(make_zone_trigger(*zone, "radiotrigger", "hq"));
				entities.push_back({{{"classname", "script_origin"}, {"targetname", "hq_hardpoint"}, {"origin", get(center, "origin")},
					{"target", "hq_visuals"}, {"script_gameobjectname", "hq"}}});
			}
		}
	}

	std::vector<std::string> spawn_classes(const std::string& classname)
	{
		static const std::unordered_map<std::string, std::vector<std::string>> classes
		{
			{"mp_dm_spawn", {"mp_dm_spawn"}},
			{"mp_tdm_spawn", {"mp_tdm_spawn"}},
			{"mp_tdm_spawn_allies_start", {"mp_tdm_spawn_allies_start"}},
			{"mp_tdm_spawn_axis_start", {"mp_tdm_spawn_axis_start"}},
			{"mp_dom_spawn", {"mp_dom_spawn"}},
			{"mp_dom_spawn_flag_a", {"mp_dom_spawn"}},
			{"mp_dom_spawn_flag_b", {"mp_dom_spawn"}},
			{"mp_dom_spawn_flag_c", {"mp_dom_spawn"}},
			{"mp_dom_spawn_allies_start", {"mp_dom_spawn_allies_start"}},
			{"mp_dom_spawn_axis_start", {"mp_dom_spawn_axis_start"}},
			{"mp_koth_spawn", {"mp_hp_spawn"}},
			{"mp_koth_spawn_allies_start", {"mp_hp_spawn_allies_start"}},
			{"mp_koth_spawn_axis_start", {"mp_hp_spawn_axis_start"}},
			{"mp_ctf_spawn_allies", {"mp_ctf_spawn", "mp_ball_spawn"}},
			{"mp_ctf_spawn_axis", {"mp_ctf_spawn", "mp_ball_spawn"}},
			{"mp_ctf_spawn_allies_start", {"mp_ctf_spawn_allies_start", "mp_ball_spawn_allies_start"}},
			{"mp_ctf_spawn_axis_start", {"mp_ctf_spawn_axis_start", "mp_ball_spawn_axis_start"}},
			{"mp_sd_spawn_attacker", {"mp_sd_spawn_attacker"}},
			{"mp_sd_spawn_defender", {"mp_sd_spawn_defender"}},
			{"mp_dem_spawn_attacker", {"mp_dd_spawn"}},
			{"mp_dem_spawn_defender", {"mp_dd_spawn"}},
			{"mp_dem_spawn_attacker_start", {"mp_dd_spawn_attacker_start"}},
			{"mp_dem_spawn_defender_start", {"mp_dd_spawn_defender_start"}},
		};

		const auto entry = classes.find(classname);
		return entry == classes.end() ? std::vector<std::string>{} : entry->second;
	}

	void convert(std::vector<entity>& entities, const target::MapTriggers& triggers)
	{
		convert_flags(entities, triggers);
		convert_zones(entities, triggers);
		for (auto& ent : entities)
		{
			rename_modes(ent);
			rename(ent, "targetname", demolition_names);
			if (ent.is("targetname", "dd_bombzone") && ent.is("script_label", "_overtime"))
			{
				ent.set("script_label", "_c");
			}
		}

		const auto count = [&](const std::string& name)
		{
			return std::ranges::count_if(entities, [&](const entity& ent) { return ent.is("targetname", name); });
		};
		ZONETOOL_INFO("mapents: %td domination flags, %td hardpoint zones, %td headquarters, %td bomb sites, %td demolition sites, %td flag zones, %td goals",
			count("flag_primary"), count("hp_zone_center"), count("hq_hardpoint"), count("bombzone"), count("dd_bombzone"),
			count("ctf_zone_allies") + count("ctf_zone_axis"), count("ball_goal_allies") + count("ball_goal_axis"));
	}
}
