#include <std_include.hpp>
#include "include.hpp"
#include "map_entities.hpp"

#include <utils/string.hpp>

namespace zonetool::t7
{
	namespace converter::iw7::map_entities
	{
		namespace
		{
			const std::unordered_set<std::string> iw7_spawned =
			{
				"info_notnull", "info_volume_grapple", "info_volume", "trigger_radius", "trigger_rotatable_radius",
				"sound_blend", "script_model", "script_origin", "script_weapon", "script_vehicle_collmap", "script_item",
				"script_character",
				"trigger_use_touch", "trigger_use", "trigger_multiple", "trigger_disk", "trigger_hurt", "trigger_once",
				"trigger_damage", "light", "light_spot", "light_omni", "misc_mg42", "misc_turret", "script_brushmodel",
				"script_struct", "script_vehicle", "reflection_probe", "physicsvolume",
			};

			bool render_or_tool(const std::string& classname)
			{
				static const std::unordered_set<std::string> names =
				{
					"fx", "light", "light_spot", "light_omni", "reflection_probe", "umbra_volume", "export_volume",
					"build_light", "pbg_box", "nav_volume_passable", "heli_height_lock",
				};
				return names.contains(classname) || classname.starts_with("volume_");
			}

			bool bo3_meaning(const std::string& classname)
			{
				return classname == "script_vehicle" || classname == "info_vehicle_node" || classname.starts_with("actor_");
			}

			using name_table = std::unordered_map<std::string, std::string>;

			const name_table iw7_mode_names =
			{
				{ "koth", "hardpoint" }, { "dem", "dd" }, { "bombzone_dem", "dd_bombzone" },
			};

			const name_table iw7_demolition_names =
			{
				{ "bombzone_dem", "dd_bombzone" }, { "bombzone_clip_a", "dd_bombzone_clip_a" }, { "bombzone_clip_b", "dd_bombzone_clip_b" },
				{ "bombzone_clip_overtime", "dd_bombzone_clip_c" },
			};

			const name_table iw7_spawn_classes =
			{
				{ "mp_ctf_spawn_allies", "mp_ctf_spawn" }, { "mp_ctf_spawn_axis", "mp_ctf_spawn" },
				{ "mp_dom_spawn_flag_a", "mp_dom_spawn" }, { "mp_dom_spawn_flag_b", "mp_dom_spawn" }, { "mp_dom_spawn_flag_c", "mp_dom_spawn" },
				{ "mp_dem_spawn_attacker", "mp_dd_spawn_attacker" }, { "mp_dem_spawn_attacker_start", "mp_dd_spawn_attacker_start" },
				{ "mp_dem_spawn_defender", "mp_dd_spawn_defender" }, { "mp_dem_spawn_defender_start", "mp_dd_spawn_defender_start" },
			};

			const name_table iw7_uplink_spawns =
			{
				{ "mp_ctf_spawn_allies", "mp_ball_spawn" }, { "mp_ctf_spawn_axis", "mp_ball_spawn" },
				{ "mp_ctf_spawn_allies_start", "mp_ball_spawn_allies_start" }, { "mp_ctf_spawn_axis_start", "mp_ball_spawn_axis_start" },
			};

			std::vector<entity> path_nodes;
			std::vector<entity> script_models;
			std::vector<entity> light_entities;

			bool rename(entity& e, const std::string& key, const name_table& names)
			{
				const auto* value = e.get(key);
				const auto name = value ? names.find(*value) : names.end();
				if (name == names.end())
				{
					return false;
				}
				e.set(key, name->second);
				return true;
			}

			void rename_modes(entity& e)
			{
				const auto* modes = e.get("script_gameobjectname");
				if (!modes)
				{
					return;
				}
				std::string renamed;
				for (const auto& mode : utils::string::split(*modes, ' '))
				{
					const auto name = iw7_mode_names.find(mode);
					renamed += (renamed.empty() ? "" : " ") + (name == iw7_mode_names.end() ? mode : name->second);
				}
				e.set("script_gameobjectname", renamed);
			}

