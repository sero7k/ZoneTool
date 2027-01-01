#include <std_include.hpp>
#include "effects.hpp"
#include "effects/element.hpp"
#include "particle_light.hpp"
#include "placements.hpp"

namespace zonetool::h1::converter::t7::effects
{
	namespace
	{
		namespace target = zonetool::t7;

		const FxEffectDef* find_effect(const std::string& name)
		{
			const auto* effect = static_cast<const FxEffectDef*>(db_find_asset(ASSET_TYPE_FX, name));
			return effect && effect->elemDefs ? effect : nullptr;
		}

		std::int32_t find_flags(const std::vector<target::FxElemDef>& elems)
		{
			std::uint32_t flags{};
			for (const auto& elem : elems)
			{
				flags |= elem.elemType == target::FX_ELEM_TYPE_RUNNER ? target::FX_EFFECT_HAS_RUNNER : 0;
				flags |= elem.elemType == target::FX_ELEM_TYPE_TRAIL ? target::FX_EFFECT_HAS_TRAIL : 0;
			}

			return static_cast<std::int32_t>(flags);
		}

		void set_lives(target::FxEffectDef& effect)
		{
			constexpr auto endless = std::numeric_limits<int>::max();
			for (const auto& elem : std::span(effect.elemDefs, effect.elemDefCountLooping))
			{
				const auto& looping = elem.spawn.looping;
				effect.msecLoopingLife = std::max(effect.msecLoopingLife, looping.count == endless ? endless : looping.intervalMsec * std::max(looping.count - 1, 0));
			}

			for (const auto& elem : std::span(effect.elemDefs + effect.elemDefCountLooping, effect.elemDefCountOneShot))
			{
				const auto life = elem.spawnDelayMsec.base + elem.spawnDelayMsec.amplitude + elem.lifeSpanMsec.base + elem.lifeSpanMsec.amplitude;
				effect.msecNonLoopingLife = std::max(effect.msecNonLoopingLife, life);
			}
		}

		bool dump_effect(const FxEffectDef& source)
		{
			utils::memory::allocator allocator;
			target::FxEffectDef effect{};
			std::vector<target::FxElemDef> elems;
			auto index = 0;
			for (const auto& [count, converted_count] : {std::pair(source.elemDefCountLooping, &effect.elemDefCountLooping),
				std::pair(source.elemDefCountOneShot, &effect.elemDefCountOneShot), std::pair(source.elemDefCountEmission, &effect.elemDefCountEmission)})
			{
				for (auto i = 0; i < count; i++, index++)
				{
					if (const auto elem = convert_element({&source, &source.elemDefs[index], index, converted_count == &effect.elemDefCountLooping}, allocator))
					{
						elems.push_back(*elem);
						++*converted_count;
					}
				}
			}

			if (elems.empty())
			{
				ZONETOOL_WARNING("effect \"%s\": none of %d elements is converted", source.name, index);
				return false;
			}

			effect.name = source.name;
			effect.flags = find_flags(elems);
			effect.elemDefs = elems.data();
			set_lives(effect);

			auto extent = 0.0f;
			for (const auto& elem : elems)
			{
				extent = std::max(extent, find_extent(elem));
			}

			std::ranges::fill(effect.boundingBoxDim, extent);
			effect.occlusionQueryDepthBias = source.occlusionQueryDepthBias;
			effect.occlusionQueryFadeIn = source.occlusionQueryFadeIn;
			effect.occlusionQueryFadeOut = source.occlusionQueryFadeOut;
			effect.occlusionQueryScaleRange = {source.occlusionQueryScaleRange.base, source.occlusionQueryScaleRange.amplitude};
			effect.libDefIndex = 0xFFFF;
			write_asset(target::ASSET_TYPE_FX, &effect, effect.name);
			ZONETOOL_INFO("effect \"%s\": %zu of %d elements, extent %.0f", source.name, elems.size(), index, extent);
			return true;
		}
	}

	std::string dump(const std::string& name)
	{
		static std::map<std::string, std::string> names;
		const auto source_name = name.substr(name.starts_with(','));
		if (const auto known = names.find(source_name); known != names.end())
		{
			return known->second;
		}

		names.emplace(source_name, ""); // an effect can hold itself
		const auto* source = find_effect(source_name);
		if (!source)
		{
			ZONETOOL_WARNING("effect \"%s\" is in no loaded zone of MWR", source_name.data());
			return {};
		}

		if (dump_effect(*source))
		{
			names[source_name] = source_name;
		}

		return names[source_name];
	}

	std::vector<placed_effect> dump_placed(const map_source& map)
	{
		const auto& map_name = map.name;
		particle_light::read(map);
		std::vector<placed_effect> placed;
		const auto& sources = placements::read(map_name).effects;
		for (const auto& source : sources)
		{
			if (auto name = dump(source.name); !name.empty())
			{
				placed.push_back({std::move(name), source.origin, source.angles});
			}
		}

		ZONETOOL_INFO("effects \"%s\": %zu of %zu placed effects are converted", map_name.data(), placed.size(), sources.size());
		return placed;
	}
}
