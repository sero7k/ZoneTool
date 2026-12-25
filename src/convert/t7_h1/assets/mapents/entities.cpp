#include <std_include.hpp>
#include "entities.hpp"
#include "destructibles.hpp"
#include "game_modes.hpp"
#include "../aipaths.hpp"
#include "../clipmap.hpp"
#include "../clipmap/dynents.hpp"
#include "../siege_props.hpp"
#include "../xanim.hpp"
#include "../xmodel.hpp"
#include "../scripts/map_events.hpp"
#include "../scripts/minimap.hpp"

#include <t7_iw7/map_common.hpp>
#include <t7_iw7/assets/xanim.hpp>

#include <utils/string.hpp>

#include <xsk/gsc/engine/h1.hpp>

namespace zonetool::t7::converter::h1::mapents
{
	namespace
	{
		const std::unordered_set<std::string> spawned_classes // 0x1408559A0, 0x140855A90
		{
			"info_notnull",
			"info_player_start",
			"misc_mg42",
			"misc_turret",
			"mp_global_intermission",
			"script_brushmodel",
			"script_model",
			"script_origin",
			"trigger_damage",
			"trigger_disk",
			"trigger_hurt",
			"trigger_multiple",
			"trigger_once",
			"trigger_radius",
			"trigger_use",
			"trigger_use_touch",
		};

		const std::unordered_set<std::string> dropped_classes // drawn, baked or read by other parts
		{
			"build_light",
			"export_volume",
			"fx",
			"glass",
			"heli_height_lock",
			"klf",
			"light",
			"light_omni",
			"light_spot",
			"nav_volume",
			"nav_volume_passable",
			"pbg_box",
			"reflection_probe",
			"umbra_volume",
			"wave_water",
		};

		bool is_compiler_class(const std::string& name) // not in the BO3 exe
		{
			return name.starts_with("sun_shadow_") || name == "shadow_influencer" || name == "vcolor_box";
		}

		const std::unordered_set<std::string> editor_keys{"_color", "guid"};

		xsk::gsc::h1::context& tokens()
		{
			static auto context = []
			{
				auto result = std::make_unique<xsk::gsc::h1::context>(xsk::gsc::instance::server);
				result->init(xsk::gsc::build::prod, {});
				return result;
			}();
			return *context;
		}

		bool is_brush(const std::string* model)
		{
			return model && (model->starts_with('*') || model->starts_with('?'));
		}

		bool is_client_sound_trigger(const entity& ent)
		{
			const auto* name = ent.get("targetname");
			return name && (*name == "ambient_package" || *name == "audio_material_trigger");
		}

		std::vector<entity> make_scene_models(const entity& scene)
		{
			std::vector<entity> models;
			for (const auto& spawn : iw7::map::auto_run_scene(scene))
			{
				const auto model = xmodel::use(spawn.model);
				const auto anim = xanim::use(spawn.anim, true);
				if (model.empty() || anim.empty())
				{
					ZONETOOL_WARNING("mapents: scene model \"%s\" with \"%s\" is left out, its %s did not convert", spawn.model ? spawn.model->name : "",
						spawn.anim ? spawn.anim->name : "", model.empty() ? "model" : "animation");
					continue;
				}

				auto& result = models.emplace_back();
				result.set("classname", "script_model");
				result.set("model", model);
				result.set("targetname", iw7::xanim::has_root_motion(spawn.anim) ? moving_scene_name : scene_name);
				result.set("script_noteworthy", anim);
				result.set("origin", scene.get("origin") ? *scene.get("origin") : "0 0 0");
				result.set("angles", scene.get("angles") ? *scene.get("angles") : "0 0 0");
				if (spawn.delay_min > 0.0f)
				{
					result.set("script_delay_min", std::format("{:g}", spawn.delay_min));
				}

				if (spawn.delay_max > spawn.delay_min)
				{
					result.set("script_delay_max", std::format("{:g}", spawn.delay_max));
				}
			}

			return models;
		}

		std::vector<entity> make_waiting_scene_models(const entity& scene, const map_source& source) // the scripts of BO3 start them later
		{
			std::vector<entity> models;
			const auto* bundle = scene.get("scriptbundlename");
			if (!bundle || !scene.is("auto-run", "init") || !iw7::map::auto_run_scene(scene).empty())
			{
				return models;
			}

			for (const auto& spawn : iw7::map::resolve_scriptbundle_scene(*bundle))
			{
				if (const auto model = xmodel::use(spawn.model); !model.empty())
				{
					if (scene.get("targetname") || scripts::map_events::starts_scenes(source))
					{
						ZONETOOL_WARNING("mapents: scene \"%s\" waits for a script of BO3, its model stays still", bundle->data());
					}
					else
					{
						ZONETOOL_INFO("mapents: scene \"%s\" stands still, no script of BO3 starts it", bundle->data());
					}

					auto& result = models.emplace_back();
					result.set("classname", "script_model");
					result.set("model", model);
					result.set("origin", scene.get("origin") ? *scene.get("origin") : "0 0 0");
					result.set("angles", scene.get("angles") ? *scene.get("angles") : "0 0 0");
				}
			}

			return models;
		}