			zonetool::iw7::ExtentBounds trigger_extent(const entity& trigger, const std::vector<zonetool::iw7::TriggerModel>& models,
				const std::vector<zonetool::iw7::TriggerHull>& hulls)
			{
				const auto* model = trigger.get("model");
				const auto index = model && model->starts_with("?") ? std::strtoul(model->data() + 1, nullptr, 10) : models.size();
				if (index >= models.size())
				{
					return {};
				}
				zonetool::iw7::ExtentBounds extent{ { FLT_MAX, FLT_MAX, FLT_MAX }, { -FLT_MAX, -FLT_MAX, -FLT_MAX } };
				for (auto h = 0u; h < models[index].hullCount; h++)
				{
					const auto& bounds = hulls[models[index].firstHull + h].bounds;
					for (auto i = 0; i < 3; i++)
					{
						extent.mins[i] = std::min(extent.mins[i], bounds.midPoint[i] - bounds.halfSize[i]);
						extent.maxs[i] = std::max(extent.maxs[i], bounds.midPoint[i] + bounds.halfSize[i]);
					}
				}
				return extent;
			}

			std::array<float, 3> origin_of(const entity& e)
			{
				std::array<float, 3> origin{};
				if (const auto* text = e.get("origin"))
				{
					std::sscanf(text->data(), "%f %f %f", &origin[0], &origin[1], &origin[2]);
				}
				return origin;
			}

			bool holds(const entity& trigger, const zonetool::iw7::ExtentBounds& extent, const entity& point)
			{
				const auto origin = origin_of(trigger);
				const auto position = origin_of(point);
				for (auto i = 0; i < 3; i++)
				{
					if (position[i] < origin[i] + extent.mins[i] || position[i] > origin[i] + extent.maxs[i])
					{
						return false;
					}
				}
				return true;
			}

			std::string radius_of(const zonetool::iw7::ExtentBounds& extent)
			{
				return utils::string::va("%g", std::max(extent.maxs[0], extent.maxs[1]));
			}
		}

		void set_path_nodes(std::vector<entity> nodes)
		{
			path_nodes = std::move(nodes);
		}

		void set_script_models(std::vector<entity> models)
		{
			script_models = std::move(models);
		}

		void set_light_entities(std::vector<entity> lights)
		{
			light_entities = std::move(lights);
		}

		std::vector<entity> parse(const std::string& text)
		{
			std::vector<entity> out;
			std::size_t cursor = 0;
			while (true)
			{
				const auto open = text.find('{', cursor);
				if (open == std::string::npos)
				{
					break;
				}
				const auto close = text.find('}', open);
				if (close == std::string::npos)
				{
					throw std::runtime_error("map entities: unterminated entity");
				}
				entity e{};
				const auto body = text.substr(open + 1, close - open - 1);
				std::size_t start = 0;
				while (start < body.size())
				{
					auto end = body.find('\n', start);
					if (end == std::string::npos)
					{
						end = body.size();
					}
					const auto line = body.substr(start, end - start);
					start = end + 1;
					const auto first = line.find_first_not_of(" \t\r");
					if (first == std::string::npos)
					{
						continue;
					}
					key_value kv{};
					std::size_t after_key;
					if (line[first] == '"')
					{
						const auto k1 = line.find('"', first + 1);
						if (k1 == std::string::npos)
						{
							throw std::runtime_error("map entities: unterminated key in \"" + line + "\"");
						}
						kv.key = line.substr(first + 1, k1 - first - 1);
						after_key = k1 + 1;
					}
					else
					{
						const auto k1 = line.find_first_of(" \t", first);
						if (k1 == std::string::npos)
						{
							throw std::runtime_error("map entities: key without a value in \"" + line + "\"");
						}
						kv.key = line.substr(first, k1 - first);
						kv.quoted = false;
						after_key = k1;
					}
					const auto v0 = line.find('"', after_key);
					const auto v1 = v0 == std::string::npos ? v0 : line.find('"', v0 + 1);
					if (v1 == std::string::npos)
					{
						throw std::runtime_error("map entities: key without a quoted value in \"" + line + "\"");
					}
					kv.value = line.substr(v0 + 1, v1 - v0 - 1);
					e.keys.push_back(std::move(kv));
				}
				out.push_back(std::move(e));
				cursor = close + 1;
			}
			return out;
		}

