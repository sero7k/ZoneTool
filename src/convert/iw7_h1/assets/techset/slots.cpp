#include <std_include.hpp>

#include "../../include.hpp"
#include "effect_techset.hpp"
#include "shader_stage.hpp"
#include "slots.hpp"

namespace zonetool::iw7::converter::h1::techset::native
{
	namespace
	{
		namespace target = zonetool::h1;

		std::int32_t first_lit_slot(const MaterialTechniqueSet* asset, const std::int32_t begin)
		{
			for (auto slot = begin + TECHNIQUE_LIT; slot < begin + TECHNIQUE_THERMAL; slot++)
			{
				if (find_technique(asset, slot))
				{
					return slot;
				}
			}

			return -1;
		}

		bool refracts_scene(const MaterialPass& pass)
		{
			auto reads_scene = false;
			auto reflects = false;
			for (const auto& [group, arg] : collect_args(pass, MTL_SHADER_STAGE_PS))
			{
				reads_scene |= arg.type == MTL_ARG_CODE_TEXTURE && arg.u.codeSampler == TEXTURE_SRC_CODE_RESOLVED_SCENE;
				reflects |= arg.type == MTL_ARG_CODE_CONST && arg.u.codeConst.index == CONST_SRC_CODE_SCREEN_SPACE_REFLECTION_FADE;
			}

			return reads_scene && !reflects;
		}

		bool refracts_scene(const MaterialTechnique* technique)
		{
			return technique && std::ranges::any_of(std::span(technique->passArray, technique->hdr.passCount), [](const MaterialPass& pass)
			{
				return refracts_scene(pass);
			});
		}
	}

	const MaterialTechnique* find_technique(const MaterialTechniqueSet* asset, const std::int32_t slot)
	{
		if (slot < 0 || slot >= TECHNIQUE_COUNT)
		{
			return nullptr;
		}

		const auto word = slot >> 6;
		const auto bit = 1ull << (slot & TECHNIQUE_MASK);
		if (!(asset->techniqueMask[word] & bit))
		{
			return nullptr;
		}

		auto index = std::popcount(asset->techniqueMask[word] & (bit - 1));
		for (auto i = 0; i < word; i++)
		{
			index += std::popcount(asset->techniqueMask[i]);
		}

		return asset->techniques[index];
	}

	bool is_lit_slot(const std::int32_t h1_slot)
	{
		const auto slot = h1_slot % target::TECHNIQUE_INSTANCED_BEGIN;
		return slot >= target::TECHNIQUE_LIT && slot <= target::TECHNIQUE_LIT_SUN_DYNAMIC_BRANCHING_DFOG;
	}

	bool refracts_scene(const MaterialTechniqueSet* asset)
	{
		return get_effect_type(asset) == effect_type::none && refracts_scene(find_technique(asset, first_lit_slot(asset, 0)));
	}

	bool is_refracting_effect(const MaterialTechniqueSet* asset)
	{
		return get_effect_type(asset) != effect_type::none && refracts_scene(find_technique(asset, find_effect_slot(asset, target::TECHNIQUE_EMISSIVE)));
	}

	std::optional<light_type> get_light_type(const std::int32_t h1_slot)
	{
		switch (h1_slot % target::TECHNIQUE_INSTANCED_BEGIN)
		{
		case target::TECHNIQUE_LIGHT_OMNI:
		case target::TECHNIQUE_LIGHT_OMNI_DFOG:
			return light_type::omni;
		case target::TECHNIQUE_LIGHT_SPOT:
		case target::TECHNIQUE_LIGHT_SPOT_DFOG:
			return light_type::spot;
		case target::TECHNIQUE_LIGHT_SPOT_SHADOW:
		case target::TECHNIQUE_LIGHT_SPOT_SHADOW_CUCOLORIS:
		case target::TECHNIQUE_LIGHT_SPOT_SHADOW_DFOG:
		case target::TECHNIQUE_LIGHT_SPOT_SHADOW_CUCOLORIS_DFOG:
			return light_type::spot_shadow;
		default:
			return {};
		}
	}

	std::optional<velocity_type> get_velocity_type(const std::int32_t h1_slot)
	{
		switch (h1_slot % target::TECHNIQUE_INSTANCED_BEGIN)
		{
		case target::TECHNIQUE_ZPREPASS_VELOCITY_RIGID:
		case target::TECHNIQUE_VELOCITY_RIGID:
			return velocity_type::rigid;
		case target::TECHNIQUE_ZPREPASS_VELOCITY_SKINNED:
		case target::TECHNIQUE_VELOCITY_SKINNED:
			return velocity_type::skinned;
		default:
			return {};
		}
	}

	std::int32_t find_source_slot(const MaterialTechniqueSet* asset, const std::int32_t h1_slot)
	{
		if (get_effect_type(asset) != effect_type::none)
		{
			return find_effect_slot(asset, h1_slot);
		}

		auto begin = 0;
		if (h1_slot >= target::TECHNIQUE_NO_DISPLACEMENT_BEGIN)
		{
			begin = TECHNIQUE_NO_DISPLACEMENT_DEPTH_PREPASS;
		}
		else if (h1_slot >= target::TECHNIQUE_INSTANCED_BEGIN)
		{
			return -1;
		}

		if (is_lit_slot(h1_slot) || get_light_type(h1_slot))
		{
			return first_lit_slot(asset, begin);
		}

		auto slot = -1;
		switch (h1_slot % target::TECHNIQUE_INSTANCED_BEGIN)
		{
		case target::TECHNIQUE_ZPREPASS:
		case target::TECHNIQUE_ZPREPASS_VELOCITY_RIGID:
		case target::TECHNIQUE_ZPREPASS_VELOCITY_SKINNED:
		case target::TECHNIQUE_VELOCITY_RIGID:
		case target::TECHNIQUE_VELOCITY_SKINNED:
			slot = TECHNIQUE_DEPTH_PREPASS;
			break;
		case target::TECHNIQUE_BUILD_SHADOWMAP_DEPTH:
			slot = TECHNIQUE_BUILD_SHADOWMAP_DEPTH;
			break;
		case target::TECHNIQUE_BUILD_SHADOWMAP_COLOR:
			slot = TECHNIQUE_BUILD_SHADOWMAP_COLOR;
			break;
		case target::TECHNIQUE_UNLIT:
			slot = TECHNIQUE_UNLIT;
			break;
		case target::TECHNIQUE_EMISSIVE:
		case target::TECHNIQUE_EMISSIVE_DFOG:
		case target::TECHNIQUE_EMISSIVE_SHADOW:
		case target::TECHNIQUE_EMISSIVE_SHADOW_DFOG:
			if (refracts_scene(asset))
			{
				return first_lit_slot(asset, begin);
			}

			slot = TECHNIQUE_EMISSIVE;
			break;
		case target::TECHNIQUE_THERMAL:
			slot = TECHNIQUE_THERMAL;
			break;
		default:
			return -1;
		}

		return find_technique(asset, begin + slot) ? begin + slot : -1;
	}
}
