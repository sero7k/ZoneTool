#include <std_include.hpp>
#include "scripts.hpp"
#include "mapents.hpp"
#include "mapents/destructibles.hpp"
#include "mapents/entities.hpp"
#include "scripts/destructible_script.hpp"
#include "scripts/event_script.hpp"
#include "scripts/loadscreen.hpp"
#include "scripts/map_events.hpp"
#include "scripts/map_module.hpp"
#include "scripts/map_script.hpp"
#include "scripts/minimap.hpp"
#include "scripts/rattle_script.hpp"
#include "scripts/submodels.hpp"
#include "sound.hpp"

#include <iw7_h1/include.hpp>
#include <iw7_h1/assets/script_translator.hpp>

namespace zonetool::t7::converter::h1::scripts
{
	namespace
	{
		void dump_script(const std::string& name, const std::string& text)
		{
			zonetool::iw7::converter::h1::script_translator::check({name, text});
			zonetool::iw7::converter::h1::write_file(name, text);
			add_csv_row("rawfile", name);
		}

		std::vector<map_script::bump_sound> find_bumps(const std::vector<mapents::entity>& entities)
		{
			std::vector<map_script::bump_sound> bumps;
			for (const auto& ent : entities)
			{
				const auto* alias = ent.is("targetname", "audio_bump_trigger") ? ent.get("script_sound") : nullptr;
				if (!alias || std::ranges::contains(bumps, *alias, &map_script::bump_sound::trigger))
				{
					continue;
				}

				if (const auto name = sound::use(*alias); !name.empty())
				{
					bumps.push_back({*alias, name});
				}
			}

			return bumps;
		}

		std::vector<map_script::step_sound> find_steps(const std::vector<mapents::entity>& entities)
		{
			std::vector<map_script::step_sound> steps;
			for (const auto& ent : entities)
			{
				const auto* label = ent.is("targetname", "audio_step_trigger") ? ent.get("script_label") : nullptr;
				if (!label || std::ranges::contains(steps, *label, &map_script::step_sound::label))
				{
					continue;
				}

				if (const auto own = sound::use(*label + "_plr"); !own.empty())
				{
					steps.push_back({*label, own, sound::use(*label + "_npc")});
				}
			}

			return steps;
		}

		map_script::map_features read_features(const map_source& source)
		{
			const auto& entities = mapents::get_entities(source);
			const auto has_entity = [&](const std::string& targetname)
			{
				return std::ranges::any_of(entities, [&](const mapents::entity& ent) { return ent.is("targetname", targetname); });
			};

			const auto has_waterfall = std::ranges::any_of(entities, [](const mapents::entity& ent)
			{
				return ent.is("targetname", mapents::waterfall_name) && ent.is("classname", "trigger_multiple");
			});

			return
			{
				.compass = minimap::dump(source),
				.compass_range = map_events::get(source).compass_range,
				.scenes = scenes::read(source),
				.submodels = submodels::make(source),
				.emitters = map_script::make_emitters(source),
				.bumps = find_bumps(entities),
				.steps = find_steps(entities),
				.out_of_bounds = has_entity(mapents::out_of_bounds_name) || !map_events::get(source).out_of_bounds.empty(),
				.rotating_objects = has_entity("rotating_object"),
				.destructibles = has_entity(mapents::destructibles::target_name),
				.water = has_entity(mapents::water_name),
				.undertow = has_entity(mapents::undertow_name),
				.waterfall = has_waterfall ? std::optional(sound::use("amb_waterfall_hit")) : std::nullopt,
			};
		}
	}

	void dump(const map_source& source)
	{
		auto features = read_features(source);
		if (!features.emitters.empty())
		{
			dump_script(std::format("maps/mp/{}_sound.gsc", source.map), map_script::make_sound_script(features.emitters));
		}

		if (features.destructibles)
		{
			dump_script(std::format("maps/mp/{}_destructibles.gsc", source.map), destructible_script::make());
		}

		if (const auto events = event_script::make(source); !events.empty())
		{
			features.events = true;
			dump_script(std::format("maps/mp/{}_events.gsc", source.map), events);
		}

		if (const auto rattles = rattle_script::make(source); !rattles.empty())
		{
			features.rattles = true;
			dump_script(std::format("maps/mp/{}_rattles.gsc", source.map), rattles);
		}

		map_events::report(source);
		dump_script(std::format("maps/mp/{}.gsc", source.map), map_script::make(source.map, features, sound::used()));
		add_csv_row("rawfile", source.map);
		ZONETOOL_INFO("scripts: %zu scene animations, %zu scene effects, %zu bump sounds, %zu step sounds%s%s", features.scenes.anims.size(), features.scenes.effects.size(),
			features.bumps.size(), features.steps.size(), features.out_of_bounds ? ", out of bounds" : "", features.water ? ", water" : "");
	}

	void finish(const map_source& source)
	{
		loadscreen::dump(source);
	}

	void clear()
	{
		map_events::clear();
		map_module::clear();
	}
}
