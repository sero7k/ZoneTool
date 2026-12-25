#include <std_include.hpp>
#include "scenes.hpp"
#include "../effects.hpp"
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

			const auto loop = type == "start looping sound";
			if (name.empty() || (!loop && (startup || type != "sound")))
			{
				return "";
			}

			if (!tag.empty() && iw7::map::bone_index(spawn.model, tag) < 0)
			{
				ZONETOOL_WARNING("xanim \"%s\": sound \"%s\" is left out, \"%s\" has no tag \"%s\"", spawn.anim->name, name.data(), spawn.model->name, tag.data());
				return "";
			}

			const auto sound = sound::use(name, loop);
			if (!sound)
			{
				return "";
			}

			return sound->loop ? std::format("            self thread play_loop_sound( \"{}\", \"{}\", {:.3f} );\n", sound->name, tag, time)
				: std::format("            self thread play_sound( \"{}\", \"{}\", {:.3f}, {:.3f} );\n", sound->name, tag, time, length_of(spawn.anim));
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

			return lines;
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
				}
			}
		}

		std::ranges::move(siege_props::anims(source), std::back_inserter(result.anims));
		return result;
	}
}
