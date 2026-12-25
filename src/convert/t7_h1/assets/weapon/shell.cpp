#include <std_include.hpp>
#include "shell.hpp"
#include "parts.hpp"
#include "../effects.hpp"
#include "../sound.hpp"

#include <t7_iw7/probe.hpp>
#include <t7_iw7/map_common.hpp>

namespace zonetool::t7::converter::h1::weapon::shell
{
	namespace
	{
		std::string add_impact(const char* sound)
		{
			FxElemDef elem{};
			elem.flags = FX_ELEM_SPAWN_RELATIVE_TO_EFFECT;
			elem.elemType = FX_ELEM_TYPE_SOUND;
			elem.spawn.oneShot.count.base = 1;
			elem.lifeSpanMsec.base = 1;
			elem.visualCount = 1;
			elem.visuals.instance.soundName.sound = sound;

			const auto name = std::format("weapon/{}", sound);
			FxEffectDef effect{};
			effect.name = name.data();
			effect.elemDefCountOneShot = 1;
			effect.elemDefs = &elem;
			effects::add(&effect);
			return name;
		}

		bool is_shell(const FxElemDef& elem)
		{
			return elem.elemType == FX_ELEM_TYPE_MODEL && !iw7::probe::name(elem.effectOnImpact.name);
		}
	}

	target::FxEffectDef* convert(const FxEffectDef* effect, const char* sound, utils::memory::allocator& allocator)
	{
		auto* converted = convert_effect(effect, allocator);
		const auto* source = effect && effect->name[0] == ',' ? iw7::find_asset<FxEffectDef>(ASSET_TYPE_FX, effect->name + 1) : effect;
		if (!converted || !source || !sound || !*sound || sound::use_foley(sound).empty())
		{
			return converted;
		}

		const auto count = source->elemDefCountLooping + source->elemDefCountOneShot + source->elemDefCountEmission;
		std::vector<FxElemDef> elems(source->elemDefs, source->elemDefs + count);
		if (std::ranges::none_of(elems, is_shell))
		{
			ZONETOOL_WARNING("Effect \"%s\" has no shell of its own for the sound \"%s\"", source->name, sound);
			return converted;
		}

		const auto impact = add_impact(sound);
		for (auto& elem : elems)
		{
			if (is_shell(elem))
			{
				elem.effectOnImpact.name = impact.data();
			}
		}

		const auto name = std::format("{}_{}", source->name, sound);
		auto copy = *source;
		copy.name = name.data();
		copy.elemDefs = elems.data();
		converted->name = allocator.duplicate_string(effects::add(&copy));
		return converted;
	}
}
