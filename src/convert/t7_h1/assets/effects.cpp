#include <std_include.hpp>
#include "effects.hpp"
#include "effects/createfx.hpp"
#include "effects/element.hpp"
#include "effects/sprite_light.hpp"
#include "material.hpp"
#include "sound.hpp"

#include <t7_iw7/probe.hpp>
#include <t7_iw7/assets/sound.hpp>
#include <h1/assets/fxeffectdef.hpp>

namespace zonetool::t7::converter::h1::effects
{
	namespace
	{
		constexpr auto max_name_length = 63u; // 0x14020CF10
		constexpr auto max_elements = 64; // 0x1402FC0CC

		std::map<effect_key, std::string> names;
		std::deque<std::pair<const FxEffectDef*, effect_variant>> waiting;
		std::map<effect_key, std::vector<placement>> places; // children included
		std::unordered_set<std::string> carried_loops;
		std::unique_ptr<sprite_light> lighting;

		std::string make_name(const std::string& effect, const effect_variant& variant) // start and hash of a long name
		{
			const auto source = effect + (variant.underwater ? "_in_water" : "") + (variant.friendly ? "_friendly" : "")
				+ (variant.size_percent != 100 ? std::format("_x{}", variant.size_percent) : "") + (variant.light_step ? std::format("_light{}", variant.light_step) : "");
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

		std::span<const FxElemDef> elements(const FxEffectDef* asset)
		{
			return {asset->elemDefs, static_cast<std::size_t>(element_count(asset))};
		}

		std::vector<effect_key> find_children(const FxEffectDef* asset, const effect_variant& variant)
		{
			std::vector<effect_key> children;
			const auto add = [&](const char* name, const effect_variant& child)
			{
				if (iw7::probe::name(name))
				{
					children.push_back({name, child});
				}
			};

			for (const auto& elem : elements(asset))
			{
				if (!is_played(&elem, variant))
				{
					continue;
				}

				for (auto i = 0; elem.elemType == FX_ELEM_TYPE_RUNNER && i < elem.visualCount; i++)
				{
					add((elem.visualCount == 1 ? elem.visuals.instance : elem.visuals.array[i]).effectDef.name, whole_size(variant));
				}

				add(elem.effectOnImpact.name, whole_size(variant));
				add(elem.effectOnDeath.name, whole_size(variant));
				add(elem.effectEmitted.name, child_variant(&elem, variant));
				add(elem.effectAttached.name, child_variant(&elem, variant));
			}

			return children;
		}

		const FxEffectDef* find_effect(const char* name)
		{
			return iw7::probe::name(name) ? iw7::find_asset<FxEffectDef>(ASSET_TYPE_FX, name) : nullptr;
		}

		void collect_flags(const FxEffectDef* asset, int& flags, std::unordered_set<const FxEffectDef*>& seen)
		{
			if (!asset || !seen.insert(asset).second)
			{
				return;
			}

			for (const auto& elem : elements(asset))
			{
				flags |= elem.extraFlags;
			}

			for (const auto& underwater : {false, true})
			{
				for (const auto& friendly : {false, true})
				{
					for (const auto& child : find_children(asset, {underwater, friendly}))
					{
						collect_flags(find_effect(child.name.data()), flags, seen);
					}
				}
			}
		}

		effect_variant find_variant(const FxEffectDef* asset, const effect_variant& wanted) // the plain one when the effect makes no difference
		{
			if (!wanted.underwater && !wanted.friendly)
			{
				return wanted;
			}

			auto flags = 0;
			std::unordered_set<const FxEffectDef*> seen;
			collect_flags(asset, flags, seen);
			auto result = wanted;
			result.underwater &= (flags & (FX_ELEM_UNDERWATER | FX_ELEM_ABOVE_WATER)) != 0;
			result.friendly &= (flags & (FX_ELEM_DRAW_FOR_FRIENDS | FX_ELEM_DRAW_FOR_ENEMIES)) != 0;
			return result;
		}

		void add_place(const placement& place, const effect_key& effect, std::set<effect_key>& seen)
		{
			const auto* asset = find_effect(effect.name.data());
			if (!asset || !seen.insert(effect).second)
			{
				return;
			}

			places[{effect.name, find_variant(asset, effect.variant)}].push_back(place);
			for (const auto& child : find_children(asset, effect.variant))
			{
				add_place(place, child, seen);
			}
		}

		void collect_places(const std::vector<placement>& placements)
		{
			for (const auto& place : placements)
			{
				std::set<effect_key> seen;
				add_place(place, {place.effect, place.variant}, seen);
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

		bool is_lit_sprite(const FxElemDef* elem)
		{
			return is_sprite(static_cast<FxElemType>(elem->elemType)) && elem->visSamples && elem->velSamples;
		}

		void find_lit_sprites(const FxEffectDef* asset, const effect_variant& variant, std::vector<const FxElemDef*>& sprites, std::set<effect_key>& seen)
		{
			if (!asset || !seen.insert({asset->name, variant}).second)
			{
				return;
			}

			for (const auto& elem : elements(asset))
			{
				if (is_played(&elem, variant) && is_lit_sprite(&elem))
				{
					sprites.push_back(&elem);
				}
			}

			for (const auto& child : find_children(asset, variant))
			{
				find_lit_sprites(find_effect(child.name.data()), child.variant, sprites, seen);
			}
		}

		void split_by_light(std::vector<placement>& placements) // one scale cannot serve a place at a lamp and one in the open
		{
			std::map<effect_key, std::vector<placement*>> groups;
			for (auto& place : placements)
			{
				groups[{place.effect, place.variant}].push_back(&place);
			}

			for (const auto& [key, members] : groups)
			{
				std::vector<const FxElemDef*> sprites;
				std::set<effect_key> seen;
				find_lit_sprites(find_effect(key.name.data()), key.variant, sprites, seen);

				std::vector<placement> all;
				std::ranges::transform(members, std::back_inserter(all), [](const placement* place) { return *place; });
				std::vector<float> steps(members.size());
				for (const auto* sprite : members.size() > 1 ? sprites : std::vector<const FxElemDef*>{})
				{
					const auto mean = lighting->match(sprite, all).scale;
					for (std::size_t i = 0; i < all.size(); i++)
					{
						const auto step = std::log2(lighting->match(sprite, {all[i]}).scale / mean);
						steps[i] = std::abs(step) > std::abs(steps[i]) ? step : steps[i];
					}
				}

				for (std::size_t i = 0; i < members.size(); i++)
				{
					members[i]->variant.light_step = static_cast<int>(steps[i]); // less than twice or half stays together
				}

				std::vector<placement> kept;
				std::ranges::copy_if(all, std::back_inserter(kept), [&](const placement& place) { return !static_cast<int>(steps[&place - all.data()]); });
				if (kept.size() == all.size())
				{
					continue;
				}

				auto change = 1.0f;
				for (const auto* sprite : kept.empty() ? std::vector<const FxElemDef*>{} : sprites)
				{
					const auto factor = lighting->match(sprite, kept).scale / lighting->match(sprite, all).scale;
					change = std::abs(std::log2(factor)) > std::abs(std::log2(change)) ? factor : change;
				}

				ZONETOOL_INFO("effect \"%s\": %zu of %zu places get their own light scale, the scale of the others changes by %.3f at most", key.name.data(),
					all.size() - kept.size(), all.size(), change);
			}
		}

		light_match find_light(const FxEffectDef* asset, const effect_variant& variant, const FxElemDef* elem)
		{
			const auto found = places.find({asset->name, variant});
			const auto placed = lighting && found != places.end() && is_lit_sprite(elem);
			return placed ? lighting->match(elem, found->second) : light_match{ambient_light_scale, 0.0f, 1.0f};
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

		int copies_of_bursts(const FxEffectDef* asset)
		{
			constexpr auto most_copies = 8;
			auto count = 0, bursts = 0;
			for (const auto& elem : elements(asset))
			{
				const auto looping = &elem - asset->elemDefs < asset->elemDefCountLooping;
				count += 1 + (iw7::probe::name(elem.spawnSound.sound) ? 1 : 0) + (iw7::probe::name(elem.followSound.sound) ? 1 : 0);
				bursts += looping && elem.spawn.looping.spawnCount.base > 1 ? 1 : 0;
			}

			return bursts ? std::clamp((max_elements - count) / bursts, 1, most_copies) : 1;
		}

		void dump_effect(const FxEffectDef* asset, const effect_variant& variant)
		{
			utils::memory::allocator allocator;
			std::vector<target::FxElemDef> elems;
			int counts[3]{};
			const int source_counts[3]{asset->elemDefCountLooping, asset->elemDefCountOneShot, asset->elemDefCountEmission};
			const auto copies = copies_of_bursts(asset);
			auto index = 0;
			for (auto kind = 0; kind < 3; kind++)
			{
				for (auto i = 0; asset->elemDefs && i < source_counts[kind]; i++, index++)
				{
					const auto* elem = &asset->elemDefs[index];
					if (!is_played(elem, variant))
					{
						continue;
					}

					const auto light = find_light(asset, variant, elem);
					if (light.worst > 2.0f)
					{
						ZONETOOL_INFO("effect \"%s\": the light of element %d is up to %.1f times that of BO3 (%g), at %.0f %.0f %.0f, scale %g for %zu places", asset->name, index,
							light.worst, light.worst_level, light.worst_place[0], light.worst_place[1], light.worst_place[2], light.scale, places.at({asset->name, variant}).size());
					}

					const auto converted = convert_element({asset, elem, index, light.scale, light.level, variant, copies, allocator}, kind == 0);
					counts[kind] += static_cast<int>(converted.size());
					elems.insert(elems.end(), converted.begin(), converted.end());
				}
			}

			if (iw7::probe::name(asset->loopedSound.sound) && iw7::sound::find(asset->loopedSound.sound) && !places.contains({asset->name, variant}) && !carried_loops.contains(asset->name))
			{
				ZONETOOL_WARNING("effect \"%s\": its looped sound \"%s\" plays only where the map places it", asset->name, asset->loopedSound.sound);
			}

			if (elems.size() > max_elements)
			{
				ZONETOOL_ERROR("effect \"%s\": %zu elements, H1 has %d", asset->name, elems.size(), max_elements);
			}

			target::FxEffectDef effect{};
			effect.name = allocator.duplicate_string(names.at({asset->name, variant}));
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

		void find_loops(const FxEffectDef* asset, const effect_variant& variant, std::set<std::string>& aliases, std::unordered_set<const FxEffectDef*>& seen)
		{
			constexpr auto endless = std::numeric_limits<int>::max();
			if (!asset || asset->msecLoopingLife != endless || !seen.insert(asset).second)
			{
				return;
			}

			const auto add = [&](const char* alias) // BO3 plays it again in each frame (0x1414F6080, 0x141507670)
			{
				const auto played = iw7::probe::name(alias) ? sound::use(alias, true) : std::nullopt;
				if (played)
				{
					aliases.insert(played->name);
				}
			};

			add(asset->loopedSound.sound);
			for (const auto& elem : elements(asset).first(asset->elemDefs ? asset->elemDefCountLooping : 0))
			{
				if (!is_played(&elem, variant))
				{
					continue;
				}

				if (is_always_there(&elem))
				{
					add(elem.followSound.sound);
				}

				for (auto i = 0; elem.elemType == FX_ELEM_TYPE_RUNNER && i < elem.visualCount; i++)
				{
					find_loops(find_effect((elem.visualCount == 1 ? elem.visuals.instance : elem.visuals.array[i]).effectDef.name), variant, aliases, seen);
				}
			}
		}

		std::vector<effect_name> placed_effects(const std::vector<placement>& placements)
		{
			std::set<effect_key> used;
			for (const auto& place : placements)
			{
				used.insert({place.effect, place.variant});
			}

			std::vector<effect_name> result;
			for (const auto& key : used)
			{
				if (const auto converted = use(key.name.data(), key.variant); !converted.empty())
				{
					std::set<std::string> loops;
					std::unordered_set<const FxEffectDef*> seen;
					find_loops(find_effect(key.name.data()), key.variant, loops, seen);
					result.push_back({key, converted, {loops.begin(), loops.end()}});
				}
				else
				{
					ZONETOOL_WARNING("placed effect \"%s\" is not loaded", key.name.data());
				}
			}

			return result;
		}
	}

	std::string use(const FxEffectDef* asset, const effect_variant& variant)
	{
		return asset ? use(asset->name, variant) : "";
	}

	std::string use(const char* name, const effect_variant& variant)
	{
		const auto* asset = find_effect(name);
		if (!asset)
		{
			return "";
		}

		const auto found = find_variant(asset, variant);
		const auto [entry, added] = names.try_emplace({asset->name, found}, make_name(asset->name, found));
		if (added)
		{
			waiting.emplace_back(asset, found);
		}

		return entry->second;
	}

	effect_loop use_loop(const FxEffectDef* asset)
	{
		constexpr auto endless = std::numeric_limits<int>::max();
		if (!asset || !asset->msecLoopingLife || !iw7::probe::name(asset->loopedSound.sound))
		{
			return {};
		}

		carried_loops.insert(asset->name);
		const auto played = sound::use(asset->loopedSound.sound, true);
		return {played ? played->name : "", asset->msecLoopingLife == endless ? 0.0f : static_cast<float>(asset->msecLoopingLife) * 0.001f};
	}

	void dump(const map_source& source)
	{
		if (!source.map_ents)
		{
			return;
		}

		auto placements = read_placements(source);
		if (source.gfx_world)
		{
			lighting = std::make_unique<sprite_light>(source);
			material::set_effect_world(source.map, source.gfx_world);
			split_by_light(placements);
		}

		collect_places(placements);
		collect_places(read_scene_placements(source));

		write_createfx(source, placements, placed_effects(placements));
		finish();
	}

	void finish()
	{
		auto count = 0;
		while (!waiting.empty())
		{
			const auto [asset, variant] = waiting.front();
			waiting.pop_front();
			dump_effect(asset, variant);
			count++;
		}

		ZONETOOL_INFO("effects: %d converted", count);
	}

	void clear()
	{
		names.clear();
		waiting.clear();
		places.clear();
		carried_loops.clear();
		lighting.reset();
	}
}
