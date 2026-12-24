#include <std_include.hpp>
#include "effects.hpp"
#include "effects/createfx.hpp"
#include "effects/element.hpp"
#include "effects/sprite_light.hpp"
#include "material.hpp"

#include <t7_iw7/probe.hpp>
#include <h1/assets/fxeffectdef.hpp>

namespace zonetool::t7::converter::h1::effects
{
	namespace
	{
		constexpr auto max_name_length = 63u; // 0x14020CF10

		std::unordered_map<std::string, std::string> names;
		std::deque<const FxEffectDef*> waiting;
		std::unordered_map<std::string, std::vector<placement>> places; // by T7 name, children included
		std::unique_ptr<sprite_light> lighting;

		std::string make_name(const std::string& source) // start and hash of a long name
		{
			const auto name = "vfx/t7/" + source;
			if (name.size() <= max_name_length)
			{
				return name;
			}

			auto hash = 2166136261u;
			for (const auto c : source)
			{
				hash = (hash ^ static_cast<unsigned char>(c)) * 16777619u;
			}

			const auto suffix = std::format("_{:08x}", hash);
			return name.substr(0, max_name_length - suffix.size()) + suffix;
		}

		int element_count(const FxEffectDef* asset)
		{
			return asset->elemDefs ? asset->elemDefCountLooping + asset->elemDefCountOneShot + asset->elemDefCountEmission : 0;
		}

		std::vector<std::string> find_children(const FxEffectDef* asset)
		{
			std::vector<std::string> children;
			const auto add = [&](const char* name)
			{
				if (iw7::probe::name(name))
				{
					children.emplace_back(name);
				}
			};

			for (const auto& elem : std::span(asset->elemDefs, element_count(asset)))
			{
				for (auto i = 0; elem.elemType == FX_ELEM_TYPE_RUNNER && i < elem.visualCount; i++)
				{
					add((elem.visualCount == 1 ? elem.visuals.instance : elem.visuals.array[i]).effectDef.name);
				}

				add(elem.effectOnImpact.name);
				add(elem.effectOnDeath.name);
				add(elem.effectEmitted.name);
			}

			return children;
		}

		void add_place(const placement& place, const std::string& effect, std::unordered_set<std::string>& seen)
		{
			const auto* asset = seen.insert(effect).second ? iw7::find_asset<FxEffectDef>(ASSET_TYPE_FX, effect.data()) : nullptr;
			if (!asset)
			{
				return;
			}

			places[effect].push_back(place);
			for (const auto& child : find_children(asset))
			{
				add_place(place, child, seen);
			}
		}

		void collect_places(const std::vector<placement>& placements)
		{
			for (const auto& place : placements)
			{
				std::unordered_set<std::string> seen;
				add_place(place, place.effect, seen);
			}
		}

		int effect_size(const target::FxEffectDef* effect, const std::vector<target::FxElemDef>& elems)
		{
			auto size = sizeof(target::FxEffectDef) + std::strlen(effect->name) + 1;
			for (const auto& elem : elems)
			{
				size += sizeof(target::FxElemDef);
				size += (elem.velIntervalCount + 1) * sizeof(target::FxElemVelStateSample);
				size += (elem.visStateIntervalCount + 1) * sizeof(target::FxElemVisStateSample);
				size += elem.elemType == target::FX_ELEM_TYPE_DECAL ? elem.visualCount * sizeof(target::FxElemMarkVisuals)
					: elem.visualCount > 1 ? elem.visualCount * sizeof(target::FxElemVisuals) : 0;
				size += extended_size(elem);
			}

			return static_cast<int>(size);
		}

		light_match find_light(const FxEffectDef* asset, const FxElemDef* elem)
		{
			const auto found = places.find(asset->name);
			const auto placed = lighting && found != places.end() && is_sprite(static_cast<FxElemType>(elem->elemType)) && elem->visSamples && elem->velSamples;
			return placed ? lighting->match(elem, found->second) : light_match{ambient_light_scale, 0.0f};
		}

