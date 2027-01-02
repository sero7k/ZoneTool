#include <std_include.hpp>

#include "../include.hpp"
#include "destructibles.hpp"
#include "map_rules.hpp"
#include "mapents.hpp"
#include "clipmap.hpp"
#include "reference_map.hpp"
#include "xmodel.hpp"

#include <t9/assets/triggerlist.hpp>

namespace zonetool::t9::converter::t7::mapents
{
	std::string_view find_value(const entity& entity, const std::string_view key)
	{
		const auto found = std::ranges::find(entity, key, &std::pair<std::string, std::string>::first);
		return found != entity.end() ? std::string_view(found->second) : std::string_view{};
	}

	void set_value(entity& entity, const std::string& key, const std::string& value)
	{
		const auto found = std::ranges::find(entity, key, &std::pair<std::string, std::string>::first);
		if (found != entity.end())
		{
			found->second = value;
			return;
		}

		entity.emplace_back(key, value);
	}

	std::array<float, 3> parse_origin(const std::string_view text)
	{
		std::array<float, 3> origin{};
		std::istringstream stream{std::string(text)};
		stream >> origin[0] >> origin[1] >> origin[2];
		return origin;
	}

	namespace
	{
		namespace target = zonetool::t7;

		entity make_worldspawn(entity world, const std::string& map_name) // stock worldspawn keys (mp_freerun_01)
		{
			set_value(world, "skyboxmodel", "skybox_" + map_name);
			set_value(world, "lutmaterial", "luts_" + map_name);
			set_value(world, "sky_intensity_factor0", "1");
			set_value(world, "sky_intensity_factor1", "1");
			set_value(world, "numSpotShadowSlices", "64");
			set_value(world, "numOmniShadowSlices", "24");
			set_value(world, "lightingquality", "1024");
			set_value(world, "samplescale", "1");
			set_value(world, "lodbias", "detail");
			if (find_value(world, "gravity").empty())
			{
				set_value(world, "gravity", "800");
			}

			return world;
		}

		bool is_for_other_modes(const entity& entity) // no BO3 mode keeps it (entity_is_allowed in gameobjects_shared.gsc)
		{
			static const std::set<std::string, std::less<>> known_modes{"[all_modes]", "ball", "blocker", "bombzone", "bombzone_dem", "clean", "conf", "ctf", "dem", "dm", "dom", "escort", "gun",
				"hq", "infect", "koth", "oic", "prop", "res", "sas", "sd", "shrp", "sr", "tdm"};
			std::istringstream modes{std::string(find_value(entity, "script_gameobjectname"))};
			auto has_modes = false;
			for (std::string mode; modes >> mode;)
			{
				if (known_modes.contains(mode))
				{
					return false;
				}

				has_modes = true;
			}

			return has_modes;
		}

		entity read_entity(const TriggerGroup& group)
		{
			entity result;
			for (auto i = 0u; group.entries && i < group.entryCount; i++)
			{
				const auto& entry = group.entries[i];
				result.emplace_back(entry.key ? entry.key : "", trigger_entry_value(entry));
			}

			if (const auto* spawn = find_value(result, "classname") == "mp_spawn_point" ? map_rules::find_moved_spawn(find_value(result, "origin")) : nullptr)
			{
				for (auto& [key, value] : result)
				{
					value = key == "origin" ? spawn->new_origin : key == "angles" ? spawn->new_angles : value;
				}
			}

			return map_rules::is_removed(find_value(result, "targetname")) || is_for_other_modes(result) ? entity{} : result;
		}

		std::vector<entity> read_entities(const EntityList* asset)
		{
			std::vector<entity> entities;
			for (auto i = 0ull; asset && asset->groups && i < asset->groupCount; i++)
			{
				entities.emplace_back(read_entity(asset->groups[i]));
			}

			return entities;
		}

		const entity* find_entity(const std::vector<entity>& entities, const std::string_view targetname, const std::string_view key = {}, const std::string_view value = {})
		{
			const auto found = std::ranges::find_if(entities, [&](const entity& candidate)
			{
				return find_value(candidate, "targetname") == targetname && (key.empty() || find_value(candidate, key) == value);
			});

			return found != entities.end() ? &*found : nullptr;
		}

		void order_minimap_corners(std::vector<entity>& entities, const std::string& map_name)
		{
			std::vector<entity*> corners;
			for (auto& entity : entities)
			{
				if (find_value(entity, "targetname") == "minimap_corner")
				{
					corners.emplace_back(&entity);
				}
			}

			if (corners.size() != 2 || find_value(*corners[0], "origin").empty() || find_value(*corners[1], "origin").empty())
			{
				ZONETOOL_WARNING("mapents \"%s\": %zu minimap corners, BO3 scripts expect 2", map_name.data(), corners.size());
				return;
			}

			const auto a = parse_origin(find_value(*corners[0], "origin"));
			const auto b = parse_origin(find_value(*corners[1], "origin"));
			const std::array<float, 3> low{std::min(a[0], b[0]), std::min(a[1], b[1]), a[2]};
			const std::array<float, 3> high{std::max(a[0], b[0]), std::max(a[1], b[1]), b[2]};
			for (auto i = 0; i < 2; i++)
			{
				const auto& origin = i == 0 ? low : high;
				std::ranges::find(*corners[i], "origin", &std::pair<std::string, std::string>::first)->second =
					std::format("{} {} {}", origin[0], origin[1], origin[2]);
			}
		}

		bool is_spawned_scene(const entity& entity) // the others wait for a script: intros, outros, events
		{
			return (std::atoi(std::string(find_value(entity, "spawnflags")).data()) & 3) != 0;
		}

		bool is_playing_scene(const entity& entity) // the BO3 client script has no scale
		{
			const auto scale = std::string(find_value(entity, "modelscale"));
			return is_spawned_scene(entity) && (scale.empty() || std::stof(scale) == 1.0f);
		}

		bool is_waiting_scene(const entity& entity)
		{
			return (std::atoi(std::string(find_value(entity, "spawnflags")).data()) & 2) == 0;
		}

		bool is_shape_trigger(const entity& entity) // its keys hold the size, it has no hull
		{
			const auto classname = find_value(entity, "classname");
			return (classname == "trigger_radius" && !find_value(entity, "radius").empty()) || (classname == "trigger_box" && !find_value(entity, "length").empty());
		}

		bool is_kept_entity(const entity& entity)
		{
			const auto classname = find_value(entity, "classname");
			if (classname == "script_model")
			{
				return !find_value(entity, "model").empty() && find_value(entity, "script_gameobjectname").empty();
			}

			return classname == "worldspawn" || classname == "mp_global_intermission" || classname == "script_origin"
				|| classname == "script_struct" || is_shape_trigger(entity);
		}

		std::optional<std::string> find_game_mode_model(const entity& entity) // TODO: stock BO3 models by role when the T9 model is not loaded (mp_nuketown_x, mp_biodome, mp_sector, mp_spire)
		{
			if (find_value(entity, "classname") != "script_model" || find_value(entity, "script_gameobjectname").empty())
			{
				return {};
			}

			const auto source_model = std::string(find_value(entity, "model"));
			if (source_model.starts_with("p7_"))
			{
				return source_model;
			}

			if (const auto* model = static_cast<const XModel*>(db_find_asset(ASSET_TYPE_XMODEL, source_model)); model && xmodel::dump(model))
			{
				return source_model;
			}

			const auto targetname = find_value(entity, "targetname");
			if (targetname == "flag_primary" || targetname == "ctf_flag_axis" || targetname == "ctf_flag_allies")
			{
				return "p7_mp_flag_neutral";
			}

			if (targetname == "ctf_flag_axis_base" || targetname == "ctf_flag_allies_base")
			{
				return "p7_mp_flag_base";
			}

			if (targetname == "sd_bomb")
			{
				return "p7_mp_suitcase_bomb";
			}

			if (targetname == "exploder")
			{
				return "p7_mp_bomb_stack_destroyed";
			}

			if (find_value(entity, "script_gameobjectname").starts_with("bombzone"))
			{
				return "p7_mp_bomb_stack";
			}

			return {};
		}

		bool is_destructible_key(const std::pair<std::string, std::string>& key)
		{
			return key.first == "destructibledef" || (key.first == "script" && key.second.starts_with("destructibledef/"))
				|| (key.first == "targetname" && key.second == "destructible");
		}

		bool is_editor_key(const std::string_view key) // no stock BO3 entity has them, long entities stop the load (MAX_SPAWN_VARS)
		{
			return key.starts_with("mco(") || key.starts_with("grouplod_") || key.starts_with("clayer_");
		}

		std::string make_entity_text(const entity& entity)
		{
			auto text = std::string("{\n");
			for (const auto& [key, value] : entity)
			{
				if (!is_editor_key(key))
				{
					text += std::format("\"{}\" \"{}\"\n", key, value);
				}
			}

			return text + "}\n";
		}

		struct placed_spawn
		{
			std::string origin; // empty: no free place
			bool raised;
			bool moved;
		};

		std::optional<std::array<float, 3>> find_free_height(const std::array<float, 3>& origin, const clipmap::ground_query& ground, const float reach) // BO3 tests the player box at the spawn origin
		{
			for (auto raise = 0.0f; raise <= reach; raise++)
			{
				const auto bottom = origin[2] + raise;
				if (ground.is_box_free({{origin[0] - 15.0f, origin[1] - 15.0f, bottom + 0.125f}, {origin[0] + 15.0f, origin[1] + 15.0f, bottom + 72.0f}}))
				{
					return std::array{origin[0], origin[1], bottom};
				}
			}

			return {};
		}

