#include <std_include.hpp>
#include "scenes.hpp"
#include "../effects/createfx.hpp"
#include "../mapents.hpp"
#include "../siege_props.hpp"
#include "../sound.hpp"
#include "../xanim.hpp"

#include <t7_iw7/map_common.hpp>
#include <t7_iw7/assets/sound.hpp>

namespace zonetool::t7::converter::h1::scripts::scenes
{
	namespace
	{
		using scene_spawn = iw7::map::scene_spawn;

		std::string to_string(const ScrString_t text)
		{
			const auto* value = SL_ConvertToString(text);
			return value ? value : "";
		}

		float length_of(const XAnimParts* anim)
		{
			return static_cast<float>(anim->numframes) / anim->framerate;
		}

		std::vector<scene_note> find_notes(const scene_spawn& spawn, const std::string& start_type, const std::string& stop_type)
		{
			std::vector<scene_note> result;
			const auto add = [&](const XAnimNotifyInfo& note, const float time)
			{
				const auto type = to_string(note.type);
				if (type != start_type && type != stop_type)
				{
					return;
				}

				const std::pair key{to_string(note.param1), to_string(note.param2)};
				auto found = std::ranges::find(result, key, &scene_note::key);
				if (found == result.end())
				{
					found = result.insert(found, scene_note{key, {}, {}});
				}

				(type == start_type ? found->starts : found->stops).push_back(time);
			};

			for (const auto& note : std::span(spawn.anim->startupNotify, spawn.anim->startupNotifyCount))
			{
				add(note, 0.0f);
			}

			for (const auto& note : std::span(spawn.anim->notify, spawn.anim->notifyCount))
			{
				add(note, note.time * length_of(spawn.anim));
			}

			for (auto& note : result)
			{
				std::ranges::sort(note.starts);
				std::ranges::sort(note.stops);
			}

			return result;
		}

		std::vector<play_time> find_play_times(const scene_note& note, const float period)
		{
			std::vector<play_time> times;
			if (note.starts.empty() || note.stops.empty())
			{
				return times;
			}

			auto playing_until = -1.0f;
			for (const auto start : note.starts)
			{
				if (start >= playing_until)
				{
					const auto stop = std::ranges::upper_bound(note.stops, start);
					playing_until = stop != note.stops.end() ? *stop : note.stops.front() + period;
					times.push_back({start, playing_until - start});
				}
			}

			return times;
		}

		std::string find_effects(const scene_spawn& spawn, std::set<std::string>& effects)
		{
			std::string lines;
			std::set<std::pair<std::string, std::string>> stopped;
			const auto period = length_of(spawn.anim);
			const auto notes = find_notes(spawn, "play fx", "stop fx");
			for (const auto& effect : iw7::map::scene_effects(spawn))
			{
				const auto name = effects::use(effect.name.data());
				if (name.empty())
				{
					ZONETOOL_WARNING("xanim \"%s\": effect \"%s\" is left out, it is not loaded", spawn.anim->name, effect.name.data());
					continue;
				}

				effects.insert(name);
				const std::pair key{effect.name, effect.tag};
				const auto note = std::ranges::find(notes, key, &scene_note::key);
				if (effect.endless && note != notes.end() && !note->stops.empty())
				{
					for (const auto& time : stopped.insert(key).second ? find_play_times(*note, period) : std::vector<play_time>{})
					{
						lines += std::format("            self thread play_effect_for_time( \"{}\", \"{}\", {:.3f}, {:.3f}, {:.3f} );\n", name, effect.tag,
							time.start, time.seconds, period);
					}

					continue;
				}

				lines += effect.endless ? std::format("            self thread play_endless_effect( \"{}\", \"{}\" );\n", name, effect.tag)
					: std::format("            self thread play_effect( \"{}\", \"{}\", {:.3f}, {:.3f} );\n", name, effect.tag, effect.time, period);
			}

			return lines;
		}

		std::string find_exploders(const scene_spawn& spawn, const std::map<std::string, unsigned int>& ids)
		{
			std::string lines;
			const auto period = length_of(spawn.anim);
			for (const auto& note : find_notes(spawn, "play exploder", "stop exploder"))
			{
				const auto id = ids.find(note.key.first);
				if (id == ids.end() || note.starts.empty())
				{
					ZONETOOL_WARNING("xanim \"%s\": exploder \"%s\" is left out, %s", spawn.anim->name, note.key.first.data(),
						note.starts.empty() ? "it never starts" : "the map has no effect for it");
					continue;
				}

				if (note.stops.empty())
				{
					lines += std::format("            level thread play_exploder( {}, {:.3f} );\n", id->second, note.starts.front());
				}

				for (const auto& time : find_play_times(note, period))
				{
					lines += std::format("            level thread play_exploder_for( {}, {:.3f}, {:.3f}, {:.3f} );\n", id->second, time.start, time.seconds, period);
				}
			}

			return lines;
		}

