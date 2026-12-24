#include <std_include.hpp>
#include "scenes.hpp"
#include "../effects.hpp"
#include "../mapents.hpp"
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

		std::string find_effects(const scene_spawn& spawn, std::set<std::string>& effects)
		{
			std::string lines;
			for (const auto& effect : iw7::map::scene_effects(spawn))
			{
				const auto name = effects::use(effect.name.data());
				if (name.empty())
				{
					continue;
				}

				effects.insert(name);
				lines += effect.endless ? std::format("            self thread play_endless_effect( \"{}\", \"{}\" );\n", name, effect.tag)
					: std::format("            self thread play_effect( \"{}\", \"{}\", {:.3f}, {:.3f} );\n", name, effect.tag, effect.time, length_of(spawn.anim));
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

		std::vector<looping_sound> find_loops(const scene_spawn& spawn)
		{
			std::vector<looping_sound> loops;
			const auto add = [&](const XAnimNotifyInfo& note, const float time)
			{
				const auto type = to_string(note.type);
				const auto start = type == "start looping sound";
				if (!start && type != "stop looping sound")
				{
					return;
				}

				const std::pair key{to_string(note.param1), to_string(note.param2)};
				auto loop = std::ranges::find(loops, key, &looping_sound::key); // alias and tag (0x140249160)
				if (loop == loops.end())
				{
					loop = loops.insert(loop, looping_sound{key, {}, {}});
				}

				(start ? loop->starts : loop->stops).push_back(time);
			};

			for (const auto& note : std::span(spawn.anim->startupNotify, spawn.anim->startupNotifyCount))
			{
				add(note, 0.0f);
			}

			for (const auto& note : std::span(spawn.anim->notify, spawn.anim->notifyCount))
			{
				add(note, note.time * length_of(spawn.anim));
			}

			return loops;
		}

		std::string play_loop(const scene_spawn& spawn, looping_sound loop)
		{
			const auto& [name, tag] = loop.key;
			const auto sound = !name.empty() && !loop.starts.empty() && has_tag(spawn, name, tag) ? sound::use(name, true) : std::nullopt;
			if (!sound)
			{
				return "";
			}

			std::ranges::sort(loop.starts);
			std::ranges::sort(loop.stops);
			if (loop.stops.empty())
			{
				return std::format("            self thread play_loop_sound( \"{}\", \"{}\", {:.3f} );\n", sound->name, tag, loop.starts.front());
			}

			std::string lines;
			const auto period = length_of(spawn.anim);
			auto playing_until = -1.0f;
			for (const auto start : loop.starts)
			{
				if (start < playing_until)
				{
					continue;
				}

				const auto stop = std::ranges::upper_bound(loop.stops, start);
				playing_until = stop != loop.stops.end() ? *stop : loop.stops.front() + period;
				lines += std::format("            self thread play_loop_sound_for( \"{}\", \"{}\", {:.3f}, {:.3f}, {:.3f} );\n", sound->name, tag, start,
					playing_until - start, period);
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

			for (const auto& loop : find_loops(spawn))
			{
				lines += play_loop(spawn, loop);
			}

			return lines;
		}

		void report_unused_notes(const XAnimParts* anim)
		{
			static const std::unordered_set<std::string> used{"end", "level notify", "play fx", "sound", "start looping sound", "stop looping sound"};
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
		for (const auto& ent : mapents::read_source(source))
		{
			for (const auto& spawn : iw7::map::auto_run_scene(ent))
			{
				const auto anim = seen.insert(spawn.anim).second ? xanim::use(spawn.anim, true) : "";
				if (!anim.empty())
				{
					result.anims.push_back(anim);
					result.effect_cases += make_case(anim, find_effects(spawn, result.effects));
					result.sound_cases += make_case(anim, find_sounds(spawn));
					report_unused_notes(spawn.anim);
				}
			}
		}

		return result;
	}
}