		std::optional<std::array<float, 3>> find_free_place_beside(const std::array<float, 3>& origin, const clipmap::ground_query& ground, const float reach)
		{
			constexpr auto step_height = 18.0f;
			for (auto distance = 2.0f; distance <= 32.0f; distance += 2.0f)
			{
				for (auto step = 0; step < 16; step++)
				{
					const auto angle = static_cast<float>(step) * std::numbers::pi_v<float> / 8.0f;
					const auto x = origin[0] + std::cos(angle) * distance;
					const auto y = origin[1] + std::sin(angle) * distance;
					const auto has_floor = ground.find_surface_above(x, y, origin[2] - step_height, step_height * 2.0f).has_value();
					const auto place = has_floor && !ground.is_blocked({origin[0], origin[1], origin[2] + 40.0f}, {x, y, origin[2] + 40.0f})
						? find_free_height({x, y, origin[2]}, ground, reach) : std::nullopt;
					if (place)
					{
						return place;
					}
				}
			}

			return {};
		}

		placed_spawn place_spawn(const std::string& origin_text, const clipmap::ground_query& ground)
		{
			const auto write = [](const std::array<float, 3>& place) { return std::format("{} {} {}", place[0], place[1], place[2]); };
			const auto origin = parse_origin(origin_text);
			for (const auto reach : {10.0f, 18.0f, 48.0f}) // slope, step, crate
			{
				if (const auto place = find_free_height(origin, ground, reach))
				{
					return {write(*place), (*place)[2] != origin[2], false};
				}

				if (const auto place = reach < 48.0f ? find_free_place_beside(origin, ground, reach) : std::nullopt)
				{
					return {write(*place), false, true};
				}
			}

			return {};
		}

		class spawn_placer
		{
		public:
			explicit spawn_placer(const clipmap::ground_query* ground) : ground_(ground)
			{
			}

			std::optional<entity> make_spawn(const entity& source, const std::string_view classname)
			{
				const auto origin = std::string(find_value(source, "origin"));
				const auto found = this->places_.find(origin);
				const auto& place = found != this->places_.end() ? found->second
					: this->places_.emplace(origin, this->ground_ ? place_spawn(origin, *this->ground_) : placed_spawn{origin, false, false}).first->second;
				if (place.origin.empty())
				{
					return {};
				}

				return entity{{"classname", std::string(classname)}, {"origin", place.origin}, {"angles", std::string(find_value(source, "angles"))}};
			}

			void log(const std::string& map_name) const
			{
				ZONETOOL_INFO("mapents \"%s\": %zu T9 spawn places, %zu raised out of the collision, %zu moved out of a wall", map_name.data(), this->places_.size(),
					this->count(&placed_spawn::raised), this->count(&placed_spawn::moved));
				for (const auto& [origin, place] : this->places_)
				{
					if (place.origin.empty())
					{
						ZONETOOL_WARNING("mapents \"%s\": spawn point at (%s) is left out, it is in solid", map_name.data(), origin.data());
					}
				}
			}

		private:
			const clipmap::ground_query* ground_;
			std::map<std::string, placed_spawn> places_;

			std::size_t count(bool placed_spawn::* member) const
			{
				return static_cast<std::size_t>(std::ranges::count_if(this->places_, [member](const auto& entry) { return entry.second.*member; }));
			}
		};

		struct spawn_rule
		{
			const char* key; // T9 mode key of a mp_spawn_point
			const char* mode; // token in script_gameobjectname, null: not a start spawn
			const char* group; // T9 group_index, null: any
			std::vector<const char*> classnames;
		};

		const std::vector<spawn_rule>& get_spawn_rules() // stock BO3 spawn classes (mp_nuketown_x, mp_biodome, mp_sector), group 1 starts with the bomb
		{
			static const std::vector<spawn_rule> rules =
			{
				{"tdm", nullptr, nullptr, {"mp_tdm_spawn"}},
				{"ffa", nullptr, nullptr, {"mp_dm_spawn"}},
				{"domination", nullptr, nullptr, {"mp_dom_spawn"}},
				{"domination_flag_a", nullptr, nullptr, {"mp_dom_spawn_flag_a"}},
				{"domination_flag_c", nullptr, nullptr, {"mp_dom_spawn_flag_c"}},
				{"ctf", nullptr, "1", {"mp_ctf_spawn_allies"}},
				{"ctf", nullptr, "2", {"mp_ctf_spawn_axis"}},
				{"demolition", nullptr, "1", {"mp_dem_spawn_attacker"}},
				{"demolition", nullptr, "2", {"mp_dem_spawn_defender"}},
				{"tdm", "tdm", "1", {"mp_tdm_spawn_allies_start"}},
				{"tdm", "tdm", "2", {"mp_tdm_spawn_axis_start"}},
				{"domination", "dom", "1", {"mp_dom_spawn_allies_start"}},
				{"domination", "dom", "2", {"mp_dom_spawn_axis_start"}},
				{"ctf", "ctf", "1", {"mp_ctf_spawn_allies_start"}},
				{"ctf", "ctf", "2", {"mp_ctf_spawn_axis_start"}},
				{"demolition", "dem", "1", {"mp_dem_spawn_attacker_start", "mp_dem_spawn_attackerot_start"}},
				{"demolition", "dem", "2", {"mp_dem_spawn_defender_start", "mp_dem_spawn_defenderot_start"}},
				{"sd", "sd", "1", {"mp_sd_spawn_attacker"}},
				{"sd", "sd", "2", {"mp_sd_spawn_defender"}},
				{"ffa", "", nullptr, {"mp_dm_spawn_start"}},
			};

			return rules;
		}

		const char* get_mode_name(const std::string_view spawn_key) // the mode in script_gameobjectname of a respawn point
		{
			return spawn_key == "ffa" ? "dm" : spawn_key.starts_with("domination") ? "dom" : spawn_key == "demolition" ? "dem" : spawn_key == "ctf" ? "ctf" : spawn_key == "sd" ? "sd" : "tdm";
		}

		bool matches_rule(const entity& source, const spawn_rule& rule)
		{
			const auto is_start = find_value(source, "useAsStartSpawn") == "1";
			if (find_value(source, rule.key) != "1" || is_start != (rule.mode != nullptr) || (rule.group && find_value(source, "group_index") != rule.group))
			{
				return false;
			}

			const auto modes = utils::string::split(std::string(find_value(source, "script_gameobjectname")), ' ');
			const auto* mode = is_start ? rule.mode : find_value(source, "script_gameobjectname").empty() ? "" : get_mode_name(rule.key);
			return !*mode || std::ranges::find(modes, mode) != modes.end();
		}

		struct spawn_list
		{
			std::vector<std::string_view> classnames;
			std::size_t limit;
		};

		float get_distance(const std::array<float, 3>& a, const std::array<float, 3>& b)
		{
			return std::hypot(a[0] - b[0], a[1] - b[1], a[2] - b[2]);
		}

		void remove_crowded_spawns(std::vector<entity>& spawns, const std::string& map_name)
		{
			static const std::vector<spawn_list> lists = // a BO3 list holds 255 points (sub_141B4D940), team modes add each point for both teams
			{
				{{"mp_tdm_spawn"}, 127},
				{{"mp_dom_spawn", "mp_dom_spawn_flag_a", "mp_dom_spawn_flag_c"}, 127},
				{{"mp_dm_spawn"}, 255},
				{{"mp_ctf_spawn_allies", "mp_ctf_spawn_axis"}, 255},
				{{"mp_dem_spawn_attacker", "mp_dem_spawn_defender"}, 255},
			};

			for (const auto& list : lists)
			{
				auto removed = 0u;
				while (true)
				{
					std::vector<std::pair<std::size_t, std::array<float, 3>>> points;
					for (auto i = 0u; i < spawns.size(); i++)
					{
						if (std::ranges::contains(list.classnames, find_value(spawns[i], "classname")))
						{
							points.emplace_back(i, parse_origin(find_value(spawns[i], "origin")));
						}
					}

					if (points.size() <= list.limit)
					{
						break;
					}

					const auto is_mode_spawn = [&spawns](const auto& point)
					{
						return !find_value(spawns[point.first], "script_gameobjectname").empty();
					};

					const auto has_mode_spawns = std::ranges::any_of(points, is_mode_spawn);
					std::pair crowded{std::array{FLT_MAX, FLT_MAX}, points.front().first};
					for (const auto& point : points)
					{
						if (has_mode_spawns && !is_mode_spawn(point))
						{
							continue;
						}

						const auto& [index, origin] = point;
						std::array nearest{FLT_MAX, FLT_MAX};
						for (const auto& [other, other_origin] : points)
						{
							const auto distance = other != index ? get_distance(origin, other_origin) : FLT_MAX;
							if (distance < nearest[0])
							{
								nearest = {distance, nearest[0]};
							}
							else
							{
								nearest[1] = std::min(nearest[1], distance);
							}
						}

						crowded = std::min(crowded, std::pair{nearest, index});
					}

					spawns.erase(spawns.begin() + crowded.second);
					removed++;
				}

				if (removed)
				{
					ZONETOOL_WARNING("mapents \"%s\": %u \"%s\" points left out, BO3 has room for %zu", map_name.data(), removed, list.classnames.front().data(), list.limit);
				}
			}
		}

		struct team_side
		{
			const char* classname;
			std::vector<std::array<float, 3>> places; // flag or start points of the team
		};

		float get_side_distance(const team_side& side, const std::array<float, 3>& origin)
		{
			auto nearest = FLT_MAX;
			for (const auto& place : side.places)
			{
				nearest = std::min(nearest, get_distance(origin, place));
			}

			return nearest;
		}

