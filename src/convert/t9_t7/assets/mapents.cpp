#include <std_include.hpp>

#include "../include.hpp"
#include "mapents.hpp"
#include "clipmap.hpp"

#include <t9/assets/triggerlist.hpp>

namespace zonetool::t9::converter::t7::mapents
{
	namespace
	{
		namespace target = zonetool::t7;

		using entity = std::vector<std::pair<std::string, std::string>>;

		struct trigger
		{
			entity keys;
			std::vector<target::TriggerHull> hulls;
			std::vector<target::TriggerSlab> slabs;
		};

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

		entity read_entity(const TriggerGroup& group)
		{
			entity result;
			for (auto i = 0u; group.entries && i < group.entryCount; i++)
			{
				const auto& entry = group.entries[i];
				result.emplace_back(entry.key ? entry.key : "", trigger_entry_value(entry));
			}

			return result;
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

		std::array<float, 3> parse_origin(const std::string_view text)
		{
			std::array<float, 3> origin{};
			std::istringstream stream{std::string(text)};
			stream >> origin[0] >> origin[1] >> origin[2];
			return origin;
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

		bool is_kept_entity(const entity& entity)
		{
			const auto classname = find_value(entity, "classname");
			if (classname == "script_model")
			{
				return !find_value(entity, "model").empty() && find_value(entity, "script_gameobjectname").empty();
			}

			return classname == "worldspawn" || classname == "mp_global_intermission" || classname == "script_origin"
				|| classname == "script_struct";
		}

		bool is_destructible_key(const std::pair<std::string, std::string>& key)
		{
			return key.first == "destructibledef" || (key.first == "script" && key.second.starts_with("destructibledef/"))
				|| (key.first == "targetname" && key.second == "destructible");
		}

		std::string make_entity_text(const entity& entity)
		{
			auto text = std::string("{\n");
			for (const auto& [key, value] : entity)
			{
				text += std::format("\"{}\" \"{}\"\n", key, value);
			}

			return text + "}\n";
		}

		std::string place_on_ground(const std::string_view origin_text, const clipmap::ground_query* ground, unsigned int& raised)
		{
			auto origin = parse_origin(origin_text);
			std::optional<float> surface;
			for (const auto dx : {-16.0f, 0.0f, 16.0f})
			{
				for (const auto dy : {-16.0f, 0.0f, 16.0f})
				{
					if (const auto height = ground ? ground->find_surface_above(origin[0] + dx, origin[1] + dy, origin[2], 48.0f) : std::nullopt)
					{
						surface = std::max(surface.value_or(-FLT_MAX), *height);
					}
				}
			}

			if (!surface)
			{
				return std::string(origin_text);
			}

			raised++;
			origin[2] = std::ceil(*surface) + 1.0f; // BO3 tests the player box at the spawn origin
			return std::format("{} {} {}", origin[0], origin[1], origin[2]);
		}

		entity make_spawn(const entity& source, const std::string_view classname, const clipmap::ground_query* ground, unsigned int& raised)
		{
			return {
				{"classname", std::string(classname)},
				{"origin", place_on_ground(find_value(source, "origin"), ground, raised)},
				{"angles", std::string(find_value(source, "angles"))},
			};
		}

		std::vector<entity> make_spawns(const std::vector<entity>& entities, const clipmap::ground_query* ground, const std::string& map_name)
		{
			std::vector<entity> spawns;
			auto raised = 0u;
			for (const auto& entity : entities)
			{
				const auto classname = find_value(entity, "classname");
				if (classname == "mp_tdm_spawn_team1_start" || classname == "mp_tdm_spawn_team2_start")
				{
					spawns.emplace_back(make_spawn(entity, classname == "mp_tdm_spawn_team1_start" ? "mp_tdm_spawn_allies_start" : "mp_tdm_spawn_axis_start", ground, raised));
					continue;
				}

				if (classname != "mp_spawn_point")
				{
					continue;
				}

				if (find_value(entity, "useAsStartSpawn") == "1")
				{
					const auto group = find_value(entity, "group_index");
					spawns.emplace_back(make_spawn(entity, group == "2" ? "mp_tdm_spawn_axis_start" : "mp_tdm_spawn_allies_start", ground, raised));
					spawns.emplace_back(make_spawn(entity, "mp_dm_spawn_start", ground, raised));
				}

				if (find_value(entity, "tdm") == "1")
				{
					spawns.emplace_back(make_spawn(entity, "mp_tdm_spawn", ground, raised));
					spawns.emplace_back(make_spawn(entity, "mp_dm_spawn", ground, raised));
				}
			}

			if (raised)
			{
				ZONETOOL_INFO("mapents \"%s\": %u spawn points raised out of the collision", map_name.data(), raised);
			}

			return spawns;
		}

		std::vector<trigger> convert_triggers(const TriggerList* asset, const std::string& map_name)
		{
			std::vector<trigger> triggers;
			std::map<std::string, unsigned int> skipped;
			for (auto i = 0ull; asset && asset->groups && i < asset->groupCount && i < asset->modelCount; i++)
			{
				const auto source = read_entity(asset->groups[i]);
				const auto classname = find_value(source, "classname");
				if (classname != "trigger_out_of_bounds" && classname != "trigger_hurt")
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
				converted.keys = {{"classname", std::string(classname)}, {"origin", std::string(find_value(source, "origin"))}};
				if (classname == "trigger_hurt")
				{
					converted.keys.emplace_back("dmg", find_value(source, "dmg"));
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

		std::string make_entity_string(const std::vector<entity>& entities, const std::vector<trigger>& triggers, const clipmap::ground_query* ground, const std::string& map_name)
		{
			std::string world_text;
			std::string text;
			std::map<std::string, unsigned int> skipped;
			auto destructibles = 0u;
			for (const auto& entity : entities)
			{
				const auto classname = find_value(entity, "classname");
				if (classname == "worldspawn")
				{
					world_text = make_entity_text(make_worldspawn(entity, map_name));
					continue;
				}

				if (!is_kept_entity(entity))
				{
					if (classname != "mp_spawn_point" && classname != "mp_tdm_spawn_team1_start" && classname != "mp_tdm_spawn_team2_start")
					{
						skipped[std::string(classname)]++;
					}

					continue;
				}

				auto converted = entity;
				destructibles += std::erase_if(converted, is_destructible_key) != 0;
				text += make_entity_text(converted);
			}

			const auto spawns = make_spawns(entities, ground, map_name);
			for (const auto& spawn : spawns)
			{
				text += make_entity_text(spawn);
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

			if (destructibles)
			{
				ZONETOOL_WARNING("mapents \"%s\": %u script models lose their T9 destructible def", map_name.data(), destructibles);
			}

			if (world_text.empty())
			{
				ZONETOOL_WARNING("mapents \"%s\": the T9 entity list has no worldspawn", map_name.data());
				world_text = make_entity_text(make_worldspawn({{"classname", "worldspawn"}}, map_name));
			}

			ZONETOOL_INFO("mapents \"%s\": %zu spawn points, %zu triggers", map_name.data(), spawns.size(), triggers.size());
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

	std::optional<minimap_frame> find_minimap_frame(const EntityList* entities)
	{
		std::vector<std::array<float, 3>> corners;
		auto north_yaw = 90.0f;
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

	void dump(const EntityList* entities, const TriggerList* triggers, const clipmap::ground_query* ground, const std::string& map_name)
	{
		utils::memory::allocator allocator;

		const auto world_name = std::format("maps/mp/{}.d3dbsp", map_name); // sub_1422A27C0
		const auto converted_triggers = convert_triggers(triggers, map_name);
		auto source_entities = read_entities(entities);
		order_minimap_corners(source_entities, map_name); // corner order read by _airsupport.gsc
		auto entity_string = make_entity_string(source_entities, converted_triggers, ground, map_name);

		auto* converted = allocator.allocate<target::MapEnts>();
		converted->name = allocator.duplicate_string(world_name);
		converted->entityString = entity_string.data();
		converted->numEntityChars = static_cast<std::int32_t>(entity_string.size() + 1);
		fill_triggers(converted_triggers, converted->trigger, allocator);

		write_asset(target::ASSET_TYPE_MAP_ENTS, converted, world_name);
	}
}