		int effect_flags(const std::vector<target::FxElemDef>& elems)
		{
			auto flags = 0;
			for (const auto& elem : elems)
			{
				flags |= elem.elemLitType == target::FX_ELEM_LIT_TYPE_LIGHTGRID_SPAWN_SINGLE ? target::FX_EFFECT_NEEDS_LIGHT_GRID_LIGHTING_AT_SPAWN : 0;
				flags |= elem.flags2 & target::FX_ELEM2_USE_EMISSIVE_DRAW ? target::FX_EFFECT_NEEDS_EMISSIVE_DRAW : 0;
				flags |= (elem.flags & target::FX_ELEM_RUN_MASK) == target::FX_ELEM_RUN_RELATIVE_TO_CAMERA ? target::FX_EFFECT_HAS_CAMERA_RELATIVE_ELEM : 0;
			}

			return flags;
		}

		void dump_effect(const FxEffectDef* asset)
		{
			utils::memory::allocator allocator;
			std::vector<target::FxElemDef> elems;
			int counts[3]{};
			const int source_counts[3]{asset->elemDefCountLooping, asset->elemDefCountOneShot, asset->elemDefCountEmission};
			auto index = 0;
			for (auto kind = 0; kind < 3; kind++)
			{
				for (auto i = 0; asset->elemDefs && i < source_counts[kind]; i++, index++)
				{
					const auto* elem = &asset->elemDefs[index];
					const auto light = find_light(asset, elem);
					const auto converted = convert_element({asset, elem, index, light.scale, light.level, allocator}, kind == 0);
					counts[kind] += static_cast<int>(converted.size());
					elems.insert(elems.end(), converted.begin(), converted.end());
				}
			}

			target::FxEffectDef effect{};
			effect.name = allocator.duplicate_string(names.at(asset->name));
			effect.flags = effect_flags(elems);
			effect.msecLoopingLife = counts[0] ? asset->msecLoopingLife : 0;
			effect.elemDefCountLooping = counts[0];
			effect.elemDefCountOneShot = counts[1];
			effect.elemDefCountEmission = counts[2];
			effect.occlusionQueryDepthBias = asset->occlusionQueryDepthBias;
			effect.occlusionQueryFadeIn = asset->occlusionQueryFadeIn;
			effect.occlusionQueryFadeOut = asset->occlusionQueryFadeOut;
			effect.occlusionQueryScaleRange = {asset->occlusionQueryScaleRange.base, asset->occlusionQueryScaleRange.amplitude};
			if (effect.occlusionQueryScaleRange.base == 0.0f && effect.occlusionQueryScaleRange.amplitude == 0.0f)
			{
				effect.occlusionQueryScaleRange.base = 1.0f; // scales the sprite (0x1402D9120)
			}

			effect.elemDefs = elems.data();
			effect.totalSize = effect_size(&effect, elems);
			target::fx_effect_def::dump(&effect);
			add_csv_row("fx", effect.name);
		}

		std::vector<effect_name> placed_effects(const std::vector<placement>& placements)
		{
			std::set<std::string> used;
			for (const auto& place : placements)
			{
				used.insert(place.effect);
			}

			std::vector<effect_name> result;
			for (const auto& name : used)
			{
				if (const auto converted = use(name.data()); !converted.empty())
				{
					result.push_back({name, converted});
				}
				else
				{
					ZONETOOL_WARNING("placed effect \"%s\" is not loaded", name.data());
				}
			}

			return result;
		}
	}

	std::string use(const FxEffectDef* asset)
	{
		return asset ? use(asset->name) : "";
	}

	std::string use(const char* name)
	{
		const auto* asset = iw7::probe::name(name) ? iw7::find_asset<FxEffectDef>(ASSET_TYPE_FX, name) : nullptr;
		if (!asset)
		{
			return "";
		}

		const auto [entry, added] = names.try_emplace(asset->name, make_name(asset->name));
		if (added)
		{
			waiting.push_back(asset);
		}

		return entry->second;
	}

	void dump(const map_source& source)
	{
		if (!source.map_ents)
		{
			return;
		}

		const auto placements = read_placements(source);
		collect_places(placements);
		collect_places(read_scene_placements(source));
		if (source.gfx_world)
		{
			lighting = std::make_unique<sprite_light>(source.gfx_world);
			material::set_effect_world(source.map, source.gfx_world);
		}

		write_createfx(source, placements, placed_effects(placements));
		finish();
	}

	void finish()
	{
		auto count = 0;
		while (!waiting.empty())
		{
			const auto* asset = waiting.front();
			waiting.pop_front();
			dump_effect(asset);
			count++;
		}

		ZONETOOL_INFO("effects: %d converted", count);
	}

	void clear()
	{
		names.clear();
		waiting.clear();
		places.clear();
		lighting.reset();
	}
}