		void split_team_spawns(std::vector<entity>& spawns, const std::vector<entity>& entities, spawn_placer& placer, const char* mode_key, const std::array<team_side, 2>& sides, const std::string& map_name)
		{
			const auto has_side = [&spawns](const team_side& side) { return std::ranges::any_of(spawns, [&](const entity& spawn) { return find_value(spawn, "classname") == side.classname; }); };
			if (std::ranges::all_of(sides, has_side) || std::ranges::any_of(sides, [](const team_side& side) { return side.places.empty(); }))
			{
				return;
			}

			std::erase_if(spawns, [&](const entity& spawn) { return std::ranges::contains(sides, find_value(spawn, "classname"), &team_side::classname); });
			for (const auto* source_key : {mode_key, "tdm"}) // without points of the mode, its scripts end the level (onspawnplayer in _spawning.gsc)
			{
				const auto count = spawns.size();
				for (const auto& source : entities)
				{
					if (find_value(source, "classname") != "mp_spawn_point" || !matches_rule(source, {source_key, nullptr, nullptr, {}}))
					{
						continue;
					}

					const auto origin = parse_origin(find_value(source, "origin"));
					if (auto spawn = placer.make_spawn(source, get_side_distance(sides[0], origin) < get_side_distance(sides[1], origin) ? sides[0].classname : sides[1].classname))
					{
						spawns.emplace_back(std::move(*spawn));
					}
				}

				if (spawns.size() != count)
				{
					ZONETOOL_INFO("mapents \"%s\": %zu T9 \"%s\" points are split between \"%s\" and \"%s\"", map_name.data(), spawns.size() - count, source_key, sides[0].classname, sides[1].classname);
					return;
				}
			}
		}

		void split_mode_spawns(std::vector<entity>& spawns, const std::vector<entity>& entities, spawn_placer& placer, const std::string& map_name)
		{
			const auto find_flag = [&](const std::string_view targetname)
			{
				const auto* flag = find_entity(entities, targetname);
				return flag ? std::vector{parse_origin(find_value(*flag, "origin"))} : std::vector<std::array<float, 3>>{};
			};

			const auto find_starts = [&](const std::string_view classname)
			{
				std::vector<std::array<float, 3>> places;
				for (const auto& spawn : spawns)
				{
					if (find_value(spawn, "classname") == classname)
					{
						places.push_back(parse_origin(find_value(spawn, "origin")));
					}
				}

				return places;
			};

			split_team_spawns(spawns, entities, placer, "ctf", {{{"mp_ctf_spawn_allies", find_flag("ctf_flag_allies")}, {"mp_ctf_spawn_axis", find_flag("ctf_flag_axis")}}}, map_name);
			split_team_spawns(spawns, entities, placer, "demolition", {{{"mp_dem_spawn_attacker", find_starts("mp_sd_spawn_attacker")}, {"mp_dem_spawn_defender", find_starts("mp_sd_spawn_defender")}}}, map_name);
		}

		void add_missing_spawns(std::vector<entity>& spawns, const std::string& map_name)
		{
			struct missing_spawn
			{
				const char* classname;
				std::vector<const char*> sources;
			};

			static const std::vector<missing_spawn> classes = // a mode without a start point ends at once (place_spawn_points in _spawnlogic.gsc)
			{
				{"mp_dm_spawn", {"mp_tdm_spawn"}},
				{"mp_dm_spawn_start", {"mp_tdm_spawn_allies_start", "mp_tdm_spawn_axis_start"}},
				{"mp_dom_spawn", {"mp_tdm_spawn"}},
				{"mp_dom_spawn_allies_start", {"mp_tdm_spawn_allies_start"}},
				{"mp_dom_spawn_axis_start", {"mp_tdm_spawn_axis_start"}},
				{"mp_ctf_spawn_allies_start", {"mp_tdm_spawn_allies_start"}},
				{"mp_ctf_spawn_axis_start", {"mp_tdm_spawn_axis_start"}},
				{"mp_dem_spawn_attacker_start", {"mp_sd_spawn_attacker"}},
				{"mp_dem_spawn_defender_start", {"mp_sd_spawn_defender"}},
				{"mp_dem_spawn_attackerot_start", {"mp_sd_spawn_attacker"}},
				{"mp_dem_spawn_defenderot_start", {"mp_sd_spawn_defender"}},
			};

			for (const auto& missing : classes)
			{
				const auto count = spawns.size();
				if (std::ranges::any_of(spawns, [&](const entity& spawn) { return find_value(spawn, "classname") == missing.classname; }))
				{
					continue;
				}

				for (auto i = 0ull; i < count; i++)
				{
					if (std::ranges::contains(missing.sources, find_value(spawns[i], "classname")))
					{
						auto spawn = spawns[i];
						set_value(spawn, "classname", missing.classname);
						spawns.emplace_back(std::move(spawn));
					}
				}

				if (spawns.size() == count)
				{
					ZONETOOL_WARNING("mapents \"%s\": no spawn point for \"%s\", the T9 map does not have this mode", map_name.data(), missing.classname);
				}
				else
				{
					ZONETOOL_INFO("mapents \"%s\": %zu \"%s\" points from \"%s\", T9 has none", map_name.data(), spawns.size() - count, missing.classname, missing.sources.front());
				}
			}
		}

		std::vector<entity> make_spawns(const std::vector<entity>& entities, const clipmap::ground_query* ground, const std::string& map_name)
		{
			std::vector<entity> spawns;
			spawn_placer placer(ground);
			for (const auto& rule : get_spawn_rules())
			{
				const auto count = spawns.size();
				const auto add_spawns = [&](const auto& is_match)
				{
					for (const auto& entity : entities)
					{
						for (const auto* classname : rule.classnames)
						{
							if (auto spawn = is_match(entity) ? placer.make_spawn(entity, classname) : std::nullopt)
							{
								spawns.emplace_back(std::move(*spawn));
							}
						}
					}
				};

				add_spawns([&rule](const entity& source) { return find_value(source, "classname") == "mp_spawn_point" && matches_rule(source, rule); });
				if (spawns.size() == count) // unused in T9, same class as in BO3
				{
					add_spawns([&rule](const entity& source) { return find_value(source, "classname") == rule.classnames.front(); });
				}
			}

			split_mode_spawns(spawns, entities, placer, map_name);
			add_missing_spawns(spawns, map_name);

			for (const auto& entity : entities)
			{
				const auto is_zone_spawn = std::ranges::any_of(entity, [](const auto& key)
				{
					return key.first.starts_with("koth_zone_") && key.second == "1";
				});

				if (is_zone_spawn && find_value(entity, "classname") == "mp_spawn_point" && !matches_rule(entity, {"tdm", nullptr, nullptr, {}}) && find_value(entity, "useAsStartSpawn") != "1")
				{
					if (auto spawn = placer.make_spawn(entity, "mp_tdm_spawn"))
					{
						spawn->emplace_back("script_gameobjectname", "koth");
						spawns.emplace_back(std::move(*spawn));
					}
				}
			}

			placer.log(map_name);
			remove_crowded_spawns(spawns, map_name);
			return spawns;
		}

		entity make_trigger_keys(const entity& source) // key set and spawnflags of stock BO3 triggers (mp_nuketown_x, mp_biodome, mp_sector, mp_spire)
		{
			entity keys;
			const auto is_step_trigger = find_value(source, "targetname") == "audio_step_trigger";
			for (const auto& [key, value] : source)
			{
				if (is_step_trigger && (key == "script_label" || key == "script_sound" || key == "script_noteworthy")) // old keys, T9 has no such aliases
				{
					continue;
				}

				if (is_step_trigger && key.starts_with("script_step_alias"))
				{
					keys.emplace_back(key.ends_with("_enter") ? "script_sound" : key.ends_with("_exit") ? "script_noteworthy" : "script_label", value);
				}
				else if (key == "classname" || key == "origin" || key == "targetname" || key == "target" || key == "cursorhint" || key == "dmg" || key == "_color"
					|| (key.starts_with("script_") && key != "script_location"))
				{
					keys.emplace_back(key, value);
				}
			}

			auto spawnflags = 0;
			if (!find_value(source, "CLIENTSIDE_TRIGGER").empty())
			{
				keys.emplace_back("CLIENTSIDE_TRIGGER", "1");
				spawnflags |= 128;
			}

			if (!find_value(source, "ENTITY_ACTOR").empty())
			{
				keys.emplace_back("AI_AXIS", "1");
				keys.emplace_back("AI_ALLIES", "1");
				keys.emplace_back("AI_NEUTRAL", "1");
				spawnflags |= 7;
			}

			if (spawnflags)
			{
				keys.emplace_back("spawnflags", std::to_string(spawnflags));
			}

			return keys;
		}

		void add_shape_triggers(std::vector<entity>& entities, const TriggerList* asset)
		{
			for (auto i = 0ull; asset && asset->groups && i < asset->groupCount; i++)
			{
				const auto source = read_entity(asset->groups[i]);
				if (!is_shape_trigger(source))
				{
					continue;
				}

				auto keys = make_trigger_keys(source);
				for (const auto* key : {"angles", "radius", "length", "width", "height"})
				{
					if (const auto value = find_value(source, key); !value.empty())
					{
						set_value(keys, key, std::string(value));
					}
				}

				entities.emplace_back(std::move(keys));
			}
		}

