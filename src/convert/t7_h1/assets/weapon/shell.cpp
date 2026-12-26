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
		const FxEffectDef* find_effect(const char* name)
		{
			return name && *name ? iw7::find_asset<FxEffectDef>(ASSET_TYPE_FX, *name == ',' ? name + 1 : name) : nullptr;
		}

		std::string add_impact(const char* sound, const FxEffectDef* resting) // the shell that lies on the ground, with the sound
		{
			FxElemDef elem{};
			elem.flags = FX_ELEM_SPAWN_RELATIVE_TO_EFFECT;
			elem.elemType = FX_ELEM_TYPE_SOUND;
			elem.spawn.oneShot.count.base = 1;
			elem.lifeSpanMsec.base = 1;
			elem.visualCount = 1;
			elem.visuals.instance.soundName.sound = sound;

			auto effect = resting ? *resting : FxEffectDef{};
			const auto count = effect.elemDefCountLooping + effect.elemDefCountOneShot + effect.elemDefCountEmission;
			std::vector<FxElemDef> elems(effect.elemDefs, effect.elemDefs + count);
			elems.insert(elems.begin() + effect.elemDefCountLooping + effect.elemDefCountOneShot, elem);

			const auto name = std::format("{}_{}", resting ? resting->name : "weapon/shell", sound);
			effect.name = name.data();
			effect.elemDefCountOneShot++;
			effect.elemDefs = elems.data();
			effects::add(&effect);
			return name;
		}

		bool hits_ground(const FxElemDef& elem)
		{
			return elem.elemType == FX_ELEM_TYPE_MODEL && (elem.flags & FX_ELEM_USE_COLLISION);
		}
	}

	target::FxEffectDef* convert(const FxEffectDef* effect, const char* sound, utils::memory::allocator& allocator)
	{
		auto* converted = convert_effect(effect, allocator);
		const auto* source = effect && effect->name[0] == ',' ? iw7::find_asset<FxEffectDef>(ASSET_TYPE_FX, effect->name + 1) : effect;
		const auto casing = std::string(sound ? sound : "") + "_default"; // BO3 adds the surface
		if (!converted || !source || casing.starts_with('_') || sound::use_foley(casing).empty())
		{
			return converted;
		}

		const auto count = source->elemDefCountLooping + source->elemDefCountOneShot + source->elemDefCountEmission;
		std::vector<FxElemDef> elems(source->elemDefs, source->elemDefs + count);
		if (std::ranges::none_of(elems, hits_ground))
		{
			ZONETOOL_WARNING("Effect \"%s\" has no shell that hits the ground for the sound \"%s\"", source->name, casing.data());
			return converted;
		}

		std::vector<std::string> impacts;
		impacts.reserve(elems.size());
		for (auto& elem : elems)
		{
			if (hits_ground(elem))
			{
				elem.effectOnImpact.name = impacts.emplace_back(add_impact(casing.data(), find_effect(elem.effectOnImpact.name))).data();
			}
		}

		const auto name = std::format("{}_{}", source->name, casing);
		auto copy = *source;
		copy.name = name.data();
		copy.elemDefs = elems.data();
		converted->name = allocator.duplicate_string(effects::add(&copy));
		return converted;
	}
}
