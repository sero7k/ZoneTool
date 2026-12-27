#include <std_include.hpp>

#include "../include.hpp"
#include "clipmap.hpp"
#include "material.hpp"
#include "reference_map.hpp"

#include <t7/zone/loader.hpp>

#include <utils/flags.hpp>

namespace zonetool::t9::converter::t7::reference_map
{
	namespace
	{
		namespace target = zonetool::t7;

		using mapents::entity;
		using mapents::find_value;
		using mapents::parse_origin;
		using mapents::set_value;

		struct objective
		{
			std::string key;
			clipmap::vec3 origin;
		};

		struct placement
		{
			clipmap::vec3 shift;
			std::size_t matches;
			float error;
		};

		std::string dump_end_camera(const target::loaded_zone& zone)
		{
			const auto name = "ui_cam_endgame_" + zone.name;
			for (const auto& asset : zone.assets)
			{
				if (asset.type == target::ASSET_TYPE_XCAM && target::get_asset_name(asset.type, asset.header) == name)
				{
					write_asset(asset.type, asset.header, name);
					add_run_time_asset(target::BGCACHE_XCAM, name);
					return name;
				}
			}

			ZONETOOL_WARNING("stock BO3 zone \"%s\" has no camera for the end of the match", zone.name.data());
			return {};
		}

		std::vector<entity> parse_entities(const std::string_view text)
		{
			std::vector<entity> entities;
			std::vector<std::string> tokens;
			for (std::size_t i = 0; i < text.size(); i++)
			{
				if (text[i] == '{')
				{
					tokens.clear();
				}
				else if (text[i] == '"')
				{
					const auto end = text.find('"', i + 1);
					if (end == std::string_view::npos)
					{
						break;
					}

					tokens.emplace_back(text.substr(i + 1, end - i - 1));
					i = end;
				}
				else if (text[i] == '}')
				{
					auto& converted = entities.emplace_back();
					for (std::size_t k = 0; k + 1 < tokens.size(); k += 2)
					{
						converted.emplace_back(tokens[k], tokens[k + 1]);
					}
				}
			}

			return entities;
		}

		std::vector<objective> find_objectives(const std::vector<entity>& entities)
		{
			std::vector<objective> objectives;
			for (const auto& entity : entities)
			{
				const auto targetname = find_value(entity, "targetname");
				if ((targetname == "bombzone" || targetname == "bombzone_dem" || targetname == "koth_zone_center" || targetname == "flag_primary")
					&& !find_value(entity, "origin").empty())
				{
					objectives.push_back({std::format("{} {}", targetname, find_value(entity, "script_label")), parse_origin(find_value(entity, "origin"))});
				}
			}

			return objectives;
		}

		std::optional<placement> find_placement(const std::vector<objective>& source, const std::vector<objective>& reference)
		{
			constexpr auto tolerance = 24.0f;
			std::optional<placement> best;
			for (const auto& a : reference)
			{
				for (const auto& b : source)
				{
					if (a.key != b.key)
					{
						continue;
					}

					const clipmap::vec3 shift{b.origin[0] - a.origin[0], b.origin[1] - a.origin[1], b.origin[2] - a.origin[2]};
					placement candidate{shift, 0, 0.0f};
					for (const auto& point : reference)
					{
						auto distance = tolerance;
						for (const auto& other : source)
						{
							if (other.key == point.key)
							{
								distance = std::min(distance, std::hypot(other.origin[0] - point.origin[0] - shift[0], other.origin[1] - point.origin[1] - shift[1]));
							}
						}

						candidate.matches += distance < tolerance;
						candidate.error += distance < tolerance ? distance : 0.0f;
					}

					if (!best || candidate.matches > best->matches || (candidate.matches == best->matches && candidate.error < best->error))
					{
						best = candidate;
					}
				}
			}

			return best && best->matches >= 4 && best->matches * 2 > reference.size() ? best : std::nullopt;
		}

		bool is_wanted(const entity& entity)
		{
			const auto name = find_value(entity, "targetname");
			const auto mode = find_value(entity, "script_gameobjectname");
			return mode == "escort" || mode == "ball" || find_value(entity, "classname").starts_with("mp_escort_spawn_")
				|| name == "endgame_top_players_struct" || name.starts_with("TopPlayer");
		}