		std::vector<trigger> convert_triggers(const TriggerList* asset, const std::vector<entity>& entities, const std::string& map_name)
		{
			std::vector<trigger> triggers;
			std::map<std::string, unsigned int> skipped;
			for (auto i = 0ull; asset && asset->groups && i < asset->groupCount && i < asset->modelCount; i++)
			{
				const auto source = read_entity(asset->groups[i]);
				const auto classname = find_value(source, "classname");
				if (source.empty() || is_shape_trigger(source))
				{
					continue;
				}

				if (classname != "trigger_out_of_bounds" && classname != "trigger_hurt" && classname != "trigger_multiple" && classname != "trigger_use_touch")
				{
					skipped[std::string(classname)]++;
					continue;
				}

				const auto& model = asset->models[i];
				if (!model.hullCount)
				{
					continue;
				}

				trigger converted{};
				converted.keys = make_trigger_keys(source);
				if (const auto targetname = find_value(source, "targetname"); !targetname.empty() && find_value(source, "script_gameobjectname").empty())
				{
					const auto owner = std::ranges::find_if(entities, [&](const entity& candidate)
					{
						return find_value(candidate, "target") == targetname && !find_value(candidate, "script_gameobjectname").empty();
					});

					if (owner != entities.end())
					{
						converted.keys.emplace_back("script_gameobjectname", find_value(*owner, "script_gameobjectname"));
					}
				}

				for (auto h = 0u; h < model.hullCount; h++)
				{
					const auto& hull = asset->hulls[model.firstHull + h];
					auto& converted_hull = converted.hulls.emplace_back();
					std::memcpy(converted_hull.bounds.midPoint, hull.midPoint, sizeof(hull.midPoint));
					std::memcpy(converted_hull.bounds.halfSize, hull.halfSize, sizeof(hull.halfSize));
					converted_hull.contents = hull.contents;
					converted_hull.slabCount = hull.slabCount;
					converted_hull.firstSlab = static_cast<target::ushort>(converted.slabs.size());

					for (auto s = 0u; s < hull.slabCount; s++)
					{
						const auto& slab = asset->slabs[hull.firstSlab + s];
						auto& converted_slab = converted.slabs.emplace_back();
						std::memcpy(converted_slab.dir, slab.dir, sizeof(slab.dir));
						converted_slab.midPoint = slab.midPoint;
						converted_slab.halfSize = slab.halfSize;
					}
				}

				triggers.emplace_back(std::move(converted));
			}

			for (const auto& [classname, count] : skipped)
			{
				ZONETOOL_INFO("mapents \"%s\": %u \"%s\" triggers are not converted", map_name.data(), count, classname.data());
			}

			return triggers;
		}

		bool is_inside_hull(const trigger& trigger, const std::size_t index, const float x, const float y)
		{
			const auto& hull = trigger.hulls[index];
			if (std::abs(x - hull.bounds.midPoint[0]) > hull.bounds.halfSize[0] || std::abs(y - hull.bounds.midPoint[1]) > hull.bounds.halfSize[1])
			{
				return false;
			}

			return std::ranges::all_of(std::span(trigger.slabs).subspan(hull.firstSlab, hull.slabCount), [&](const target::TriggerSlab& slab)
			{
				return std::abs(slab.dir[2]) > 0.1f || std::abs(x * slab.dir[0] + y * slab.dir[1] - slab.midPoint) <= slab.halfSize;
			});
		}

		std::vector<std::array<float, 2>> make_hull_outline(const trigger& trigger, const std::size_t index)
		{
			const auto& hull = trigger.hulls[index];
			const auto& mid = hull.bounds.midPoint;
			const auto& half = hull.bounds.halfSize;
			std::vector<std::array<float, 2>> outline{{mid[0] - half[0], mid[1] - half[1]}, {mid[0] + half[0], mid[1] - half[1]},
				{mid[0] + half[0], mid[1] + half[1]}, {mid[0] - half[0], mid[1] + half[1]}};

			const auto clip = [&](const float normal_x, const float normal_y, const float distance)
			{
				std::vector<std::array<float, 2>> clipped;
				for (auto i = 0ull; i < outline.size(); i++)
				{
					const auto& a = outline[i];
					const auto& b = outline[(i + 1) % outline.size()];
					const auto side_a = a[0] * normal_x + a[1] * normal_y - distance;
					const auto side_b = b[0] * normal_x + b[1] * normal_y - distance;
					if (side_a <= 0.0f)
					{
						clipped.push_back(a);
					}

					if ((side_a < 0.0f && side_b > 0.0f) || (side_a > 0.0f && side_b < 0.0f))
					{
						const auto fraction = side_a / (side_a - side_b);
						clipped.push_back({a[0] + (b[0] - a[0]) * fraction, a[1] + (b[1] - a[1]) * fraction});
					}
				}

				outline = std::move(clipped);
			};

			for (const auto& slab : std::span(trigger.slabs).subspan(hull.firstSlab, hull.slabCount))
			{
				if (std::abs(slab.dir[2]) <= 0.1f)
				{
					clip(slab.dir[0], slab.dir[1], slab.midPoint + slab.halfSize);
					clip(-slab.dir[0], -slab.dir[1], slab.halfSize - slab.midPoint);
				}
			}

			return outline;
		}

		std::vector<entity> make_zone_edge_markers(const trigger& zone, const std::string& targetname, const clipmap::ground_query* ground)
		{
			constexpr auto spacing = 64.0f; // stock zones, mp_sector and mp_biodome
			const auto origin = parse_origin(find_value(zone.keys, "origin"));
			std::vector<entity> markers;
			for (auto i = 0ull; i < zone.hulls.size(); i++)
			{
				const auto outline = make_hull_outline(zone, i);
				const auto bottom = origin[2] + zone.hulls[i].bounds.midPoint[2] - zone.hulls[i].bounds.halfSize[2];
				for (auto edge = 0ull; edge < outline.size(); edge++)
				{
					const auto& a = outline[edge];
					const auto& b = outline[(edge + 1) % outline.size()];
					const auto length = std::hypot(b[0] - a[0], b[1] - a[1]);
					const auto count = static_cast<int>(length / spacing);
					const std::array<float, 2> inward{-(b[1] - a[1]) / length, (b[0] - a[0]) / length};
					for (auto step = 0; step < count; step++)
					{
						const auto fraction = (static_cast<float>(step) + 0.5f) / static_cast<float>(count);
						const auto x = a[0] + (b[0] - a[0]) * fraction;
						const auto y = a[1] + (b[1] - a[1]) * fraction;
						auto covered = false;
						for (auto other = 0ull; other < zone.hulls.size(); other++)
						{
							covered |= other != i && is_inside_hull(zone, other, x - inward[0] * 4.0f, y - inward[1] * 4.0f);
						}

						const auto world_x = origin[0] + x;
						const auto world_y = origin[1] + y;
						const auto floor = ground ? ground->find_surface_above(world_x, world_y, bottom - 32.0f, 80.0f) : std::nullopt;
						const auto z = floor.value_or(bottom);
						if (covered || (ground && (!floor || ground->is_blocked({world_x + inward[0] * 24.0f, world_y + inward[1] * 24.0f, z + 40.0f},
							{world_x - inward[0] * 24.0f, world_y - inward[1] * 24.0f, z + 40.0f}))))
						{
							continue;
						}

						const auto yaw = std::atan2(inward[1], inward[0]) * 180.0f / std::numbers::pi_v<float>;
						markers.push_back({{"classname", "script_struct"}, {"targetname", targetname}, {"script_gameobjectname", "koth"},
							{"origin", std::format("{} {} {}", world_x, world_y, z)}, {"angles", std::format("0 {} 0", yaw < 0.0f ? yaw + 360.0f : yaw)},
							{"script_fxid", z > bottom + 24.0f ? "zoneEdgeMarkerWndw" : "zoneEdgeMarker"}});
					}
				}
			}

			return markers;
		}

		const trigger* find_zone_trigger(const std::vector<trigger>& triggers, const std::array<float, 3>& center)
		{
			const auto found = std::ranges::find_if(triggers, [&](const trigger& candidate)
			{
				if (find_value(candidate.keys, "targetname") != "koth_zone_trigger")
				{
					return false;
				}

				const auto origin = parse_origin(find_value(candidate.keys, "origin"));
				for (auto i = 0ull; i < candidate.hulls.size(); i++)
				{
					if (is_inside_hull(candidate, i, center[0] - origin[0], center[1] - origin[1]))
					{
						return true;
					}
				}

				return false;
			});

			return found != triggers.end() ? &*found : nullptr;
		}

		std::vector<entity> make_hardpoint_entities(const std::vector<entity>& entities, const std::vector<trigger>& triggers, const clipmap::ground_query* ground,
			const std::string& map_name)
		{
			std::vector<entity> converted;
			for (const auto& zone : entities)
			{
				const auto targetname = std::string(find_value(zone, "target"));
				if (find_value(zone, "targetname") != "koth_zone_center" || find_value(zone, "classname") != "script_struct" || targetname.empty())
				{
					continue;
				}

				const auto* found = find_zone_trigger(triggers, parse_origin(find_value(zone, "origin")));
				if (!found)
				{
					continue;
				}

				const auto markers = make_zone_edge_markers(*found, targetname, ground);
				ZONETOOL_INFO("mapents \"%s\": %zu edge markers for hardpoint zone \"%s\"", map_name.data(), markers.size(), targetname.data());
				converted.insert(converted.end(), markers.begin(), markers.end());
			}

			return converted;
		}

		void make_flag_entities(std::vector<entity>& entities, const std::string& map_name) // T9 maps without capture the flag: the outer domination flags are the bases
		{
			const auto* first = find_entity(entities, "flag_primary", "script_label", "_a");
			const auto* last = find_entity(entities, "flag_primary", "script_label", "_c");
			const auto start = std::ranges::find_if(entities, [](const entity& source) { return matches_rule(source, {"tdm", "tdm", "1", {}}); });
			if (find_entity(entities, "ctf_flag_allies") || !first || !last || start == entities.end())
			{
				return;
			}

			const auto origins = std::array{std::string(find_value(*first, "origin")), std::string(find_value(*last, "origin"))};
			const auto allies = parse_origin(find_value(*start, "origin"));
			const auto allies_side = get_distance(allies, parse_origin(origins[0])) < get_distance(allies, parse_origin(origins[1])) ? 0 : 1;
			for (const std::string team : {"allies", "axis"})
			{
				const auto& origin = origins[team == "allies" ? allies_side : 1 - allies_side];
				const auto add = [&](const std::string& classname, const std::string& targetname, const entity& keys)
				{
					auto& added = entities.emplace_back(entity{{"classname", classname}, {"targetname", targetname}, {"origin", origin}, {"angles", "0 0 0"},
						{"script_gameobjectname", "ctf"}, {"script_team", team}});
					added.insert(added.end(), keys.begin(), keys.end());
				};

				add("script_model", "ctf_flag_" + team, {{"model", "p7_mp_flag_neutral"}});
				add("script_model", "ctf_flag_" + team + "_base", {{"model", "p7_mp_flag_base"}});
				add("trigger_radius", "ctf_flag_pickup_trig", {{"target", "ctf_flag_" + team}, {"radius", "32"}, {"height", "104"}}); // size of the T9 triggers
				add("trigger_radius", "ctf_flag_zone_trig", {{"radius", "32"}, {"height", "104"}});
			}

			ZONETOOL_INFO("mapents \"%s\": capture the flag at the domination flags A and C, T9 has none", map_name.data());
		}

