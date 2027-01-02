#include <std_include.hpp>
#include "effects.hpp"
#include "scriptables.hpp"
#include "xmodel.hpp"

namespace zonetool::h1::converter::t7::scriptables
{
	namespace
	{
		namespace target = zonetool::t7;

		using mapents::entity;

		std::span<const ScriptableInstance> get_instances(const map_source& map)
		{
			const auto* source = map.clip_map ? &map.clip_map->scriptableMapEnts : nullptr;
			return source && source->instances ? std::span<const ScriptableInstance>(source->instances, source->instanceCount) : std::span<const ScriptableInstance>();
		}

		std::span<const ScriptableStateDef> get_states(const ScriptableDef* def) // of the whole, its loose parts stay on
		{
			return def->parts && def->partCount ? std::span<const ScriptableStateDef>(def->parts[0].states, def->parts[0].stateCount) : std::span<const ScriptableStateDef>();
		}

		std::span<const ScriptableEventDef> get_events(const ScriptableStateDef& state)
		{
			return {state.onEnterEvents, state.onEnterEvents ? state.onEnterEventCount : 0u};
		}

		bool can_be_destroyed(const ScriptableDef* def)
		{
			const auto states = get_states(def);
			return states.size() > 1 && states.front().maxHealth && std::ranges::any_of(get_events(states.back()), [](const ScriptableEventDef& event)
			{
				return event.type == SCRIPTABLE_EVENT_MODEL || event.type == SCRIPTABLE_EVENT_EXPLODE;
			});
		}

		std::optional<geometry::vec3> find_tag(const XModel* asset, const scr_string_t tag)
		{
			const auto* model = asset ? xmodel::find_loaded(asset) : nullptr;
			const std::string wanted = tag ? SL_ConvertToString(tag) : "";
			for (auto i = 0u; model && model->boneNames && model->baseMat && i < model->numBones; i++)
			{
				if (const auto* name = SL_ConvertToString(model->boneNames[i]); name && wanted == name)
				{
					return geometry::to_vec3(model->baseMat[i].trans);
				}
			}

			return {};
		}

		std::set<std::string> find_hidden_tags(const ScriptableDef* def) // the broken glass stands beside the whole one in the same model
		{
			std::set<std::string> tags;
			for (const auto& part : std::span(def->parts, def->parts ? def->partCount : 0u))
			{
				const auto first = part.stateCount ? part.states[0].tagName : scr_string_t{};
				for (const auto& state : std::span(part.states, part.stateCount))
				{
					if (state.tagName && state.tagName != first && find_tag(def->baseModel, state.tagName))
					{
						tags.insert(SL_ConvertToString(state.tagName));
					}
				}
			}

			return tags;
		}

		std::string describe(const ScriptableDef* def, const ScriptableStateDef& state) // the arguments of add_scriptable_state
		{
			auto drain = std::pair{0u, 0u};
			ScriptableEventExplodeDef explosion{};
			std::string effects, wreck;
			for (const auto& event : get_events(state))
			{
				switch (event.type)
				{
				case SCRIPTABLE_EVENT_MODEL:
					wreck = event.data.setModel.model ? xmodel::dump(event.data.setModel.model) : "";
					if (!wreck.empty())
					{
						add_run_time_asset(target::BGCACHE_XMODEL, wreck);
					}

					break;
				case SCRIPTABLE_EVENT_FX:
				{
					const auto* handle = event.data.playFx.handle;
					const auto name = handle && handle->name ? effects::dump(handle->name) : "";
					if (!name.empty())
					{
						const auto place = find_tag(def->baseModel, event.data.playFx.tagName).value_or(geometry::vec3{});
						add_run_time_asset(target::BGCACHE_SERVER_FX, name);
						effects += std::format("\n\tadd_scriptable_effect( state, \"{}\", ( {:.1f}, {:.1f}, {:.1f} ) );", name, place[0], place[1], place[2]);
					}

					break;
				}
				case SCRIPTABLE_EVENT_HEALTHDRAIN: drain = {event.data.healthDrain.amount, event.data.healthDrain.interval}; break;
				case SCRIPTABLE_EVENT_EXPLODE: explosion = event.data.doExplosion; break;
				default: break; // TODO: sounds, animations and the parts that fly off
				}
			}

			return std::format("\n\tstate = add_scriptable_state( \"{}\", {}, \"{}\", {}, {}, {}, {}, {} );{}", def->name, state.maxHealth, wreck, drain.first, static_cast<float>(drain.second) * 0.001f,
				explosion.radius, explosion.damageMax, explosion.damageMin, effects);
		}
	}

	std::vector<entity> make_entities(const map_source& map)
	{
		std::vector<entity> result;
		auto clips = 0u;
		auto destructible = 0u;
		const auto instances = get_instances(map);
		for (std::size_t i = 0; i < instances.size(); i++)
		{
			const auto& instance = instances[i];
			const auto* def = instance.def;
			if (!def || !def->baseModel || !def->baseModel->name)
			{
				continue;
			}

			const auto origin = mapents::make_text(geometry::to_vec3(instance.origin));
			const auto angles = mapents::make_text(geometry::to_vec3(instance.angles));
			const auto model = xmodel::dump_whole(def->baseModel, find_hidden_tags(def));
			if (model.empty())
			{
				ZONETOOL_WARNING("scriptable \"%s\": its model is not converted", def->name);
				continue;
			}

			add_run_time_asset(target::BGCACHE_XMODEL, model);
			entity body{{"classname", "script_model"}, {"model", model}, {"origin", origin}, {"angles", angles}};
			if (can_be_destroyed(def))
			{
				body.set("targetname", targetname);
				body.set("script_noteworthy", def->name);
				body.set("target", std::format("{}_clip_{}", targetname, i));
				destructible++;
			}

			result.push_back(std::move(body));
			for (const auto& [brush, state] : {std::pair(instance.preBrushModel, "whole"), std::pair(instance.postBrushModel, "wreck")})
			{
				const auto is_used = brush && brush < map.clip_map->numSubModels && (state == std::string_view("whole") || (can_be_destroyed(def) && brush != instance.preBrushModel));
				if (is_used)
				{
					result.push_back({{"classname", "script_brushmodel"}, {"model", std::format("*{}", brush)}, {"origin", origin}, {"angles", angles},
						{"targetname", std::format("{}_clip_{}", targetname, i)}, {"script_noteworthy", state}});
					clips++;
				}
			}
		}

		ZONETOOL_INFO("scriptables \"%s\": %zu of %zu instances stand in the map, %u can be destroyed, %u clip brushes", map.name.data(), result.size() - clips, instances.size(), destructible, clips);
		return result;
	}

	std::string make_script(const map_source& map)
	{
		std::set<std::string> names;
		std::string result;
		for (const auto& instance : get_instances(map))
		{
			const auto* def = instance.def;
			if (!def || !def->baseModel || !can_be_destroyed(def) || !names.insert(def->name).second)
			{
				continue;
			}

			for (const auto& state : get_states(def))
			{
				result += describe(def, state);
			}
		}

		return result;
	}
}
