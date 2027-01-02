#include <std_include.hpp>
#include "destructibles.hpp"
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

		std::span<const ScriptableStateDef> get_states(const ScriptableDef* def) // of the whole
		{
			return def->parts && def->partCount ? std::span<const ScriptableStateDef>(def->parts[0].states, def->parts[0].stateCount) : std::span<const ScriptableStateDef>();
		}

		std::span<const ScriptableEventDef> get_events(const ScriptableStateDef& state)
		{
			return {state.onEnterEvents, state.onEnterEvents ? state.onEnterEventCount : 0u};
		}

		bool runs_alone(const ScriptableDef* def) // lamps that flicker
		{
			const auto states = get_states(def);
			return states.size() > 1 && std::ranges::any_of(get_events(states.front()), [](const ScriptableEventDef& event) { return event.type == SCRIPTABLE_EVENT_STATECHANGE; });
		}

		bool has_tag(const XModel* asset, const scr_string_t tag)
		{
			const auto* model = asset ? xmodel::find_loaded(asset) : nullptr;
			const std::string wanted = tag ? SL_ConvertToString(tag) : "";
			const auto names = std::span(model ? model->boneNames : nullptr, model && model->boneNames ? model->numBones : 0u);
			return std::ranges::any_of(names, [&](const scr_string_t bone)
			{
				const auto* name = SL_ConvertToString(bone);
				return name && wanted == name;
			});
		}

		std::set<std::string> find_hidden_tags(const ScriptableDef* def) // the broken glass stands beside the whole one in the same model
		{
			std::set<std::string> tags;
			for (const auto& part : std::span(def->parts, def->parts ? def->partCount : 0u))
			{
				const auto first = part.stateCount ? part.states[0].tagName : scr_string_t{};
				for (const auto& state : std::span(part.states, part.stateCount))
				{
					if (state.tagName && state.tagName != first && has_tag(def->baseModel, state.tagName))
					{
						tags.insert(SL_ConvertToString(state.tagName));
					}
				}
			}

			return tags;
		}

		std::string describe(const ScriptableDef* def, const ScriptableStateDef& state) // TODO: the lights that flicker with it
		{
			std::string model, changes;
			for (const auto& event : get_events(state))
			{
				if (event.type == SCRIPTABLE_EVENT_MODEL && event.data.setModel.model)
				{
					model = xmodel::dump(event.data.setModel.model);
				}
				else if (event.type == SCRIPTABLE_EVENT_STATECHANGE)
				{
					const auto& change = event.data.stateChange;
					changes += std::format("\n\tadd_state_change( state, {}, {}, {} );", change.targetIndex, static_cast<float>(change.delayMin) * 0.001f, static_cast<float>(change.delayMax) * 0.001f);
				}
			}

			if (!model.empty())
			{
				add_run_time_asset(target::BGCACHE_XMODEL, model);
			}

			return std::format("\n\tstate = add_scriptable_state( \"{}\", \"{}\" );{}", def->name, model, changes);
		}

		void add_clips(std::vector<entity>& entities, const map_source& map, const ScriptableInstance& instance, const std::string& name, const bool is_destructible)
		{
			for (const auto& [brush, state] : {std::pair(instance.preBrushModel, "whole"), std::pair(instance.postBrushModel, "wreck")})
			{
				const auto is_used = state == std::string_view("whole") || (is_destructible && brush != instance.preBrushModel);
				if (brush && brush < map.clip_map->numSubModels && is_used)
				{
					entities.push_back({{"classname", "script_brushmodel"}, {"model", std::format("*{}", brush)}, {"origin", mapents::make_text(geometry::to_vec3(instance.origin))},
						{"angles", mapents::make_text(geometry::to_vec3(instance.angles))}, {"targetname", name}, {"script_noteworthy", state}});
				}
			}
		}
	}

	std::vector<const ScriptableDef*> find_definitions(const map_source& map)
	{
		std::vector<const ScriptableDef*> definitions;
		for (const auto& instance : get_instances(map))
		{
			if (instance.def && instance.def->baseModel && instance.def->baseModel->name && !std::ranges::contains(definitions, instance.def))
			{
				definitions.push_back(instance.def);
			}
		}

		return definitions;
	}

	std::vector<entity> make_entities(const map_source& map)
	{
		std::vector<entity> bodies, clips;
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

			const auto* converted = destructibles::convert(def);
			const auto model = converted ? converted->model : xmodel::dump_whole(def->baseModel, find_hidden_tags(def));
			if (model.empty())
			{
				ZONETOOL_WARNING("scriptable \"%s\": its model is not converted", def->name);
				continue;
			}

			add_run_time_asset(target::BGCACHE_XMODEL, model);
			const auto clip_name = std::format("mwr_scriptable_clip_{}", i);
			entity body{{"classname", "script_model"}, {"model", model}, {"origin", mapents::make_text(geometry::to_vec3(instance.origin))}, {"angles", mapents::make_text(geometry::to_vec3(instance.angles))}};
			if (converted)
			{
				body.set("targetname", destructibles::targetname);
				body.set("destructibledef", converted->definition);
				body.set("target", clip_name);
				destructible++;
			}
			else if (runs_alone(def))
			{
				body.set("targetname", targetname);
				body.set("script_noteworthy", def->name);
			}

			bodies.push_back(std::move(body));
			add_clips(clips, map, instance, clip_name, converted != nullptr);
		}

		ZONETOOL_INFO("scriptables \"%s\": %zu of %zu instances stand in the map, %u can be destroyed, %zu clip brushes", map.name.data(), bodies.size(), instances.size(), destructible, clips.size());
		bodies.insert(bodies.end(), clips.begin(), clips.end());
		return bodies;
	}

	std::string make_script(const map_source& map)
	{
		std::string result;
		for (const auto* def : find_definitions(map))
		{
			if (!destructibles::convert(def) && runs_alone(def))
			{
				for (const auto& state : get_states(def))
				{
					result += describe(def, state);
				}
			}
		}

		return result;
	}
}