		void remove_double_flags(std::vector<entity>& entities, const std::vector<trigger>& triggers, const std::string& map_name) // Domination makes an objective of each one (dom.gsc)
		{
			for (const auto* targetname : {"flag_primary", "flag_descriptor"})
			{
				std::map<std::string, std::vector<entity*>> flags;
				for (auto& candidate : entities)
				{
					if (find_value(candidate, "targetname") == targetname)
					{
						flags[std::string(find_value(candidate, "target"))].push_back(&candidate);
					}
				}

				for (const auto& [target_name, doubles] : flags)
				{
					const auto owner = std::ranges::find_if(triggers, [&](const trigger& candidate) { return find_value(candidate.keys, "targetname") == target_name; });
					if (target_name.empty() || doubles.size() < 2 || owner == triggers.end())
					{
						continue;
					}

					const auto center = parse_origin(find_value(owner->keys, "origin"));
					const auto* kept = *std::ranges::min_element(doubles, {}, [&](const entity* flag) { return get_distance(parse_origin(find_value(*flag, "origin")), center); });
					for (auto* flag : doubles)
					{
						if (flag != kept)
						{
							ZONETOOL_INFO("mapents \"%s\": second \"%s\" of \"%s\" at (%s) is left out", map_name.data(), targetname, target_name.data(),
								std::string(find_value(*flag, "origin")).data());
							flag->clear();
						}
					}
				}
			}
		}

		void remove_open_zones(std::vector<entity>& entities, const std::vector<trigger>& triggers, const std::string& map_name) // one zone without a trigger ends Hardpoint (setupzones in koth.gsc)
		{
			for (auto& zone : entities)
			{
				if (find_value(zone, "targetname") == "koth_zone_center" && !find_zone_trigger(triggers, parse_origin(find_value(zone, "origin"))))
				{
					ZONETOOL_INFO("mapents \"%s\": hardpoint zone \"%s\" has no trigger in T9 and is left out", map_name.data(), std::string(find_value(zone, "target")).data());
					zone.clear();
				}
			}
		}

		void check_modes(const std::vector<entity>& entities, const std::vector<trigger>& triggers, const std::vector<entity>& spawns, const std::string& map_name) // what the BO3 mode scripts ask for
		{
			const auto count = [&](const std::string_view targetname, const std::string_view mode)
			{
				const auto matches = [&](const entity& keys)
				{
					const auto modes = utils::string::split(std::string(find_value(keys, "script_gameobjectname")), ' ');
					return find_value(keys, "targetname") == targetname && find_value(keys, "classname") != "script_struct" && (modes.empty() || modes.front().empty() || std::ranges::contains(modes, mode));
				};

				return std::ranges::count_if(entities, matches) + std::ranges::count_if(triggers, [&](const trigger& candidate) { return matches(candidate.keys); });
			};

			static const std::vector<std::pair<std::string, std::vector<const char*>>> spawn_classes = // place_spawn_points and add_spawn_points of the mode scripts
			{
				{"tdm", {"mp_tdm_spawn", "mp_tdm_spawn_allies_start", "mp_tdm_spawn_axis_start"}},
				{"dm", {"mp_dm_spawn", "mp_dm_spawn_start"}},
				{"dom", {"mp_dom_spawn", "mp_dom_spawn_allies_start", "mp_dom_spawn_axis_start"}},
				{"ctf", {"mp_ctf_spawn_allies", "mp_ctf_spawn_axis", "mp_ctf_spawn_allies_start", "mp_ctf_spawn_axis_start"}},
				{"koth", {"mp_tdm_spawn", "mp_tdm_spawn_allies_start", "mp_tdm_spawn_axis_start"}},
				{"sd", {"mp_sd_spawn_attacker", "mp_sd_spawn_defender"}},
				{"dem", {"mp_dem_spawn_attacker", "mp_dem_spawn_defender", "mp_dem_spawn_attacker_start", "mp_dem_spawn_defender_start", "mp_dem_spawn_attackerot_start", "mp_dem_spawn_defenderot_start"}},
			};

			const auto has_intermission = std::ranges::any_of(entities, [](const entity& keys) { return find_value(keys, "classname") == "mp_global_intermission"; });
			const auto log_mode = [&](const std::string& mode, const bool has_objectives, const std::string& reason)
			{
				auto missing = std::string(has_objectives ? "" : reason);
				const auto classes = std::ranges::find(spawn_classes, mode, &decltype(spawn_classes)::value_type::first);
				for (const auto* classname : classes != spawn_classes.end() ? classes->second : std::vector<const char*>{})
				{
					if (std::ranges::none_of(spawns, [&](const entity& spawn) { return find_value(spawn, "classname") == classname && find_value(spawn, "script_gameobjectname").empty(); }))
					{
						missing += std::format("{}no \"{}\"", missing.empty() ? "" : ", ", classname);
					}
				}

				if (classes != spawn_classes.end() && !has_intermission)
				{
					missing += std::format("{}no \"mp_global_intermission\"", missing.empty() ? "" : ", ");
				}

				if (missing.empty())
				{
					ZONETOOL_INFO("mapents \"%s\": mode \"%s\" is complete", map_name.data(), mode.data());
				}
				else
				{
					ZONETOOL_WARNING("mapents \"%s\": mode \"%s\" cannot start, %s", map_name.data(), mode.data(), missing.data());
				}
			};

			log_mode("tdm", true, "");
			log_mode("dm", true, "");
			const auto flags = count("flag_primary", "dom");
			log_mode("dom", flags == 3 && count("flag_descriptor", "dom") >= flags && count("flag_trigger_a", "dom") == 1 && count("flag_trigger_b", "dom") == 1 && count("flag_trigger_c", "dom") == 1,
				"it needs 3 flags with a trigger and a descriptor each");
			log_mode("ctf", count("ctf_flag_pickup_trig", "ctf") == 2 && count("ctf_flag_zone_trig", "ctf") == 2, "it needs 2 flags and 2 bases");
			log_mode("koth", count("koth_zone_center", "koth") > 1, "the T9 map has no hardpoint zones");
			log_mode("sd", count("bombzone", "sd") == 2 && count("sd_bomb", "sd") == 1 && count("sd_bomb_pickup_trig", "sd") == 1, "the T9 map has no bomb sites");
			log_mode("dem", count("bombzone_dem", "dem") > 1 || count("bombzone", "sd") == 2, "the T9 map has no bomb sites");
			log_mode("minimap", count("minimap_corner", "tdm") == 2, "setupMiniMap needs 2 corners");
		}

		std::vector<entity> make_uplink_entities(const std::vector<entity>& entities) // TODO: T9 has no uplink, stock places it at the B flag and the CTF flags (mp_biodome, mp_apartments, mp_spire)
		{
			const auto* middle_flag = find_entity(entities, "flag_primary", "script_label", "_b");
			const auto* allies_flag = find_entity(entities, "ctf_flag_allies");
			const auto* axis_flag = find_entity(entities, "ctf_flag_axis");
			if (!middle_flag || !allies_flag || !axis_flag)
			{
				return {};
			}

			const auto raise = [](const entity& source, const float height)
			{
				const auto origin = parse_origin(find_value(source, "origin"));
				return std::format("{} {} {}", origin[0], origin[1], origin[2] + height);
			};

			return
			{
				{{"classname", "trigger_box"}, {"targetname", "ball_start"}, {"script_gameobjectname", "ball"}, {"origin", raise(*middle_flag, 32.0f)},
					{"length", "48"}, {"width", "48"}, {"height", "48"}},
				{{"classname", "trigger_radius"}, {"targetname", "ball_goal_allies"}, {"script_gameobjectname", "ball"}, {"origin", raise(*allies_flag, 124.0f)},
					{"radius", "70"}, {"height", "128"}},
				{{"classname", "trigger_radius"}, {"targetname", "ball_goal_axis"}, {"script_gameobjectname", "ball"}, {"origin", raise(*axis_flag, 124.0f)},
					{"radius", "70"}, {"height", "128"}},
			};
		}

		std::vector<entity> make_winner_circle(const std::vector<entity>& spawns) // TODO: T9 has no winner structs, the first start spawn group takes the stock layout
		{
			std::array<float, 3> center{};
			std::array<float, 2> forward{};
			auto count = 0.0f;
			for (const auto& spawn : spawns)
			{
				if (find_value(spawn, "classname") != "mp_tdm_spawn_allies_start")
				{
					continue;
				}

				const auto origin = parse_origin(find_value(spawn, "origin"));
				const auto yaw = parse_origin(find_value(spawn, "angles"))[1] * std::numbers::pi_v<float> / 180.0f;
				center = {center[0] + origin[0], center[1] + origin[1], center[2] + origin[2]};
				forward = {forward[0] + std::cos(yaw), forward[1] + std::sin(yaw)};
				count++;
			}

			if (count == 0.0f)
			{
				return {};
			}

			const auto yaw = std::atan2(forward[1], forward[0]);
			const auto place = [&](const char* targetname, const float x, const float y)
			{
				return entity{{"classname", "script_struct"}, {"targetname", targetname},
					{"origin", std::format("{} {} {}", center[0] / count + x * std::cos(yaw) - y * std::sin(yaw), center[1] / count + x * std::sin(yaw) + y * std::cos(yaw),
						center[2] / count)},
					{"angles", std::format("0 {} 0", yaw * 180.0f / std::numbers::pi_v<float>)}};
			};

			return {place("endgame_top_players_struct", 0.0f, 0.0f), place("TopPlayer1", 0.0f, 0.0f), place("TopPlayer2", -54.8f, -40.4f), place("TopPlayer3", -54.1f, 41.0f)};
		}