		std::optional<float> find_floor(const clipmap::ground_query& ground, const clipmap::vec3& origin, const float radius)
		{
			std::optional<float> floor;
			for (const auto dx : {-radius, 0.0f, radius})
			{
				for (const auto dy : {-radius, 0.0f, radius})
				{
					if (const auto height = ground.find_surface_above(origin[0] + dx, origin[1] + dy, origin[2] - 64.0f, 96.0f))
					{
						floor = std::max(floor.value_or(-FLT_MAX), *height);
					}
				}
			}

			return floor;
		}

		bool has_room(const clipmap::ground_query& ground, const clipmap::vec3& origin)
		{
			for (const auto height : {24.0f, 60.0f})
			{
				const auto z = origin[2] + height;
				if (ground.is_blocked({origin[0] - 15.0f, origin[1] - 15.0f, z}, {origin[0] + 15.0f, origin[1] + 15.0f, z})
					|| ground.is_blocked({origin[0] - 15.0f, origin[1] + 15.0f, z}, {origin[0] + 15.0f, origin[1] - 15.0f, z}))
				{
					return false;
				}
			}

			return !ground.is_blocked({origin[0], origin[1], origin[2] + 8.0f}, {origin[0], origin[1], origin[2] + 70.0f});
		}

		std::optional<mapents::trigger> read_trigger(const target::MapEnts* map, const entity& source)
		{
			const auto model = find_value(source, "model");
			const auto index = model.starts_with('?') ? std::strtoul(std::string(model.substr(1)).data(), nullptr, 10) : ULONG_MAX;
			if (!map->trigger.models || index >= map->trigger.count)
			{
				return {};
			}

			mapents::trigger converted{source};
			std::erase_if(converted.keys, [](const auto& key) { return key.first == "model"; });
			const auto& trigger = map->trigger.models[index];
			for (auto i = 0u; i < trigger.hullCount; i++)
			{
				auto hull = map->trigger.hulls[trigger.firstHull + i];
				const auto first_slab = hull.firstSlab;
				hull.firstSlab = static_cast<target::ushort>(converted.slabs.size());
				converted.slabs.insert(converted.slabs.end(), map->trigger.slabs + first_slab, map->trigger.slabs + first_slab + hull.slabCount);
				converted.hulls.push_back(hull);
			}

			return converted.hulls.empty() ? std::nullopt : std::optional(std::move(converted));
		}

		std::vector<navmesh::climb> find_robot_climbs(const std::vector<entity>& entities, const std::vector<navmesh::path_node>& path, const clipmap::vec3& shift)
		{
			constexpr auto max_distance = 64.0f;
			const auto is_beside = [&](const clipmap::vec3& point, const navmesh::path_node& node, const navmesh::path_node& next)
			{
				const auto x = next.origin[0] - node.origin[0];
				const auto y = next.origin[1] - node.origin[1];
				const auto along = std::clamp(((point[0] - node.origin[0]) * x + (point[1] - node.origin[1]) * y) / std::max(x * x + y * y, 1.0f), 0.0f, 1.0f);
				return std::hypot(point[0] - node.origin[0] - along * x, point[1] - node.origin[1] - along * y) < max_distance;
			};

			std::vector<navmesh::climb> climbs;
			for (const auto& entity : entities)
			{
				if (find_value(entity, "classname") != "node_negotiation_begin")
				{
					continue;
				}

				const auto partner = std::ranges::find_if(entities, [&](const auto& other)
				{
					return find_value(other, "classname") == "node_negotiation_end" && find_value(other, "targetname") == find_value(entity, "target");
				});
				if (partner == entities.end())
				{
					continue;
				}

				navmesh::climb climb{parse_origin(find_value(entity, "origin")), parse_origin(find_value(*partner, "origin"))};
				for (auto axis = 0; axis < 3; axis++)
				{
					climb.begin[axis] += shift[axis];
					climb.end[axis] += shift[axis];
				}

				const auto is_on_path = std::ranges::any_of(path, [&](const navmesh::path_node& node)
				{
					const auto next = std::ranges::find(path, node.target, &navmesh::path_node::targetname);
					return next != path.end() && is_beside(climb.begin, node, *next) && is_beside(climb.end, node, *next);
				});
				if (is_on_path)
				{
					climbs.push_back(climb);
				}
			}

			return climbs;
		}