		bool convert_model(entity& ent, std::vector<entity>& output)
		{
			if (!ent.is("classname", "script_model") || is_brush(ent.get("model")))
			{
				return true;
			}

			const auto* object = destructibles::find(ent);
			const auto* model_name = ent.get("model");
			const auto name = xmodel::use(object ? object->model : model_name ? iw7::find_asset<XModel>(ASSET_TYPE_XMODEL, model_name->data()) : nullptr);
			if (name.empty())
			{
				ZONETOOL_WARNING("mapents: script_model \"%s\" is left out, its model is not loaded", model_name ? model_name->data() : "");
				return false;
			}

			if (object)
			{
				std::ranges::move(destructibles::make_parts(*object, ent), std::back_inserter(output));
				ent.set("targetname", destructibles::target_name);
			}

			ent.set("model", name);
			return true;
		}

		bool convert_class(entity& ent, const std::map<unsigned int, unsigned int>& volumes, std::map<std::string, unsigned int>& unknown)
		{
			const auto* found = ent.get("classname");
			const auto name = found ? *found : "";
			if (name == "trigger_out_of_bounds")
			{
				ent.set("classname", "trigger_multiple");
				ent.set("targetname", out_of_bounds_name);
				return true;
			}

			if (name == "info_volume" || name == "undertow_volume")
			{
				const auto* model = ent.get("model");
				const auto volume = model && model->starts_with('*') ? volumes.find(std::strtoul(model->data() + 1, nullptr, 10)) : volumes.end();
				if (volume == volumes.end())
				{
					return false;
				}

				ent.set("classname", "trigger_multiple");
				ent.set("model", std::format("?{}", volume->second));
				if (name == "undertow_volume")
				{
					const auto* force = ent.get("force");
					if (!force)
					{
						ZONETOOL_WARNING("mapents: an undertow_volume without a force is left out");
						return false;
					}

					ent.set("script_parameters", std::string(*force));
					ent.set("targetname", undertow_name);
				}

				return true;
			}

			if (name == "worldspawn")
			{
				const auto* yaw = ent.get("northyaw");
				if (yaw && scripts::minimap::quarter_turns(*yaw))
				{
					ent.set("northyaw", "0");
				}

				return true;
			}

			if (name == "script_struct")
			{
				return ent.get("targetname") || ent.get("script_noteworthy") || ent.get("script_linkname");
			}

			if (spawned_classes.contains(name))
			{
				return !is_client_sound_trigger(ent);
			}

			const auto is_dropped = dropped_classes.contains(name) || name.starts_with("mp_") || name.starts_with("node_") || name.starts_with("volume_")
				|| name.starts_with("actor_") || name == "scriptbundle_scene";
			if (is_dropped)
			{
				return false;
			}

			unknown[name] += !ent.is("targetname", "ball_start") && !is_compiler_class(name); // game_modes
			if (!ent.get("targetname"))
			{
				return false;
			}

			ent.set("classname", "script_struct");
			return true;
		}

		std::string constraint_types(const clipMap_t* clip_map, const DynEntityDef& def)
		{
			std::string types;
			for (const auto index : def.physConstraints)
			{
				const auto known = index >= 0 && index < clip_map->num_constraints;
				types += known ? std::format("{} ", static_cast<int>(clip_map->constraints[index].type)) : "";
			}

			return types.empty() ? "none" : types;
		}