		std::optional<entity> make_glass(const entity& source, const std::vector<glasses::pane>& panes)
		{
			const auto origin = parse_origin(find_value(source, "origin"));
			const auto pane = std::ranges::find_if(panes, [&](const glasses::pane& candidate)
			{
				return std::abs(candidate.source->origin[0] - origin[0]) < 0.01f && std::abs(candidate.source->origin[1] - origin[1]) < 0.01f
					&& std::abs(candidate.source->origin[2] - origin[2]) < 0.01f;
			});

			if (pane == panes.end())
			{
				return {};
			}

			entity glass{{"classname", "glass"}, {"origin", std::string(find_value(source, "origin"))}, {"model", std::format("*{}", pane->brush_model)},
				{"type", glasses::get_def_name(*pane->source)}};
			for (const auto key : {"angles", "_color", "noFrameShards"})
			{
				if (const auto value = find_value(source, key); !value.empty())
				{
					glass.emplace_back(key, std::string(value));
				}
			}

			return glass;
		}

		entity make_effect(const fx::placed_effect& effect)
		{
			entity converted{{"classname", "fx"}, {"fxdef", effect.name}, {"origin", std::format("{} {} {}", effect.origin[0], effect.origin[1], effect.origin[2])},
				{"angles", std::format("{} {} {}", effect.angles[0], effect.angles[1], effect.angles[2])}, {"fxstate1", "1"}, {"fxstate2", "1"}, {"fxstate3", "1"},
				{"fxstate4", "1"}, {"primaryLightFraction", "1"}, {"timescale", "1"}};
			if (effect.start_msec != -1)
			{
				converted.emplace_back("delay", std::to_string(effect.start_msec));
			}

			if (effect.scale != 1.0f)
			{
				converted.emplace_back("modelscale", std::format("{}", effect.scale));
			}

			return converted;
		}

		std::string make_entity_string(const std::vector<entity>& entities, const std::vector<trigger>& triggers, const std::vector<entity>& spawns, const clipmap::ground_query* ground,
			const std::vector<glasses::pane>& panes, const std::vector<brush_entity>& brush_entities, const std::vector<fx::placed_effect>& effects,
			const std::vector<navmesh::jump>& jumps, const std::set<std::string>& animated_scenes, const reference_map::converted_map* reference,
			const std::vector<entity>& vehicles, const std::vector<destructible_prop>& props, const std::string& map_name)
		{
			std::string world_text;
			std::string text;
			std::map<std::string, unsigned int> skipped;
			auto lost_destructibles = 0u;
			auto glass_count = 0u;
			auto brush_count = 0u;
			auto game_mode_models = 0u;
			auto converted_props = 0u;
			for (auto index = 0ull; index < entities.size(); index++)
			{
				const auto& entity = entities[index];
				const auto classname = find_value(entity, "classname");
				const auto brush = std::ranges::find(brush_entities, index, &brush_entity::group);
				if (brush != brush_entities.end() && classname != "glass")
				{
					auto converted = entity;
					set_value(converted, "model", std::format("*{}", brush->brush_model));
					if (const auto* height = classname == "heli_height_lock" ? find_entity(entities, "air_support_height") : nullptr) // T9 flies at about 7000 units
					{
						auto origin = parse_origin(find_value(entity, "origin"));
						origin[2] = parse_origin(find_value(*height, "origin"))[2];
						set_value(converted, "origin", std::format("{} {} {}", origin[0], origin[1], origin[2]));
					}

					text += make_entity_text(converted);
					brush_count++;
					continue;
				}

				if (classname == "worldspawn")
				{
					world_text = make_entity_text(make_worldspawn(entity, map_name));
					continue;
				}

				if (classname == "glass")
				{
					if (const auto glass = make_glass(entity, panes))
					{
						text += make_entity_text(*glass);
						glass_count++;
						continue;
					}
				}

				if (const auto model = find_game_mode_model(entity))
				{
					auto converted = entity;
					set_value(converted, "model", *model);
					text += make_entity_text(converted);
					game_mode_models++;
					if (model->starts_with("p7_") && *model != find_value(entity, "model"))
					{
						ZONETOOL_WARNING("mapents \"%s\": \"%s\" uses the stock BO3 model \"%s\", its T9 model \"%s\" is not loaded", map_name.data(),
							std::string(find_value(entity, "targetname")).data(), model->data(), std::string(find_value(entity, "model")).data());
					}

					continue;
				}

				const auto starts_by_script = map_rules::is_event_scene(find_value(entity, "scriptbundlename"));
				if (classname == "scriptbundle_scene" && (is_playing_scene(entity) || starts_by_script) && animated_scenes.contains(std::string(find_value(entity, "scriptbundlename"))))
				{
					auto converted = entity;
					set_value(converted, "spawnflags", starts_by_script ? "0" : "2");
					text += make_entity_text(converted);
					continue;
				}

				if (!is_kept_entity(entity))
				{
					if (!entity.empty() && classname != "mp_spawn_point" && classname != "mp_tdm_spawn_team1_start" && classname != "mp_tdm_spawn_team2_start")
					{
						skipped[std::string(classname)]++;
					}

					continue;
				}

				auto converted = entity;
				const auto lost = std::erase_if(converted, is_destructible_key) != 0;
				const auto prop = std::ranges::find(props, index, &destructible_prop::entity);
				if (const auto* destructible = prop != props.end() ? destructibles::convert_prop(*prop) : nullptr)
				{
					set_value(converted, "targetname", "destructible");
					set_value(converted, "model", destructible->model);
					set_value(converted, "destructibledef", destructible->definition);
					converted_props++;
				}
				else
				{
					lost_destructibles += lost;
				}

				text += make_entity_text(converted);
			}

			for (const auto& spawn : spawns)
			{
				text += make_entity_text(spawn);
			}

			auto extra = make_hardpoint_entities(entities, triggers, ground, map_name);
			if (reference)
			{
				extra.insert(extra.end(), reference->entities.begin(), reference->entities.end());
			}

			for (const auto& converted : {make_uplink_entities(entities), make_winner_circle(spawns)})
			{
				const auto is_known = std::ranges::any_of(converted, [&](const entity& candidate)
				{
					const auto targetname = find_value(candidate, "targetname");
					return find_entity(extra, targetname) || find_entity(entities, targetname);
				});

				if (!is_known)
				{
					extra.insert(extra.end(), converted.begin(), converted.end());
				}
			}

			extra.insert(extra.end(), vehicles.begin(), vehicles.end());
			text += navmesh::make_entity_text(jumps); // node order of the gameworld (0x14256CFE0)
			for (const auto& entity : extra)
			{
				text += make_entity_text(entity);
			}

			for (const auto& effect : effects)
			{
				text += make_entity_text(make_effect(effect));
			}

			for (auto i = 0u; i < triggers.size(); i++)
			{
				auto keys = triggers[i].keys;
				keys.emplace_back("model", std::format("?{}", i)); // TODO: re-verify trigger model prefix in T7
				text += make_entity_text(keys);
			}

			for (const auto& [classname, count] : skipped)
			{
				ZONETOOL_INFO("mapents \"%s\": %u \"%s\" entities are not converted", map_name.data(), count, classname.data());
			}

			if (converted_props)
			{
				ZONETOOL_INFO("mapents \"%s\": %u destructible script models", map_name.data(), converted_props);
			}

			if (lost_destructibles)
			{
				ZONETOOL_WARNING("mapents \"%s\": %u script models lose their T9 destructible def", map_name.data(), lost_destructibles);
			}

			if (world_text.empty())
			{
				ZONETOOL_WARNING("mapents \"%s\": the T9 entity list has no worldspawn", map_name.data());
				world_text = make_entity_text(make_worldspawn({{"classname", "worldspawn"}}, map_name));
			}

			ZONETOOL_INFO("mapents \"%s\": %zu spawn points, %zu triggers, %u glass panes, %u brush models, %u game mode models", map_name.data(), spawns.size(),
				triggers.size(), glass_count, brush_count, game_mode_models);
			return world_text + text;
		}

		void fill_triggers(const std::vector<trigger>& triggers, target::MapTriggers& converted, utils::memory::allocator& allocator)
		{
			std::vector<target::TriggerHull> hulls;
			std::vector<target::TriggerSlab> slabs;
			converted.count = static_cast<std::uint32_t>(triggers.size());
			converted.models = allocator.allocate_array<target::TriggerModel>(triggers.size());
			for (auto i = 0u; i < triggers.size(); i++)
			{
				auto& model = converted.models[i];
				model.contents = triggers[i].hulls[0].contents;
				model.hullCount = static_cast<target::ushort>(triggers[i].hulls.size());
				model.firstHull = static_cast<target::ushort>(hulls.size());

				for (auto hull : triggers[i].hulls)
				{
					hull.firstSlab = static_cast<target::ushort>(hull.firstSlab + slabs.size());
					hulls.emplace_back(hull);
				}

				slabs.insert(slabs.end(), triggers[i].slabs.begin(), triggers[i].slabs.end());
			}

			converted.hullCount = static_cast<std::uint32_t>(hulls.size());
			converted.hulls = allocator.allocate_array<target::TriggerHull>(hulls.size());
			std::ranges::copy(hulls, converted.hulls);
			converted.slabCount = static_cast<std::uint32_t>(slabs.size());
			converted.slabs = allocator.allocate_array<target::TriggerSlab>(slabs.size());
			std::ranges::copy(slabs, converted.slabs);
		}
	}