		std::optional<ground_area> find_minimap_area(const std::vector<entity>& ents)
		{
			std::vector<std::array<float, 2>> corners;
			for (const auto& entity : ents)
			{
				const auto* origin = entity.is("targetname", "minimap_corner") ? entity.get("origin") : nullptr;
				std::array<float, 2> corner{};
				if (origin && std::sscanf(origin->data(), "%f %f", &corner[0], &corner[1]) == 2)
				{
					corners.push_back(corner);
				}
			}
			if (corners.size() != 2)
			{
				return {};
			}
			ground_area area;
			for (auto axis = 0; axis < 2; axis++)
			{
				area.mins[axis] = std::min(corners[0][axis], corners[1][axis]);
				area.maxs[axis] = std::max(corners[0][axis], corners[1][axis]);
			}
			return area;
		}

		std::string write(const std::vector<entity>& ents)
		{
			std::string out;
			for (const auto& e : ents)
			{
				out += "{\n";
				for (const auto& kv : e.keys)
				{
					out += (kv.quoted ? "\"" + kv.key + "\"" : kv.key) + " \"" + kv.value + "\"\n";
				}
				out += "}\n";
			}
			return out;
		}

		void keep_spawnable(std::vector<entity>& ents)
		{
			std::map<std::string, unsigned int> dropped, structs;
			auto nodes = 0u;
			auto out_of_bounds = 0u;
			std::vector<entity> kept;
			kept.reserve(ents.size());
			for (auto i = 0u; i < ents.size(); i++)
			{
				auto& e = ents[i];
				const auto* found = e.get("classname");
				const auto classname = found ? *found : std::string{};
				if (i == 0 && classname == "worldspawn")
				{
					kept.push_back(std::move(e));
					continue;
				}
				if (classname.starts_with("node_"))
				{
					nodes++;
					continue;
				}
				if (render_or_tool(classname))
				{
					dropped[classname]++;
					continue;
				}
				if (classname == "trigger_out_of_bounds")
				{
					out_of_bounds++;
					e.set("classname", "trigger_multiple");
					e.set("targetname", "OutOfBounds");
					kept.push_back(std::move(e));
					continue;
				}
				if (!bo3_meaning(classname) && iw7_spawned.contains(classname))
				{
					kept.push_back(std::move(e));
					continue;
				}
				structs[classname]++;
				e.set("script_type", classname);
				e.set("classname", "script_struct");
				kept.push_back(std::move(e));
			}
			ents = std::move(kept);
			ents.insert(ents.end(), path_nodes.begin(), path_nodes.end());
			ents.insert(ents.end(), script_models.begin(), script_models.end());
			ents.insert(ents.end(), light_entities.begin(), light_entities.end());

			std::string dropped_text, struct_text;
			auto dropped_count = 0u, struct_count = 0u;
			for (const auto& [name, count] : dropped)
			{
				dropped_text += utils::string::va(" %s %u", name.data(), count);
				dropped_count += count;
			}
			for (const auto& [name, count] : structs)
			{
				struct_text += utils::string::va(" %s %u", name.data(), count);
				struct_count += count;
			}
			ZONETOOL_INFO("map entities: %zu kept; %u BO3 path nodes replaced by the %zu of the converted aipaths; %u render / tool "
				"entities left out:%s; %u trigger_out_of_bounds as OutOfBounds trigger_multiple; %u BO3-only entities as script_structs "
				"(BO3 classname in script_type):%s", ents.size(), nodes, path_nodes.size(), dropped_count, dropped_text.data(), out_of_bounds,
				struct_count, struct_text.data());
		}

		std::vector<joined_brush_model> join_bomb_clips(std::vector<entity>& ents)
		{
			const auto brush_model = [](const entity& e) { return std::strtoul(e.get("model")->data() + 1, nullptr, 10); };
			std::vector<joined_brush_model> joined;
			std::unordered_map<std::string, entity> clips;
			std::erase_if(ents, [&](const entity& e)
			{
				const auto* targetname = e.get("targetname");
				if (!targetname || !targetname->starts_with("bombzone_clip_") || !e.is("classname", "script_brushmodel") || !e.get("model"))
				{
					return false;
				}
				const auto [clip, first] = clips.emplace(*targetname, e);
				if (first)
				{
					return false;
				}
				const auto from = origin_of(clip->second);
				const auto to = origin_of(e);
				joined.push_back({ brush_model(clip->second), brush_model(e), { to[0] - from[0], to[1] - from[1], to[2] - from[2] } });
				return true;
			});
			return joined;
		}

