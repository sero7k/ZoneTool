#include <std_include.hpp>
#include "spawns.hpp"
#include "../clipmap.hpp"

namespace zonetool::h1::converter::t7::mapents::spawns
{
	namespace
	{
		struct spawn_point
		{
			std::string name;
			std::string side;
			vector origin;
			vector angles;
		};

		struct spawn_rule
		{
			std::string source;
			std::vector<std::string> classnames;
			std::string side{}; // in script_noteworthy
		};

		const std::vector<spawn_rule>& get_rules() // classes of the BO3 mode scripts
		{
			static const std::vector<spawn_rule> rules
			{
				{"mp_tdm_spawn_allies_start", {"mp_tdm_spawn_allies_start"}},
				{"mp_tdm_spawn_axis_start", {"mp_tdm_spawn_axis_start"}},
				{"mp_dm_spawn", {"mp_dm_spawn", "mp_dm_spawn_start"}},
				{"mp_dom_spawn", {"mp_dom_spawn"}},
				{"mp_dom_spawn_allies_start", {"mp_dom_spawn_allies_start"}},
				{"mp_dom_spawn_axis_start", {"mp_dom_spawn_axis_start"}},
				{"mp_ctf_spawn_allies_start", {"mp_ctf_spawn_allies_start"}},
				{"mp_ctf_spawn_axis_start", {"mp_ctf_spawn_axis_start"}},
				{"mp_sd_spawn_attacker", {"mp_sd_spawn_attacker"}},
				{"mp_sd_spawn_defender", {"mp_sd_spawn_defender"}},
				{"mp_dd_spawn", {"mp_dem_spawn_attacker"}, "attacker"},
				{"mp_dd_spawn", {"mp_dem_spawn_attacker_a"}, "attacker_a"},
				{"mp_dd_spawn", {"mp_dem_spawn_attacker_b"}, "attacker_b"},
				{"mp_dd_spawn", {"mp_dem_spawn_defender"}, "defender"},
				{"mp_dd_spawn", {"mp_dem_spawn_defender_a"}, "defender_a"},
				{"mp_dd_spawn", {"mp_dem_spawn_defender_b"}, "defender_b"},
				{"mp_dd_spawn_attacker_start", {"mp_dem_spawn_attacker_start", "mp_dem_spawn_attackerot_start"}},
				{"mp_dd_spawn_defender_start", {"mp_dem_spawn_defender_start", "mp_dem_spawn_defenderot_start"}},
			};

			return rules;
		}

		std::string get_string(const scr_string_t value)
		{
			const auto* text = value ? SL_ConvertToString(value) : nullptr;
			return text ? text : "";
		}

		std::vector<spawn_point> read_points(const MapEnts* asset)
		{
			std::vector<spawn_point> points;
			for (const auto& record : std::span(asset->spawnList.spawns, asset->spawnList.spawnsCount))
			{
				points.push_back({get_string(record.name), get_string(record.script_noteworthy), {record.origin[0], record.origin[1], record.origin[2]},
					{record.angles[0], record.angles[1], record.angles[2]}});
			}

			return points;
		}

		entity make_spawn(const spawn_point& point, const std::string& classname, const std::string& modes = {})
		{
			entity spawn{{"classname", classname}, {"origin", make_text(point.origin)}, {"angles", make_text(point.angles)}};
			if (!modes.empty())
			{
				spawn.set("script_gameobjectname", modes);
			}

			return spawn;
		}

		void add_team_spawns(std::vector<entity>& spawns, const std::vector<spawn_point>& points) // BO3 reads the class of Team Deathmatch in Hardpoint
		{
			const auto is_same_place = [&](const spawn_point& point, const std::string_view name)
			{
				return std::ranges::any_of(points, [&](const spawn_point& other) { return other.name == name && get_distance(other.origin, point.origin) < 1.0f; });
			};

			const auto has_zone_spawns = std::ranges::contains(points, "mp_hp_spawn", &spawn_point::name);
			for (const auto& point : points)
			{
				if (point.name == "mp_tdm_spawn")
				{
					const auto is_for_all = !has_zone_spawns || is_same_place(point, "mp_hp_spawn");
					spawns.push_back(make_spawn(point, "mp_tdm_spawn", is_for_all ? "" : "tdm conf hq infect prop clean sr ball tdef escort"));
				}
				else if (point.name == "mp_hp_spawn" && !is_same_place(point, "mp_tdm_spawn"))
				{
					spawns.push_back(make_spawn(point, "mp_tdm_spawn", "koth"));
				}
			}
		}

