#include <std_include.hpp>
#include "effects.hpp"
#include "mapents.hpp"
#include "navmesh.hpp"
#include "placements.hpp"
#include "scriptables.hpp"
#include "sound.hpp"
#include "mapents/game_modes.hpp"
#include "mapents/spawns.hpp"

namespace zonetool::h1::converter::t7::mapents
{
	namespace
	{
		namespace target = zonetool::t7;

		entity make_worldspawn(const std::string& map_name) // keys of stock maps (mp_freerun_01)
		{
			return
			{
				{"classname", "worldspawn"},
				{"gravity", "800"},
				{"northyaw", "0"},
				{"skyboxmodel", "skybox_" + map_name},
				{"lutmaterial", "luts_" + map_name},
				{"sky_intensity_factor0", "1"},
				{"sky_intensity_factor1", "1"},
				{"numSpotShadowSlices", "64"},
				{"numOmniShadowSlices", "24"},
				{"lightingquality", "1024"},
				{"samplescale", "1"},
				{"lodbias", "detail"},
			};
		}

		std::set<std::string> find_helicopter_nodes(const std::vector<entity>& entities)
		{
			std::set<std::string> names;
			for (auto count = std::numeric_limits<std::size_t>::max(); count != names.size();)
			{
				count = names.size();
				for (const auto& node : entities)
				{
					const auto& name = node.get("targetname");
					if (node.is("classname", "script_struct") && (name.starts_with("heli_") || names.contains(name)))
					{
						names.insert(name);
						if (const auto& next = node.get("target"); !next.empty())
						{
							names.insert(next);
						}
					}
				}
			}

			return names;
		}

		const char* get_loss_reason(const entity& source) // null: not known
		{
			const auto& classname = source.get("classname");
			const auto& targetname = source.get("targetname");
			const auto& modes = source.get("script_gameobjectname");
			if (classname.starts_with("node_") || (classname == "script_struct" && targetname.starts_with("pf")))
			{
				return "path nodes, they start the search for the navmesh";
			}

			if (classname.starts_with("weapon_"))
			{
				return "weapons of Old School";
			}

			if (targetname == "delete_on_load" || classname == "info_player_start")
			{
				return "not in a running match of MWR";
			}

			if (source.is("script_noteworthy", "patchclip") || targetname.starts_with("smoke_grenade_sight_clip"))
			{
				return "clips under the map that MWR scripts copy";
			}

			if (modes == "hp" && classname == "script_brushmodel")
			{
				return "painted edges of hardpoint zones, BO3 draws its own";
			}

			if (modes == "sab" || modes == "hq" || targetname == "radiotrigger" || targetname.starts_with("ball_") || (targetname == "exploder" && modes.empty()))
			{
				return "modes that are not converted";
			}

			if (!source.get("script_audio_zones").empty() || (classname == "script_origin" && targetname.starts_with("pf")))
			{
				return "sound zones";
			}

			return nullptr;
		}

		bool is_script_prop(const std::string& targetname) // the other script models always stand in the map
		{
			return targetname == "exploder" || targetname == "oldschool_pickup" || targetname == "delete_on_load" || targetname.starts_with("pf");
		}

		std::optional<entity> convert_entity(const entity& source, const std::set<std::string>& helicopter_nodes)
		{
			const auto& classname = source.get("classname");
			const auto& targetname = source.get("targetname");
			if (classname == "mp_global_intermission" || targetname == "minimap_corner")
			{
				return game_modes::copy_keys(source, {"classname", "targetname", "origin", "angles"});
			}

			if (classname == "trigger_hurt")
			{
				return game_modes::convert_trigger(source);
			}

			if (targetname == "out_of_bounds" || targetname == "out_of_bounds_at_rest") // returns bombs and flags (istouchingbadtrigger)
			{
				auto trigger = game_modes::convert_trigger(source);
				trigger.set("targetname", "minefield"); // should_be_reset in gameobjects_shared.gsc
				return trigger;
			}

			if (classname == "script_struct" && helicopter_nodes.contains(targetname))
			{
				auto node = game_modes::copy_keys(source, {"targetname", "target", "origin", "angles", "script_airspeed", "script_accel", "script_delay", "script_noteworthy"});
				node.set("classname", "script_origin"); // _helicopter.gsc reads entities
				return node;
			}

			if (classname == "script_model" && source.get("script_gameobjectname").empty() && !is_script_prop(targetname))
			{
				return game_modes::convert_model(source);
			}

			return {};
		}

		void order_minimap_corners(std::vector<entity>& entities) // _airsupport.gsc reads the low corner first
		{
			std::vector<entity*> corners;
			for (auto& candidate : entities)
			{
				if (candidate.is("targetname", "minimap_corner"))
				{
					corners.push_back(&candidate);
				}
			}

			if (corners.size() != 2)
			{
				return;
			}

			auto low = corners[0]->get_vector("origin");
			auto high = corners[1]->get_vector("origin");
			for (auto axis = 0; axis < 2; axis++)
			{
				if (low[axis] > high[axis])
				{
					std::swap(low[axis], high[axis]);
				}
			}

			corners[0]->set("origin", make_text(low));
			corners[1]->set("origin", make_text(high));
		}