	std::vector<entity> find_objectives(const EntityList* entities, const TriggerList* triggers)
	{
		auto objectives = read_entities(entities);
		for (auto i = 0ull; triggers && triggers->groups && i < triggers->groupCount; i++)
		{
			objectives.push_back(read_entity(triggers->groups[i]));
		}

		return objectives;
	}

	std::map<std::string, int> find_flag_rings(const TriggerList* triggers)
	{
		std::map<std::string, int> rings;
		for (auto i = 0ull; triggers && triggers->groups && i < triggers->groupCount && i < triggers->modelCount; i++)
		{
			constexpr std::string_view prefix = "flag_trigger_";
			const auto entity = read_entity(triggers->groups[i]);
			const auto targetname = find_value(entity, "targetname");
			if (!targetname.starts_with(prefix) || !triggers->models[i].hullCount)
			{
				continue;
			}

			const auto& hull = triggers->hulls[triggers->models[i].firstHull];
			const auto radius = std::max(hull.halfSize[0], hull.halfSize[1]);
			if (radius < 140.0f) // the common ring has a radius of 160
			{
				rings.emplace(targetname.substr(prefix.size()), radius < 105.0f ? 90 : 120);
			}
		}

		return rings;
	}

	std::set<std::string> find_room_names(const TriggerList* triggers)
	{
		std::set<std::string> names;
		for (auto i = 0ull; triggers && triggers->groups && i < triggers->groupCount; i++)
		{
			const auto entity = read_entity(triggers->groups[i]);
			if (const auto name = find_value(entity, "script_ambientroom"); !name.empty())
			{
				names.emplace(name);
			}
		}

		return names;
	}

	std::map<std::string, bool> find_script_sounds(const EntityList* entities, const TriggerList* triggers)
	{
		std::map<std::string, bool> sounds;
		for (const auto& entity : read_entities(entities))
		{
			if (const auto sound = find_value(entity, "script_sound"); !sound.empty())
			{
				sounds[std::string(sound)] |= find_value(entity, "script_looping") == "1";
			}
		}

		for (auto i = 0ull; triggers && triggers->groups && i < triggers->groupCount; i++)
		{
			const auto keys = make_trigger_keys(read_entity(triggers->groups[i]));
			const auto is_step_trigger = find_value(keys, "targetname") == "audio_step_trigger";
			if (!is_step_trigger && find_value(keys, "targetname") != "audio_bump_trigger")
			{
				continue;
			}

			for (const auto key : {"script_label", "script_sound", "script_noteworthy"})
			{
				const auto sound = std::string(find_value(keys, key));
				if (sound.empty() || !is_step_trigger && std::string_view(key) == "script_label")
				{
					continue;
				}

				for (const auto suffix : is_step_trigger ? std::vector{"_plr", "_npc"} : std::vector{""})
				{
					sounds.try_emplace(sound + suffix, false);
				}
			}
		}

		return sounds;
	}

	std::string find_lut_name(const EntityList* entities)
	{
		for (const auto& entity : read_entities(entities))
		{
			if (find_value(entity, "classname") == "worldspawn")
			{
				return std::string(find_value(entity, "lutmaterial"));
			}
		}

		return {};
	}

	std::optional<std::array<float, 2>> find_spawn_heights(const EntityList* entities)
	{
		std::array<float, 2> heights{FLT_MAX, -FLT_MAX};
		for (const auto& entity : read_entities(entities))
		{
			if (find_value(entity, "classname").contains("spawn") && !find_value(entity, "origin").empty())
			{
				const auto height = parse_origin(find_value(entity, "origin"))[2];
				heights = {std::min(heights[0], height), std::max(heights[1], height)};
			}
		}

		return heights[0] <= heights[1] ? std::optional(heights) : std::nullopt;
	}

	std::optional<minimap_frame> find_minimap_frame(const EntityList* entities)
	{
		std::vector<std::array<float, 3>> corners;
		auto north_yaw = 0.0f; // without the key (sub_141B25BD6)
		for (const auto& entity : read_entities(entities))
		{
			if (find_value(entity, "targetname") == "minimap_corner" && !find_value(entity, "origin").empty())
			{
				corners.emplace_back(parse_origin(find_value(entity, "origin")));
			}

			if (find_value(entity, "classname") == "worldspawn" && !find_value(entity, "northyaw").empty())
			{
				north_yaw = std::stof(std::string(find_value(entity, "northyaw")));
			}
		}

		if (corners.size() != 2)
		{
			return {};
		}

		minimap_frame frame{};
		for (auto axis = 0; axis < 2; axis++)
		{
			frame.mins[axis] = std::min(corners[0][axis], corners[1][axis]);
			frame.maxs[axis] = std::max(corners[0][axis], corners[1][axis]);
		}

		frame.north_yaw = north_yaw;
		return frame;
	}

	std::vector<entity> find_models(const EntityList* entities)
	{
		auto models = read_entities(entities);
		std::erase_if(models, [](const entity& candidate)
		{
			const auto model = find_value(candidate, "model");
			return model.empty() || model.starts_with('*') || model.starts_with('?');
		});

		return models;
	}

	std::vector<placed_vehicle> find_destructible_vehicles(const EntityList* entities) // the T9 game drops these entities, the static ones are in the static model list
	{
		std::vector<placed_vehicle> vehicles;
		for (const auto& entity : read_entities(entities))
		{
			if (find_value(entity, "classname") != "vehicleassembly" || find_value(entity, "role") != "dest" || find_value(entity, "origin").empty())
			{
				continue;
			}

			const auto scale = std::string(find_value(entity, "modelscale"));
			vehicles.emplace_back(std::string(find_value(entity, "gdtasset")), std::string(find_value(entity, "preset")), std::string(find_value(entity, "locale_slot_name")), std::string(find_value(entity, "env_slot_name")),
				parse_origin(find_value(entity, "origin")), find_value(entity, "angles").empty() ? std::array<float, 3>{} : parse_origin(find_value(entity, "angles")),
				scale.empty() ? 1.0f : std::stof(scale));
		}

		return vehicles;
	}

	std::map<std::string, std::array<float, 3>> find_bone_turns(const EntityList* entities, const float* origin) // tank turrets, trailer doors
	{
		constexpr std::string_view prefix = "br.";
		std::map<std::string, std::array<float, 3>> turns;
		for (const auto& entity : read_entities(entities))
		{
			const auto place = parse_origin(find_value(entity, "origin"));
			if (find_value(entity, "classname") != "vehicleassembly" || std::max({std::abs(place[0] - origin[0]), std::abs(place[1] - origin[1]), std::abs(place[2] - origin[2])}) > 1.0f)
			{
				continue;
			}

			for (const auto& [key, value] : entity)
			{
				if (key.starts_with(prefix))
				{
					turns[key.substr(prefix.size())] = parse_origin(value);
				}
			}
		}

		return turns;
	}

	std::vector<destructible_prop> find_destructible_props(const EntityList* entities)
	{
		std::vector<destructible_prop> props;
		const auto source = read_entities(entities);
		for (auto i = 0ull; i < source.size(); i++)
		{
			const auto& entity = source[i];
			if (find_value(entity, "classname") != "script_model" || find_value(entity, "destructibledef").empty() || !is_kept_entity(entity))
			{
				continue;
			}

			const auto scale = std::string(find_value(entity, "modelscale"));
			props.push_back({i, std::string(find_value(entity, "model")), std::string(find_value(entity, "destructibledef")), std::string(find_value(entity, "script_noteworthy")),
				parse_origin(find_value(entity, "origin")), find_value(entity, "angles").empty() ? std::array<float, 3>{} : parse_origin(find_value(entity, "angles")),
				scale.empty() ? 1.0f : std::stof(scale)});
		}

		for (auto i = 0ull; i < source.size(); i++)
		{
			const auto targetname = find_value(source[i], "targetname");
			if (find_value(source[i], "classname") != "script_brushmodel" || !targetname.ends_with("_clip"))
			{
				continue;
			}

			const auto origin = parse_origin(find_value(source[i], "origin"));
			auto* owner = static_cast<destructible_prop*>(nullptr);
			auto closest = 32.0f;
			for (auto& prop : props)
			{
				const auto distance = std::hypot(prop.origin[0] - origin[0], prop.origin[1] - origin[1]);
				if (!prop.group.empty() && targetname == prop.group + "_clip" && std::abs(prop.origin[2] - origin[2]) < 72.0f && distance < closest)
				{
					owner = &prop;
					closest = distance;
				}
			}

			if (owner)
			{
				owner->clips.push_back(i);
			}
		}

		return props;
	}

	std::vector<placed_brush> find_static_brushes(const EntityList* entities, const bool of_modes)
	{
		std::vector<placed_brush> brushes;
		for (auto i = 0ull; entities && entities->groups && i < entities->groupCount; i++)
		{
			const auto& group = entities->groups[i];
			const auto entity = read_entity(group);
			const auto modes = find_value(entity, "script_gameobjectname");
			const auto is_of_one_mode = !modes.empty() && !modes.contains("tdm");
			if (find_value(entity, "classname") != "script_brushmodel" || group.clipModel <= 0 || is_of_one_mode != of_modes)
			{
				continue;
			}

			brushes.emplace_back(static_cast<std::uint32_t>(group.clipModel), find_value(entity, "origin").empty() ? std::array<float, 3>{} : parse_origin(find_value(entity, "origin")),
				find_value(entity, "angles").empty() ? std::array<float, 3>{} : parse_origin(find_value(entity, "angles")), std::string(find_value(entity, "targetname")),
				modes.contains("dom") || modes.contains("koth"));
		}

		return brushes;
	}

