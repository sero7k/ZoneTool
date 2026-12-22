#include <std_include.hpp>

#include "../include.hpp"
#include "mapents.hpp"
#include "clipmap.hpp"
#include "xmodel.hpp"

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

		std::optional<std::string> find_game_mode_model(const entity& entity) // TODO: stock BO3 models by role when the T9 model is not loaded (mp_nuketown_x, mp_biodome, mp_sector, mp_spire)
		{
			if (find_value(entity, "classname") != "script_model" || find_value(entity, "script_gameobjectname").empty())
			{
				return {};
			}

			const auto source_model = std::string(find_value(entity, "model"));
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

		bool matches_rule(const entity& source, const spawn_rule& rule)
		{
			const auto is_start = find_value(source, "useAsStartSpawn") == "1";
			if (find_value(source, rule.key) != "1" || is_start != (rule.mode != nullptr) || (rule.group && find_value(source, "group_index") != rule.group))
			{
				return false;
			}

			const auto modes = utils::string::split(std::string(find_value(source, "script_gameobjectname")), ' ');
			return !is_start || !*rule.mode || std::ranges::find(modes, rule.mode) != modes.end();
		}

		std::vector<entity> make_spawns(const std::vector<entity>& entities, const clipmap::ground_query* ground, const std::string& map_name)
		{
			std::vector<entity> spawns;
			auto raised = 0u;
			for (const auto& rule : get_spawn_rules())
			{
				const auto count = spawns.size();
				for (const auto& entity : entities)
				{
					if (find_value(entity, "classname") != "mp_spawn_point" || !matches_rule(entity, rule))
					{
						continue;
					}

					for (const auto* classname : rule.classnames)
					{
						spawns.emplace_back(make_spawn(entity, classname, ground, raised));
					}
				}

				if (spawns.size() == count)
				{
					ZONETOOL_WARNING("mapents \"%s\": no T9 spawn point for \"%s\"", map_name.data(), rule.classnames.front());
				}
			}

			if (raised)
			{
				ZONETOOL_INFO("mapents \"%s\": %u spawn points raised out of the collision", map_name.data(), raised);
			}

			return spawns;
		}

		entity make_trigger_keys(const entity& source) // key set and spawnflags of stock BO3 triggers (mp_nuketown_x, mp_biodome, mp_sector, mp_spire)
		{
			entity keys;
			for (const auto& [key, value] : source)
			{
				if (key == "classname" || key == "origin" || key == "targetname" || key == "target" || key == "cursorhint" || key == "dmg" || key == "_color"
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

		std::vector<trigger> convert_triggers(const TriggerList* asset, const std::vector<entity>& entities, const std::string& map_name)
		{
			std::vector<trigger> triggers;
			std::map<std::string, unsigned int> skipped;
			for (auto i = 0ull; asset && asset->groups && i < asset->groupCount && i < asset->modelCount; i++)
			{
				const auto source = read_entity(asset->groups[i]);
				const auto classname = find_value(source, "classname");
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
			for (const auto key : {"angles", "_color"})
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

		std::string make_entity_string(const std::vector<entity>& entities, const std::vector<trigger>& triggers, const clipmap::ground_query* ground,
			const std::vector<glasses::pane>& panes, const std::vector<brush_entity>& brush_entities, const std::vector<fx::placed_effect>& effects,
			const std::vector<navmesh::jump>& jumps, const std::string& map_name)
		{
			std::string world_text;
			std::string text;
			std::map<std::string, unsigned int> skipped;
			auto destructibles = 0u;
			auto glass_count = 0u;
			auto brush_count = 0u;
			auto game_mode_models = 0u;
			for (auto index = 0ull; index < entities.size(); index++)
			{
				const auto& entity = entities[index];
				const auto classname = find_value(entity, "classname");
				const auto brush = std::ranges::find(brush_entities, index, &brush_entity::group);
				if (brush != brush_entities.end())
				{
					auto converted = entity;
					set_value(converted, "model", std::format("*{}", brush->brush_model));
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
					if (model->starts_with("p7_"))
					{
						ZONETOOL_WARNING("mapents \"%s\": \"%s\" uses the stock BO3 model \"%s\", its T9 model \"%s\" is not loaded", map_name.data(),
							std::string(find_value(entity, "targetname")).data(), model->data(), std::string(find_value(entity, "model")).data());
					}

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

			text += navmesh::make_entity_text(jumps);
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

	std::set<std::string> find_script_sounds(const EntityList* entities)
	{
		std::set<std::string> sounds;
		for (const auto& entity : read_entities(entities))
		{
			if (const auto sound = find_value(entity, "script_sound"); !sound.empty())
			{
				sounds.emplace(sound);
			}
		}

		return sounds;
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
			vehicles.emplace_back(std::string(find_value(entity, "gdtasset")), std::string(find_value(entity, "preset")), std::string(find_value(entity, "locale_slot_name")),
				parse_origin(find_value(entity, "origin")), find_value(entity, "angles").empty() ? std::array<float, 3>{} : parse_origin(find_value(entity, "angles")),
				scale.empty() ? 1.0f : std::stof(scale));
		}

		return vehicles;
	}

	std::vector<placed_brush> find_static_brushes(const EntityList* entities) // game mode brushes are left out
	{
		std::vector<placed_brush> brushes;
		for (auto i = 0ull; entities && entities->groups && i < entities->groupCount; i++)
		{
			const auto& group = entities->groups[i];
			const auto entity = read_entity(group);
			if (find_value(entity, "classname") != "script_brushmodel" || group.clipModel <= 0 || !find_value(entity, "script_gameobjectname").empty())
			{
				continue;
			}

			brushes.emplace_back(static_cast<std::uint32_t>(group.clipModel), find_value(entity, "origin").empty() ? std::array<float, 3>{} : parse_origin(find_value(entity, "origin")),
				find_value(entity, "angles").empty() ? std::array<float, 3>{} : parse_origin(find_value(entity, "angles")));
		}

		return brushes;
	}

	std::vector<placed_scene> find_scenes(const EntityList* entities)
	{
		std::vector<placed_scene> scenes;
		for (const auto& entity : read_entities(entities))
		{
			if (find_value(entity, "classname") != "scriptbundle_scene" || find_value(entity, "origin").empty())
			{
				continue;
			}

			const auto scale = std::string(find_value(entity, "modelscale"));
			scenes.emplace_back(std::string(find_value(entity, "scriptbundlename")), parse_origin(find_value(entity, "origin")),
				find_value(entity, "angles").empty() ? std::array<float, 3>{} : parse_origin(find_value(entity, "angles")), scale.empty() ? 1.0f : std::stof(scale));
		}

		return scenes;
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
			anchors.emplace_back(target.substr(0, split), std::atoi(target.data() + split + 5), parse_origin(find_value(entity, "origin")), width.empty() ? 1.0f : std::stof(width),
				length_scale.empty() ? 1.0f : std::stof(length_scale));
		}

		const auto get_distance = [](const rope_anchor& a, const rope_anchor& b)
		{
			return std::hypot(a.origin[0] - b.origin[0], a.origin[1] - b.origin[1], a.origin[2] - b.origin[2]);
		};

		std::vector<placed_cable> cables;
		const auto add_cable = [&](const rope_anchor& a, const rope_anchor& b)
		{
			cables.emplace_back(a.origin, b.origin, a.width, std::max(a.length_scale, b.length_scale));
		};

		std::ranges::sort(anchors, {}, [](const rope_anchor& anchor) { return std::pair(anchor.number, anchor.prefab); });
		std::vector<rope_anchor> open;
		for (auto i = 0u; i < anchors.size(); i++)
		{
			if (i + 1 < anchors.size() && anchors[i].number == anchors[i + 1].number)
			{
				add_cable(anchors[i], anchors[i + 1]);
				i++;
				continue;
			}

			open.push_back(anchors[i]);
		}

		const auto max_crossarm = 200.0f;
		const auto max_span = 2200.0f;
		std::ranges::stable_sort(open, {}, &rope_anchor::prefab);
		for (auto i = 0u; i + 3 < open.size(); i++)
		{
			const auto& a = open[i];
			const auto& b = open[i + 1];
			const auto& c = open[i + 2];
			const auto& d = open[i + 3];
			if (a.prefab != d.prefab || get_distance(a, b) > max_crossarm || get_distance(c, d) > max_crossarm || get_distance(a, c) > max_span)
			{
				continue;
			}

			const auto is_crossed = get_distance(a, d) + get_distance(b, c) < get_distance(a, c) + get_distance(b, d);
			add_cable(a, is_crossed ? d : c);
			add_cable(b, is_crossed ? c : d);
			i++;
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
			if (find_value(read_entity(group), "classname") != "script_brushmodel")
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
		const std::vector<brush_entity>& brush_entities, const std::vector<fx::placed_effect>& effects, const std::vector<navmesh::jump>& jumps, const std::string& map_name)
	{
		utils::memory::allocator allocator;

		const auto world_name = std::format("maps/mp/{}.d3dbsp", map_name); // sub_1422A27C0
		auto source_entities = read_entities(entities);
		order_minimap_corners(source_entities, map_name); // corner order read by _airsupport.gsc
		const auto converted_triggers = convert_triggers(triggers, source_entities, map_name);
		auto entity_string = make_entity_string(source_entities, converted_triggers, ground, panes, brush_entities, effects, jumps, map_name);

		auto* converted = allocator.allocate<target::MapEnts>();
		converted->name = allocator.duplicate_string(world_name);
		converted->entityString = entity_string.data();
		converted->numEntityChars = static_cast<std::int32_t>(entity_string.size() + 1);
		fill_triggers(converted_triggers, converted->trigger, allocator);

		write_asset(target::ASSET_TYPE_MAP_ENTS, converted, world_name);
	}
}