		std::vector<entity> convert_ways(const std::vector<entity>& source, const std::vector<entity>& spawns, const map_source& map) // in the order of the gameworld (0x14256CFE0)
		{
			std::vector<vector> seeds;
			std::ranges::transform(spawns, std::back_inserter(seeds), [](const entity& spawn) { return spawn.get_vector("origin"); });
			std::vector<std::array<vector, 2>> jumps;
			for (const auto& node : source)
			{
				if (!node.get("classname").starts_with("node_"))
				{
					continue;
				}

				seeds.push_back(node.get_vector("origin"));
				const auto end = std::ranges::find_if(source, [&](const entity& other) { return other.is("classname", "node_negotiation_end") && other.is("targetname", node.get("target")); });
				if (node.is("classname", "node_negotiation_begin") && end != source.end() && !node.get("animscript").starts_with("oldschool_")) // no such jumps without Old School
				{
					jumps.push_back({node.get_vector("origin"), end->get_vector("origin")});
				}
			}

			std::vector<entity> ways;
			for (const auto& point : navmesh::dump(map, seeds, jumps)) // keys of stock jumps (mp_sector)
			{
				entity way{{"classname", point.is_start ? "node_negotiation_begin" : "node_negotiation_end"}, {point.is_start ? "target" : "targetname", point.is_start ? point.target : point.name},
					{"origin", make_text(point.origin)}, {"angles", std::format("0 {} 0", point.yaw)}, {"spawnflags", "1024"}, {"PROCEDURAL", "1"}};
				if (point.is_start)
				{
					way.set("cost_modifier", "1");
					way.set("movementtype_require", "bot,robot");
				}

				ways.push_back(std::move(way));
			}

			return ways;
		}

		std::vector<entity> make_sounds(const std::string& map_name) // read by the stock client script (mp_apartments)
		{
			std::vector<entity> sounds;
			for (const auto& source : placements::read(map_name).sounds)
			{
				if (!sound::exists(source.alias))
				{
					continue;
				}

				auto& sound = sounds.emplace_back(entity{{"classname", "script_struct"}, {"origin", make_text(source.origin)}, {"script_sound", source.alias}});
				if (source.pause)
				{
					sound.set("script_label", "random");
					sound.set("script_wait_min", std::format("{}", source.pause->at(0)));
					sound.set("script_wait_max", std::format("{}", source.pause->at(1)));
				}
				else
				{
					sound.set("script_label", "looper");
					sound.set("script_looping", "1");
				}
			}

			return sounds;
		}

		std::vector<entity> make_effects(const map_source& map)
		{
			std::vector<entity> result;
			for (const auto& effect : effects::dump_placed(map))
			{
				result.push_back({{"classname", "fx"}, {"fxdef", effect.name}, {"origin", make_text(effect.origin)}, {"angles", make_text(effect.angles)}, {"fxstate1", "1"},
					{"fxstate2", "1"}, {"fxstate3", "1"}, {"fxstate4", "1"}, {"primaryLightFraction", "1"}, {"timescale", "1"}});
			}

			return result;
		}

		class trigger_list
		{
		public:
			explicit trigger_list(const MapTriggers& source) : source_(source)
			{
			}

			void convert(entity& trigger)
			{
				const auto name = trigger.get("model");
				if (!name.starts_with('?'))
				{
					return;
				}

				this->add(trigger, this->source_, std::strtoul(name.data() + 1, nullptr, 10), {});
			}

			void add(entity& trigger, const MapTriggers& source, const std::size_t index, const vector& hull_origin)
			{
				if (index >= source.count)
				{
					throw std::runtime_error(std::format("trigger model {} does not exist", index));
				}

				constexpr auto trigger_contents = 0x20000001; // all 169 triggers of mp_apartments
				const auto& model = source.models[index];
				trigger.set("model", std::format("?{}", this->models_.size()));
				auto& converted_model = this->models_.emplace_back();
				converted_model.contents = static_cast<target::contents_t>(trigger_contents);
				converted_model.hullCount = model.hullCount;
				converted_model.firstHull = static_cast<std::uint16_t>(this->hulls_.size());
				for (const auto& hull : std::span(source.hulls + model.firstHull, model.hullCount))
				{
					auto& converted = this->hulls_.emplace_back();
					std::ranges::transform(hull.bounds.midPoint, hull_origin, converted.bounds.midPoint, std::minus{});
					std::ranges::copy(hull.bounds.halfSize, converted.bounds.halfSize);
					converted.contents = converted_model.contents;
					converted.slabCount = hull.slabCount;
					converted.firstSlab = static_cast<std::uint16_t>(this->slabs_.size());
					for (const auto& slab : std::span(source.slabs + hull.firstSlab, hull.slabCount))
					{
						auto& converted_slab = this->slabs_.emplace_back();
						std::ranges::copy(slab.dir, converted_slab.dir);
						converted_slab.midPoint = slab.midPoint;
						converted_slab.halfSize = slab.halfSize;
					}
				}
			}