		void append_dynents(const clipMap_t* clip_map, std::vector<entity>& output)
		{
			auto placed = 0u;
			auto breakable = 0u;
			auto missing = 0u;
			auto rattling = 0u;
			auto free_slots = 0u; // BO3 fills them while it runs (0x14146FB30)
			for (auto list = 0; clip_map && list < 2; list++)
			{
				for (const auto& def : std::span(clip_map->dynEntDefList[list], clip_map->dynEntCount[list]))
				{
					if (clipmap::is_native_dynent(def))
					{
						continue;
					}

					if (!def.xModel && !def.brushModel)
					{
						(def.rattleFx || def.rattleSound ? rattling : free_slots)++;
						continue;
					}

					const auto model = xmodel::use(def.xModel);
					if (model.empty())
					{
						missing++;
						continue;
					}

					const auto& q = def.pose.quat;
					const float axis[3][3]
					{
						{1.0f - 2.0f * (q[1] * q[1] + q[2] * q[2]), 2.0f * (q[0] * q[1] + q[2] * q[3]), 2.0f * (q[0] * q[2] - q[1] * q[3])},
						{2.0f * (q[0] * q[1] - q[2] * q[3]), 1.0f - 2.0f * (q[0] * q[0] + q[2] * q[2]), 2.0f * (q[1] * q[2] + q[0] * q[3])},
						{2.0f * (q[0] * q[2] + q[1] * q[3]), 2.0f * (q[1] * q[2] - q[0] * q[3]), 1.0f - 2.0f * (q[0] * q[0] + q[1] * q[1])},
					};
					float angles[3]{};
					AxisToAngles(axis, angles);

					auto& ent = output.emplace_back();
					ent.set("classname", "script_model");
					ent.set("model", model);
					ent.set("origin", write_vector(def.pose.origin));
					ent.set("angles", write_vector(angles));
					ZONETOOL_INFO("mapents: dynent \"%s\" at %s has no physics: constraint types %s", def.xModel->name, write_vector(def.pose.origin).data(),
						constraint_types(clip_map, def).data());
					placed++;
					breakable += def.destroyFx || def.destroyedxModel ? 1 : 0;
				}
			}

			if (missing)
			{
				ZONETOOL_WARNING("mapents: %u dynents are missing, they are brushes or their model did not convert", missing);
			}

			if (rattling)
			{
				ZONETOOL_WARNING("mapents: %u effects of things that rattle near explosions are left out", rattling);
			}

			if (free_slots)
			{
				ZONETOOL_INFO("mapents: %u dynents are free slots of BO3", free_slots);
			}

			if (placed)
			{
				ZONETOOL_WARNING("mapents: %u dynents become script_model without physics, %u of them break in BO3", placed, breakable);
			}
		}

		void append_script_models(const map_source& source, std::vector<entity>& output)
		{
			for (const auto& placed : scripts::map_events::get(source).models)
			{
				const auto model = xmodel::use(iw7::find_asset<XModel>(ASSET_TYPE_XMODEL, placed.name.data()));
				if (model.empty())
				{
					ZONETOOL_WARNING("mapents: model \"%s\" of the BO3 map script is left out, it is not loaded", placed.name.data());
					continue;
				}

				auto& ent = output.emplace_back();
				ent.set("classname", "script_model");
				ent.set("model", model);
				ent.set("origin", write_vector(placed.origin.data()));
				ent.set("angles", write_vector(placed.angles.data()));
			}
		}

		void append_siege_props(const map_source& source, std::vector<entity>& output)
		{
			for (const auto& [inst, prop] : siege_props::find(source))
			{
				float angles[3]{};
				AxisToAngles(inst->placement.axis, angles);
				auto& ent = output.emplace_back();
				ent.set("classname", "script_model");
				ent.set("model", xmodel::use(&prop->model, prop->scale));
				ent.set("targetname", scene_name);
				ent.set("script_noteworthy", prop->anim);
				ent.set("origin", write_vector(inst->placement.origin));
				ent.set("angles", write_vector(angles));
			}
		}

		void convert_keys(entity& ent, std::map<std::string, unsigned int>& dropped)
		{
			const auto rotation_time = std::ranges::find(ent.keys, "script_float", &iw7::map_entities::key_value::key);
			if (rotation_time != ent.keys.end() && ent.is("targetname", "rotating_object"))
			{
				rotation_time->key = "script_duration"; // script_float has no token
			}

			std::erase_if(ent.keys, [&](const iw7::map_entities::key_value& pair)
			{
				const auto unused = editor_keys.contains(pair.key) || !tokens().token_id(utils::string::to_lower(pair.key));
				dropped[pair.key] += unused;
				return unused;
			});
		}
	}

	std::array<float, 3> read_vector(const std::string* text)
	{
		std::array<float, 3> value{};
		if (text)
		{
			std::sscanf(text->data(), "%f %f %f", &value[0], &value[1], &value[2]);
		}

		return value;
	}

	std::string write_vector(const float* values)
	{
		return std::format("{:g} {:g} {:g}", values[0], values[1], values[2]);
	}