		void convert_game_modes(std::vector<entity>& ents, const std::vector<zonetool::iw7::TriggerModel>& triggers,
			const std::vector<zonetool::iw7::TriggerHull>& hulls)
		{
			std::unordered_map<std::string, std::size_t> by_targetname;
			std::vector<std::size_t> zone_triggers;
			std::vector<entity> uplink_spawns;
			auto spawns = 0u, demolition_sites = 0u, flags = 0u, zones = 0u;
			for (auto i = 0u; i < ents.size(); i++)
			{
				auto& e = ents[i];
				rename_modes(e);
				if (auto spawn = e; rename(spawn, "classname", iw7_uplink_spawns))
				{
					uplink_spawns.push_back(std::move(spawn));
				}
				spawns += rename(e, "classname", iw7_spawn_classes);
				rename(e, "targetname", iw7_demolition_names);
				if (e.is("targetname", "dd_bombzone"))
				{
					demolition_sites++;
					if (e.is("script_label", "_overtime"))
					{
						e.set("script_label", "_c");
					}
				}
				else if (e.is("targetname", "koth_zone_trigger"))
				{
					zone_triggers.push_back(i);
				}
				if (const auto* targetname = e.get("targetname"))
				{
					by_targetname.emplace(*targetname, i);
				}
			}

			for (auto& e : ents)
			{
				const auto* team = e.get("script_team");
				const auto target = e.get("target") ? by_targetname.find(*e.get("target")) : by_targetname.end();
				if (e.is("targetname", "ctf_flag_pickup_trig") && team)
				{
					e.set("targetname", "ctf_trig_" + *team);
				}
				else if (e.is("targetname", "ctf_flag_zone_trig") && team)
				{
					const auto extent = trigger_extent(e, triggers, hulls);
					e.set("targetname", "ctf_zone_" + *team);
					e.set("classname", "trigger_radius");
					e.set("radius", radius_of(extent));
					e.set("height", utils::string::va("%g", extent.maxs[2]));
					e.erase("model");
					e.erase(physics_asset_key);
					flags++;
				}
				else if (e.is("targetname", "flag_primary") && e.is("classname", "script_model") && target != by_targetname.end())
				{
					auto& trigger = ents[target->second];
					trigger.set("targetname", "flag_primary");
					trigger.set("target", target->first);
					trigger.set("script_label", e.get("script_label") ? *e.get("script_label") : "");
					if (!trigger.get("radius"))
					{
						trigger.set("radius", radius_of(trigger_extent(trigger, triggers, hulls)));
					}
					e.set("classname", "script_origin");
					e.set("targetname", target->first);
					e.erase("target");
					e.erase("model");
					flags++;
				}
				else if (e.is("targetname", "koth_zone_center") && e.is("classname", "script_origin") && e.get("script_index"))
				{
					const auto trigger = std::ranges::find_if(zone_triggers, [&](const std::size_t i)
					{
						return holds(ents[i], trigger_extent(ents[i], triggers, hulls), e);
					});
					if (trigger == zone_triggers.end())
					{
						ZONETOOL_WARNING("map entities: no trigger holds hardpoint zone %s", e.get("script_index")->data());
						continue;
					}
					ents[*trigger].set("targetname", "hardpoint_zone");
					ents[*trigger].set("script_label", *e.get("script_index"));
					zones++;
				}
				else if (e.is("targetname", "ball_goal_allies") || e.is("targetname", "ball_goal_axis"))
				{
					e.set("classname", "script_struct");
				}
			}
			ents.insert(ents.end(), uplink_spawns.begin(), uplink_spawns.end());
			ZONETOOL_INFO("map entities: %u flags, %u hardpoint zones, %u demolition sites and %u spawn points have the names of the IW7 "
				"game modes, %zu capture the flag spawn points copied for uplink", flags, zones, demolition_sites, spawns, uplink_spawns.size());
		}
	}
}