			target::MapTriggers get()
			{
				target::MapTriggers triggers{};
				triggers.count = static_cast<std::uint32_t>(this->models_.size());
				triggers.models = this->models_.data();
				triggers.hullCount = static_cast<std::uint32_t>(this->hulls_.size());
				triggers.hulls = this->hulls_.data();
				triggers.slabCount = static_cast<std::uint32_t>(this->slabs_.size());
				triggers.slabs = this->slabs_.data();
				return triggers;
			}

		private:
			const MapTriggers& source_;
			std::vector<target::TriggerModel> models_;
			std::vector<target::TriggerHull> hulls_;
			std::vector<target::TriggerSlab> slabs_;
		};

		std::vector<entity> make_sound_rooms(const MapEnts* source, trigger_list& triggers) // keys of mp_apartments
		{
			std::vector<entity> result;
			const auto rooms = sound::read_rooms(source);
			for (std::size_t i = 0; i < rooms.size(); i++)
			{
				if (!rooms[i])
				{
					continue;
				}

				vector origin{};
				std::ranges::copy(source->clientTrigger.origins[i], origin.begin());
				auto& trigger = result.emplace_back(entity{{"classname", "trigger_multiple"}, {"targetname", "ambient_package"}, {"origin", make_text(origin)},
					{"script_ambientroom", rooms[i]->name}, {"script_ambientpriority", "1"}, {"CLIENTSIDE_TRIGGER", "1"}, {"spawnflags", "128"}});
				triggers.add(trigger, source->clientTrigger.trigger, i, origin); // box of the hull in the world, slabs around the origin
			}

			return result;
		}

		std::vector<entity> convert_entities(const std::vector<entity>& source, const map_source& map)
		{
			const auto helicopter_nodes = find_helicopter_nodes(source);
			std::vector<entity> entities{make_worldspawn(map.name)};
			std::map<std::string, std::uint32_t> left_out;
			auto used = 1u;
			for (const auto& candidate : source)
			{
				if (candidate.is("classname", "worldspawn"))
				{
					continue;
				}

				if (game_modes::is_objective(candidate, source))
				{
					const auto parts = game_modes::convert(candidate, source, map);
					entities.insert(entities.end(), parts.begin(), parts.end());
					used++;
				}
				else if (auto converted = convert_entity(candidate, helicopter_nodes))
				{
					entities.push_back(std::move(*converted));
					used++;
				}
				else if (const auto* reason = get_loss_reason(candidate))
				{
					left_out[reason]++;
				}
				else
				{
					ZONETOOL_WARNING("mapents \"%s\": entity \"%s\" \"%s\" is not converted", map.name.data(), candidate.get("classname").data(), candidate.get("targetname").data());
				}
			}

			for (const auto& [reason, count] : left_out)
			{
				ZONETOOL_INFO("mapents \"%s\": %u entities left out: %s", map.name.data(), count, reason.data());
			}

			ZONETOOL_INFO("mapents \"%s\": %u of %zu entities are converted to %zu", map.name.data(), used, source.size(), entities.size());
			return entities;
		}
	}

	void dump(const map_source& map)
	{
		if (!map.map_ents)
		{
			ZONETOOL_WARNING("mapents \"%s\": the zone has no map entities", map.name.data());
			return;
		}

		const auto source = read_entities(map.map_ents);
		auto entities = convert_entities(source, map);
		order_minimap_corners(entities);
		const auto spawns = spawns::convert(source, map);
		entities.insert(entities.end(), spawns.begin(), spawns.end());
		game_modes::check(entities, map.name);
		const auto sounds = make_sounds(map.name);
		entities.insert(entities.end(), sounds.begin(), sounds.end());
		const auto props = scriptables::make_entities(map);
		entities.insert(entities.end(), props.begin(), props.end());
		const auto placed_effects = make_effects(map);
		entities.insert(entities.end(), placed_effects.begin(), placed_effects.end());
		const auto ways = convert_ways(source, spawns, map);
		entities.insert(entities.end(), ways.begin(), ways.end());

		trigger_list triggers(map.map_ents->trigger);
		std::string text;
		for (auto& converted : entities)
		{
			triggers.convert(converted);
			text += converted.make_text();
		}

		const auto rooms = make_sound_rooms(map.map_ents, triggers);
		for (const auto& room : rooms)
		{
			text += room.make_text();
		}

		const auto name = std::format("maps/mp/{}.d3dbsp", map.name);
		target::MapEnts converted{};
		converted.name = name.data();
		converted.entityString = text.data();
		converted.numEntityChars = static_cast<std::int32_t>(text.size() + 1);
		converted.trigger = triggers.get();
		ZONETOOL_INFO("mapents \"%s\": %u of %u triggers", map.name.data(), converted.trigger.count, map.map_ents->trigger.count);
		write_asset(target::ASSET_TYPE_MAP_ENTS, &converted, name);
	}
}