	std::vector<entity> convert_entities(const map_source& source, const target::MapTriggers& triggers)
	{
		auto entities = read_source(source);
		iw7::map_entities::join_bomb_clips(entities);
		const auto volumes = clipmap::volume_triggers(source);

		std::vector<entity> result;
		std::vector<entity> added;
		std::map<std::string, unsigned int> unknown;
		for (auto& ent : entities)
		{
			if (ent.is("classname", "scriptbundle_scene"))
			{
				std::ranges::move(make_scene_models(ent), std::back_inserter(added));
				std::ranges::move(make_waiting_scene_models(ent, source), std::back_inserter(added));
			}
			else if (convert_class(ent, volumes, unknown) && convert_model(ent, added))
			{
				result.push_back(std::move(ent));
			}
		}

		if (const auto water = clipmap::water_trigger(source))
		{
			added.push_back({{{"classname", "trigger_multiple"}, {"targetname", water_name}, {"model", std::format("?{}", *water)}, {"origin", "0 0 0"}}});
		}

		for (const auto& [name, count] : unknown)
		{
			if (!count)
			{
				continue;
			}

			ZONETOOL_WARNING("mapents: %u entities of class \"%s\", no part of the converter knows it", count, name.data());
		}

		append_dynents(source.clip_map, added);
		append_script_models(source, added);
		append_siege_props(source, added);
		std::ranges::move(added, std::back_inserter(result));
		game_modes::convert(result, triggers);

		std::map<std::string, unsigned int> dropped;
		for (auto& ent : result)
		{
			convert_keys(ent, dropped);
		}

		for (const auto& origin : aipaths::node_origins())
		{
			result.push_back({{{"classname", "node_pathnode"}, {"origin", write_vector(origin.data())}, {"angles", "0 0 0"}}});
		}

		std::string keys;
		for (const auto& [key, count] : dropped)
		{
			keys += count ? std::format(" {} {}", key, count) : "";
		}

		ZONETOOL_INFO("mapents: %zu entities of %zu, %zu path nodes, keys without a use in H1:%s", result.size(), entities.size(),
			aipaths::node_origins().size(), keys.data());
		return result;
	}

	std::vector<target::SpawnPointEntityRecord> convert_spawns(const map_source& source)
	{
		static constexpr mode_spawns modes[]
		{
			{"mp_dm_spawn", nullptr, nullptr},
			{"mp_dom_spawn", "mp_dom_spawn_allies_start", "mp_dom_spawn_axis_start"},
			{"mp_hp_spawn", "mp_hp_spawn_allies_start", "mp_hp_spawn_axis_start"},
			{"mp_ctf_spawn", "mp_ctf_spawn_allies_start", "mp_ctf_spawn_axis_start"},
			{"mp_ball_spawn", "mp_ball_spawn_allies_start", "mp_ball_spawn_axis_start"},
			{"mp_dd_spawn", "mp_dd_spawn_attacker_start", "mp_dd_spawn_defender_start"},
			{nullptr, "mp_sd_spawn_attacker", "mp_sd_spawn_defender"},
		};

		std::vector<std::pair<std::string, entity>> spawns;
		for (const auto& ent : read_source(source))
		{
			const auto* name = ent.get("classname");
			for (const auto& spawn_class : name && ent.get("origin") ? game_modes::spawn_classes(*name) : std::vector<std::string>{})
			{
				spawns.emplace_back(spawn_class, ent);
			}
		}

		const auto deathmatch = spawns;
		for (const auto& mode : modes)
		{
			const auto copy = [&](const std::string& from, const char* to)
			{
				if (!to || std::ranges::contains(spawns, to, &std::pair<std::string, entity>::first))
				{
					return;
				}

				auto count = 0u;
				for (const auto& [name, ent] : deathmatch)
				{
					if (name == from)
					{
						spawns.emplace_back(to, ent);
						count++;
					}
				}

				ZONETOOL_INFO("mapents: BO3 has no \"%s\", %u copies of \"%s\"", to, count, from.data());
			};

			copy("mp_tdm_spawn", mode.spawn);
			copy("mp_tdm_spawn_allies_start", mode.allies_start);
			copy("mp_tdm_spawn_axis_start", mode.axis_start);
		}

		std::vector<target::SpawnPointEntityRecord> records;
		const auto make_string = [](const std::string* text)
		{
			return static_cast<target::scr_string_t>(SL_GetString(text ? text->data() : ""));
		};
		for (const auto& [name, ent] : spawns)
		{
			auto& record = records.emplace_back();
			record.index = static_cast<unsigned short>(records.size() - 1);
			record.name = make_string(&name);
			record.target = make_string(ent.get("target"));
			record.script_noteworthy = make_string(ent.get("script_noteworthy"));
			record.targetname = make_string(nullptr);
			std::ranges::copy(read_vector(ent.get("origin")), record.origin);
			std::ranges::copy(read_vector(ent.get("angles")), record.angles);
		}

		return records;
	}
}