	std::vector<placed_scene> find_scenes(const EntityList* entities)
	{
		std::vector<placed_scene> scenes;
		for (const auto& entity : read_entities(entities))
		{
			if (find_value(entity, "classname") != "scriptbundle_scene" || find_value(entity, "origin").empty() || !is_spawned_scene(entity))
			{
				continue;
			}

			const auto scale = std::string(find_value(entity, "modelscale"));
			scenes.push_back({std::string(find_value(entity, "scriptbundlename")), parse_origin(find_value(entity, "origin")),
				find_value(entity, "angles").empty() ? std::array<float, 3>{} : parse_origin(find_value(entity, "angles")), scale.empty() ? 1.0f : std::stof(scale), is_playing_scene(entity), is_waiting_scene(entity)});
		}

		return scenes;
	}

	std::vector<entity> find_vehicle_nodes(const EntityList* entities)
	{
		auto nodes = read_entities(entities);
		std::erase_if(nodes, [](const entity& entity) { return !find_value(entity, "classname").starts_with("info_vehicle_node"); });
		std::ranges::stable_partition(nodes, [](const entity& entity) { return find_value(entity, "targetname") == "train_start"; });
		return nodes;
	}

	entity find_named_entity(const EntityList* entities, const std::string_view target_name)
	{
		for (const auto& entity : read_entities(entities))
		{
			if (find_value(entity, "targetname") == target_name)
			{
				return entity;
			}
		}

		return {};
	}

	std::vector<zip_line> find_zip_lines(const EntityList* entities)
	{
		std::vector<zip_line> lines;
		const auto source = read_entities(entities);
		for (const auto& entity : source)
		{
			const auto target = find_value(entity, "target");
			const auto end = find_value(entity, "script_noteworthy") == "zipline_start" && !target.empty()
				? std::ranges::find_if(source, [&](const auto& other) { return find_value(other, "targetname") == target; }) : source.end();
			if (end == source.end())
			{
				continue;
			}

			const auto radius = std::string(find_value(entity, "radius"));
			const auto height = std::string(find_value(entity, "height"));
			lines.push_back({parse_origin(find_value(entity, "origin")), parse_origin(find_value(*end, "origin")), radius.empty() ? 96.0f : std::stof(radius),
				height.empty() ? 128.0f : std::stof(height), std::string(find_value(entity, "script_gameobjectname"))});
		}

		return lines;
	}

	std::vector<placed_cable> find_cables(const EntityList* entities) // TODO: the zone does not hold the targets, the ends come from the target names
	{
		std::vector<rope_anchor> anchors;
		for (const auto& entity : read_entities(entities))
		{
			const auto target = std::string(find_value(entity, "target"));
			const auto split = target.find("_auto");
			if (find_value(entity, "classname") != "rope" || find_value(entity, "origin").empty() || split == std::string::npos)
			{
				continue;
			}

			const auto width = std::string(find_value(entity, "width"));
			const auto length_scale = std::string(find_value(entity, "length_scale"));
			const auto length = std::string(find_value(entity, "length"));
			anchors.emplace_back(target.substr(0, split), std::atoi(target.data() + split + 5), parse_origin(find_value(entity, "origin")), width.empty() ? 1.0f : std::stof(width),
				length_scale.empty() ? 1.0f : std::stof(length_scale), length.empty() ? 0.0f : std::stof(length));
		}

		const auto get_distance = [](const rope_anchor& a, const rope_anchor& b)
		{
			return std::hypot(a.origin[0] - b.origin[0], a.origin[1] - b.origin[1], a.origin[2] - b.origin[2]);
		};

		std::vector<placed_cable> cables;
		const auto add_cable = [&](const rope_anchor& a, const rope_anchor& b)
		{
			const auto length = std::max(a.length, b.length);
			if (length == 0.0f || length >= get_distance(a, b))
			{
				cables.emplace_back(a.origin, b.origin, a.width, std::max(a.length_scale, b.length_scale));
			}
		};

		std::ranges::sort(anchors, {}, [](const rope_anchor& anchor) { return std::pair(anchor.prefab, anchor.number); });
		std::vector<rope_anchor> open;
		for (auto i = 0u; i < anchors.size();)
		{
			auto end = i;
			while (end < anchors.size() && anchors[end].prefab == anchors[i].prefab && anchors[end].number == anchors[i].number)
			{
				end++;
			}

			if (end - i == 2) // both run to one point that the zone does not hold
			{
				add_cable(anchors[i], anchors[i + 1]);
			}
			else
			{
				open.insert(open.end(), anchors.begin() + i, anchors.begin() + end);
			}

			i = end;
		}

		const auto max_crossarm = 200.0f;
		const auto max_span = 2200.0f;
		const auto find_crossarm = [&](const std::size_t first, const std::size_t count) // wires side by side on one pole
		{
			for (auto i = first; i < first + count; i++)
			{
				for (auto other = first; other < i; other++)
				{
					if (i >= open.size() || open[i].prefab != open[first].prefab || get_distance(open[i], open[other]) > max_crossarm)
					{
						return false;
					}
				}
			}

			const auto& a = open[first].origin;
			const auto& b = open[first + 1].origin;
			return count > 2 || std::hypot(a[0] - b[0], a[1] - b[1]) > std::abs(a[2] - b[2]);
		};

		for (auto i = 0u; i < open.size();)
		{
			const auto count = find_crossarm(i, 4) ? 4u : 2u;
			if (!find_crossarm(i, count) || !find_crossarm(i + count, count) || open[i].prefab != open[i + count].prefab || get_distance(open[i], open[i + count]) > max_span)
			{
				i += count == 4 ? 4 : 1;
				continue;
			}

			std::vector<std::size_t> order(count), best;
			std::iota(order.begin(), order.end(), i + count);
			auto best_length = std::numeric_limits<float>::max();
			do
			{
				auto length = 0.0f;
				for (auto wire = 0u; wire < count; wire++)
				{
					length += get_distance(open[i + wire], open[order[wire]]);
				}

				if (length < best_length)
				{
					best_length = length;
					best = order;
				}
			} while (std::ranges::next_permutation(order).found);

			for (auto wire = 0u; wire < count; wire++)
			{
				add_cable(open[i + wire], open[best[wire]]);
			}

			i += count;
		}

		ZONETOOL_INFO("mapents: %zu rope entities, %zu cables", anchors.size(), cables.size());
		return cables;
	}

	std::vector<brush_entity> find_brush_entities(const EntityList* entities, const ClipMap* clip_map, const std::uint32_t first_brush_model, const std::string& map_name)
	{
		std::vector<brush_entity> result;
		std::unordered_map<std::int32_t, std::uint32_t> models;
		auto missing = 0u;
		for (auto i = 0ull; entities && entities->groups && i < entities->groupCount; i++)
		{
			const auto& group = entities->groups[i];
			const auto source = read_entity(group);
			const auto classname = find_value(source, "classname");
			if (classname != "script_brushmodel" && classname != "heli_height_lock")
			{
				continue;
			}

			if (!clip_map || !clip_map->meshes || group.clipModel <= 0 || static_cast<std::uint32_t>(group.clipModel) >= clip_map->meshCount)
			{
				missing++;
				continue;
			}

			const auto model = models.try_emplace(group.clipModel, first_brush_model + static_cast<std::uint32_t>(models.size())).first;
			result.push_back({i, &clip_map->meshes[group.clipModel], model->second});
		}

		if (missing)
		{
			ZONETOOL_WARNING("mapents \"%s\": %u script brush models have no T9 clip mesh and are not converted", map_name.data(), missing);
		}

		return result;
	}

	void dump(const EntityList* entities, const TriggerList* triggers, const clipmap::ground_query* ground, const std::vector<glasses::pane>& panes,
		const std::vector<brush_entity>& brush_entities, const std::vector<fx::placed_effect>& effects, const std::vector<navmesh::jump>& jumps,
		const std::set<std::string>& animated_scenes, const reference_map::converted_map* reference, const std::string& sun_flare, const std::string& map_name)
	{
		utils::memory::allocator allocator;

		const auto world_name = std::format("maps/mp/{}.d3dbsp", map_name); // sub_1422A27C0
		auto source_entities = read_entities(entities);
		order_minimap_corners(source_entities, map_name); // corner order read by _airsupport.gsc
		auto converted_triggers = convert_triggers(triggers, source_entities, map_name);
		if (reference)
		{
			converted_triggers.insert(converted_triggers.end(), reference->triggers.begin(), reference->triggers.end());
		}

		add_shape_triggers(source_entities, triggers);
		remove_open_zones(source_entities, converted_triggers, map_name);
		remove_double_flags(source_entities, converted_triggers, map_name);
		make_flag_entities(source_entities, map_name);
		const auto spawns = make_spawns(source_entities, ground, map_name);
		check_modes(source_entities, converted_triggers, spawns, map_name);

		auto placed_entities = destructibles::make_entities(entities);
		if (!sun_flare.empty())
		{
			placed_entities.push_back({{"classname", "klf"}, {"assetname", sun_flare}, {"origin", "0 0 0"}}); // sub_1402433A0
		}

		auto entity_string = make_entity_string(source_entities, converted_triggers, spawns, ground, panes, brush_entities, effects, jumps, animated_scenes, reference,
			placed_entities, find_destructible_props(entities), map_name);

		auto* converted = allocator.allocate<target::MapEnts>();
		converted->name = allocator.duplicate_string(world_name);
		converted->entityString = entity_string.data();
		converted->numEntityChars = static_cast<std::int32_t>(entity_string.size() + 1);
		fill_triggers(converted_triggers, converted->trigger, allocator);

		write_asset(target::ASSET_TYPE_MAP_ENTS, converted, world_name);
	}
}