		void add_flag_spawns(std::vector<entity>& spawns, const std::vector<spawn_point>& points, const std::vector<entity>& entities) // each point belongs to the nearest flag (getnearestflagteam in ctf.gsc)
		{
			const auto find_flag = [&](const std::string_view name)
			{
				const auto flag = std::ranges::find_if(entities, [&](const entity& candidate) { return candidate.is("targetname", name); });
				return flag != entities.end() ? std::optional(flag->get_vector("origin")) : std::nullopt;
			};

			const auto allies = find_flag("ctf_flag_allies");
			const auto axis = find_flag("ctf_flag_axis");
			for (const auto& point : points)
			{
				if (point.name == "mp_ctf_spawn" && allies && axis)
				{
					spawns.push_back(make_spawn(point, get_distance(point.origin, *allies) < get_distance(point.origin, *axis) ? "mp_ctf_spawn_allies" : "mp_ctf_spawn_axis"));
				}
			}
		}

		void log_unused(const std::vector<spawn_point>& points, const std::string& map_name)
		{
			std::map<std::string, std::uint32_t> unused;
			for (const auto& point : points)
			{
				const auto is_split = point.name == "mp_tdm_spawn" || point.name == "mp_hp_spawn" || point.name == "mp_ctf_spawn";
				if (!is_split && !std::ranges::contains(get_rules(), point.name, &spawn_rule::source))
				{
					unused[point.name]++;
				}
			}

			std::string names;
			for (const auto& [name, count] : unused)
			{
				names += std::format(" {} {}", count, name);
			}

			if (!names.empty())
			{
				ZONETOOL_INFO("mapents \"%s\": spawn points without a class in BO3:%s", map_name.data(), names.data());
			}
		}

		bool is_free(const map_source& map, const vector& place) // player box of 30 units
		{
			const auto floor = clipmap::find_floor(map, place[0], place[1], place[2] + 1.0f, 256.0f);
			return floor && std::ranges::all_of(std::array{20.0f, 40.0f, 68.0f}, [&](const float height)
			{
				return !clipmap::is_blocked(map, {place[0] - 15.0f, place[1] - 15.0f, *floor + height}, {place[0] + 15.0f, place[1] + 15.0f, *floor + height})
					&& !clipmap::is_blocked(map, {place[0] - 15.0f, place[1] + 15.0f, *floor + height}, {place[0] + 15.0f, place[1] - 15.0f, *floor + height});
			});
		}

		std::optional<vector> find_free_place(const map_source& map, const vector& origin)
		{
			constexpr auto directions = 16;
			for (auto distance = 0.0f; distance <= 32.0f; distance += 2.0f)
			{
				for (auto i = 0; i < (distance > 0.0f ? directions : 1); i++)
				{
					const auto angle = static_cast<float>(i) * 2.0f * std::numbers::pi_v<float> / directions;
					const vector place{origin[0] + std::cos(angle) * distance, origin[1] + std::sin(angle) * distance, origin[2]};
					if (is_free(map, place) && !clipmap::is_blocked(map, origin, place))
					{
						return place;
					}
				}
			}

			return {};
		}

		void move_out_of_walls(std::vector<entity>& spawns, const map_source& map)
		{
			for (auto& spawn : spawns)
			{
				const auto origin = spawn.get_vector("origin");
				const auto place = find_free_place(map, origin);
				if (!place)
				{
					ZONETOOL_WARNING("mapents \"%s\": \"%s\" at (%s) is in solid", map.name.data(), spawn.get("classname").data(), spawn.get("origin").data());
				}
				else if (*place != origin)
				{
					ZONETOOL_INFO("mapents \"%s\": \"%s\" at (%s) is moved %g units out of a wall", map.name.data(), spawn.get("classname").data(), spawn.get("origin").data(), get_distance(*place, origin));
					spawn.set("origin", make_text(*place));
				}
			}
		}
	}

	std::vector<entity> convert(const std::vector<entity>& entities, const map_source& map)
	{
		const auto points = read_points(map.map_ents);
		std::vector<entity> spawns;
		add_team_spawns(spawns, points);
		add_flag_spawns(spawns, points, entities);
		for (const auto& rule : get_rules())
		{
			for (const auto& point : points)
			{
				if (point.name != rule.source || (!rule.side.empty() && point.side != rule.side))
				{
					continue;
				}

				for (const auto& classname : rule.classnames)
				{
					spawns.push_back(make_spawn(point, classname));
				}
			}
		}

		log_unused(points, map.name);
		if (map.clip_map)
		{
			move_out_of_walls(spawns, map);
		}

		ZONETOOL_INFO("mapents \"%s\": %zu spawn points from %zu of MWR", map.name.data(), spawns.size(), points.size());
		return spawns;
	}
}