		converted_map convert(const target::MapEnts* map, const std::vector<entity>& entities, const placement& placement, const clipmap::ground_query& ground,
			const std::string& map_name)
		{
			converted_map converted;
			auto left_out = 0u;
			auto spawn_count = 0u;
			for (auto entity : entities)
			{
				if (!is_wanted(entity) || find_value(entity, "origin").empty())
				{
					continue;
				}

				std::erase_if(entity, [](const auto& key) { return key.first == "guid" || key.first == "invalid_s_m_i_d" || key.first.starts_with("target_") || key.first == "targetOrigin"; });
				auto origin = parse_origin(find_value(entity, "origin"));
				for (auto axis = 0; axis < 3; axis++)
				{
					origin[axis] += placement.shift[axis];
				}

				const auto classname = std::string(find_value(entity, "classname"));
				const auto is_spawn = classname.starts_with("mp_escort_spawn_");
				if (is_spawn || classname == "node_pathnode" || classname == "script_struct")
				{
					const auto floor = find_floor(ground, origin, is_spawn ? 16.0f : 0.0f);
					const auto is_in_object = floor && *floor > origin[2];
					if (floor)
					{
						origin[2] = std::ceil(*floor) + 1.0f;
					}

					if (is_spawn && (!floor || is_in_object || !has_room(ground, origin)))
					{
						left_out++;
						continue;
					}

					if (!floor)
					{
						ZONETOOL_WARNING("reference map \"%s\": no ground under \"%s\" at (%g %g %g)", map_name.data(), std::string(find_value(entity, "targetname")).data(),
							origin[0], origin[1], origin[2]);
					}
				}

				spawn_count += is_spawn;
				set_value(entity, "origin", std::format("{} {} {}", origin[0], origin[1], origin[2]));
				if (classname == "node_pathnode")
				{
					converted.path_nodes.push_back({std::string(find_value(entity, "targetname")), std::string(find_value(entity, "target")), origin,
						parse_origin(find_value(entity, "angles"))[1]});
				}

				if (!find_value(entity, "model").empty())
				{
					if (auto trigger = read_trigger(map, entity))
					{
						converted.triggers.push_back(std::move(*trigger));
					}

					continue;
				}

				converted.entities.push_back(std::move(entity));
			}

			converted.climbs = find_robot_climbs(entities, converted.path_nodes, placement.shift);
			ZONETOOL_INFO("reference map \"%s\": %zu entities, %zu triggers, %zu path nodes, %zu robot climbs, %u Safeguard spawns, %u spawns with no room left out", map_name.data(),
				converted.entities.size(), converted.triggers.size(), converted.path_nodes.size(), converted.climbs.size(), spawn_count, left_out);
			return converted;
		}
	}

	std::string dump_end_camera(const std::string& zone_name)
	{
		const auto path = material::get_bo3_folder() / "zone" / (zone_name + ".ff");
		if (!std::filesystem::exists(path))
		{
			ZONETOOL_WARNING("stock BO3 zone \"%s\" is missing, the match ends without the winners", zone_name.data());
			return {};
		}

		return dump_end_camera(*target::load_zone(path));
	}

	std::optional<converted_map> load(const std::vector<entity>& objectives, const clipmap::ground_query& ground, const std::string& map_name)
	{
		const auto name = utils::flags::get_flag("reference_map");
		if (!name)
		{
			return {};
		}

		const auto path = material::get_bo3_folder() / "zone" / (*name + ".ff");
		if (!std::filesystem::exists(path))
		{
			ZONETOOL_WARNING("reference map \"%s\": the stock BO3 zone is missing", name->data());
			return {};
		}

		const auto zone = target::load_zone(path);
		for (const auto& asset : zone->assets)
		{
			if (asset.type != target::ASSET_TYPE_MAP_ENTS)
			{
				continue;
			}

			const auto* map = static_cast<const target::MapEnts*>(asset.header);
			const auto entities = parse_entities(map->entityString ? map->entityString : "");
			const auto reference = find_objectives(entities);
			const auto found = find_placement(find_objectives(objectives), reference);
			if (!found)
			{
				ZONETOOL_WARNING("reference map \"%s\": its objectives do not fit \"%s\", it is not used", name->data(), map_name.data());
				return {};
			}

			ZONETOOL_INFO("reference map \"%s\": shift (%g %g %g), %zu of %zu objectives fit, mean error %g", name->data(), found->shift[0], found->shift[1], found->shift[2],
				found->matches, reference.size(), found->error / static_cast<float>(found->matches));
			auto converted = convert(map, entities, *found, ground, map_name);
			converted.end_camera = dump_end_camera(*zone);
			return converted;
		}

		return {};
	}
}