		bool has_tag(const scene_spawn& spawn, const std::string& sound, const std::string& tag)
		{
			if (tag.empty() || iw7::map::bone_index(spawn.model, tag) >= 0)
			{
				return true;
			}

			ZONETOOL_WARNING("xanim \"%s\": sound \"%s\" is left out, \"%s\" has no tag \"%s\"", spawn.anim->name, sound.data(), spawn.model->name, tag.data());
			return false;
		}

		std::string find_sound(const scene_spawn& spawn, const XAnimNotifyInfo& note, const float time, const bool startup)
		{
			const auto type = to_string(note.type);
			const auto name = to_string(note.param1);
			const auto tag = to_string(note.param2);
			const auto* script_sound = type == "level notify" ? iw7::sound::find_script_sound(name) : nullptr;
			if (const auto sound = script_sound ? sound::use(script_sound->alias, true) : std::nullopt)
			{
				return std::format("            level thread play_script_sound( \"{}\", ( {}, {}, {} ), {:.3f}, {} );\n", sound->name, script_sound->origin[0],
					script_sound->origin[1], script_sound->origin[2], time, script_sound->seconds);
			}

			if (name.empty() || startup || type != "sound" || !has_tag(spawn, name, tag))
			{
				return "";
			}

			const auto sound = sound::use(name, false);
			if (!sound)
			{
				return "";
			}

			return sound->loop ? std::format("            self thread play_loop_sound( \"{}\", \"{}\", {:.3f} );\n", sound->name, tag, time)
				: std::format("            self thread play_sound( \"{}\", \"{}\", {:.3f}, {:.3f} );\n", sound->name, tag, time, length_of(spawn.anim));
		}

		std::string play_loop(const scene_spawn& spawn, const scene_note& loop)
		{
			const auto& [name, tag] = loop.key; // of a BO3 looping sound (0x140249160)
			const auto sound = !name.empty() && !loop.starts.empty() && has_tag(spawn, name, tag) ? sound::use(name, true) : std::nullopt;
			if (!sound)
			{
				return "";
			}

			if (loop.stops.empty())
			{
				return std::format("            self thread play_loop_sound( \"{}\", \"{}\", {:.3f} );\n", sound->name, tag, loop.starts.front());
			}

			std::string lines;
			const auto period = length_of(spawn.anim);
			for (const auto& time : find_play_times(loop, period))
			{
				lines += std::format("            self thread play_loop_sound_for( \"{}\", \"{}\", {:.3f}, {:.3f}, {:.3f} );\n", sound->name, tag, time.start,
					time.seconds, period);
			}

			return lines;
		}

		std::string find_sounds(const scene_spawn& spawn)
		{
			std::string lines;
			for (const auto& note : std::span(spawn.anim->startupNotify, spawn.anim->startupNotifyCount))
			{
				lines += find_sound(spawn, note, 0.0f, true);
			}

			for (const auto& note : std::span(spawn.anim->notify, spawn.anim->notifyCount))
			{
				lines += find_sound(spawn, note, note.time * length_of(spawn.anim), false);
			}

			for (const auto& loop : find_notes(spawn, "start looping sound", "stop looping sound"))
			{
				lines += play_loop(spawn, loop);
			}

			return lines;
		}

		void report_unused_notes(const XAnimParts* anim)
		{
			static const std::unordered_set<std::string> used{"end", "level notify", "play exploder", "play fx", "play unmanaged fx", "self notify", "sound",
				"start looping sound", "stop exploder", "stop fx", "stop looping sound"};
			std::map<std::string, unsigned int> unused;
			for (const auto& note : std::span(anim->notify, anim->notifyCount))
			{
				if (const auto type = to_string(note.type); !used.contains(type))
				{
					unused[std::format("{} {} {}", type, to_string(note.param1), to_string(note.param2))]++;
				}
			}

			for (const auto& [note, count] : unused)
			{
				ZONETOOL_WARNING("xanim \"%s\": note \"%s\" x%u has no use in H1", anim->name, note.data(), count);
			}
		}

		std::string make_case(const std::string& anim, const std::string& lines)
		{
			return lines.empty() ? "" : std::format("        case \"{}\":\n{}            break;\n", anim, lines);
		}
	}

	scene_script read(const map_source& source)
	{
		scene_script result;
		std::unordered_set<const XAnimParts*> seen;
		const auto exploders = effects::exploder_ids(effects::read_placements(source));
		for (const auto& ent : mapents::read_source(source))
		{
			for (const auto& spawn : iw7::map::auto_run_scene(ent))
			{
				const auto anim = seen.insert(spawn.anim).second ? xanim::use(spawn.anim, true) : "";
				if (!anim.empty())
				{
					result.anims.push_back(anim);
					result.effect_cases += make_case(anim, find_effects(spawn, result.effects) + find_exploders(spawn, exploders));
					result.sound_cases += make_case(anim, find_sounds(spawn));
					report_unused_notes(spawn.anim);
				}
			}
		}

		std::ranges::move(siege_props::anims(source), std::back_inserter(result.anims));
		return result;
	}
}
