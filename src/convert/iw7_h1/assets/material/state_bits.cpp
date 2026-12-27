#include <std_include.hpp>

#include "../../include.hpp"
#include "../techset/native.hpp"
#include "state_bits.hpp"

namespace zonetool::iw7::converter::h1::material
{
	namespace
	{
		namespace target = zonetool::h1;

		bool is_lit_slot(const std::int32_t h1_slot)
		{
			const auto base = h1_slot % target::TECHNIQUE_INSTANCED_BEGIN;
			return base >= target::TECHNIQUE_LIT && base <= target::TECHNIQUE_LIT_SUN_DYNAMIC_BRANCHING_DFOG;
		}

		std::uint32_t convert_depth_test(const std::uint32_t state)
		{
			if (state & GFXS1_DEPTHTEST_DISABLE)
			{
				return target::GFXS1_DEPTHTEST_DISABLE;
			}

			switch (state & GFXS1_DEPTHTEST_MASK)
			{
			case GFXS1_DEPTHTEST_GREATEQUAL:
				return target::GFXS1_DEPTHTEST_GREATEQUAL;
			case GFXS1_DEPTHTEST_EQUAL:
				return target::GFXS1_DEPTHTEST_EQUAL;
			case GFXS1_DEPTHTEST_LESSEQUAL:
				return target::GFXS1_DEPTHTEST_LESSEQUAL;
			default:
				return target::GFXS1_DEPTHTEST_ALWAYS;
			}
		}

		std::uint32_t blend_mask()
		{
			return target::GFXS3_BLEND_RGB_MASK | target::GFXS3_BLEND_ALPHA_MASK | target::GFXS3_BLEND_COLORWRITE_MASK;
		}

		std::uint32_t replace_blend()
		{
			return (target::GFXS_BLEND_ONE << target::GFXS3_SRCBLEND_RGB_SHIFT) | (target::GFXS_BLEND_ZERO << target::GFXS3_DSTBLEND_RGB_SHIFT)
				| (target::GFXS_BLEND_ONE << target::GFXS3_SRCBLEND_ALPHA_SHIFT) | (target::GFXS_BLEND_ZERO << target::GFXS3_DSTBLEND_ALPHA_SHIFT);
		}

		load_bits convert_load_bits(const GfxStateBits& source)
		{
			const auto* bits = source.loadBits;
			const auto stencil_reference = (bits[0] & GFXS0_STENCIL_REF_MASK) >> GFXS0_STENCIL_REF_SHIFT;

			load_bits result{};
			result[0] = bits[0] & ~(GFXS0_DEPTHCLIP_DISABLE | GFXS0_STENCIL_REF_MASK);
			result[1] = (bits[1] & ~(GFXS1_DEPTHTEST_DISABLE | GFXS1_DEPTHTEST_MASK)) | convert_depth_test(bits[1]);
			result[2] = (stencil_reference << target::GFXS2_STENCIL_REF_SHIFT) | 0xFFFF;
			result[3] = bits[2] ? bits[2] & (blend_mask() | target::GFXS3_DEPTHWRITE_OPAQUE) : replace_blend();
			return result;
		}

		load_bits make_light_state(const load_bits& lit)
		{
			load_bits result{};
			result[0] = lit[0];
			result[1] = target::GFXS1_DEPTHTEST_LESSEQUAL | target::GFXS1_POLYGON_OFFSET_2;
			result[2] = 0xFFFF;
			result[3] = (target::GFXS_BLEND_ONE << target::GFXS3_SRCBLEND_RGB_SHIFT) | (target::GFXS_BLEND_ONE << target::GFXS3_DSTBLEND_RGB_SHIFT)
				| (target::GFXS_BLENDOP_ADD << target::GFXS3_BLENDOP_RGB_SHIFT) | (target::GFXS_BLEND_ONE << target::GFXS3_SRCBLEND_ALPHA_SHIFT)
				| (target::GFXS_BLEND_ZERO << target::GFXS3_DSTBLEND_ALPHA_SHIFT) | target::GFXS3_BLEND_COLORWRITE_MASK;
			return result;
		}

		load_bits make_velocity_state(const load_bits& prepass, const bool writes_depth)
		{
			load_bits result{};
			result[0] = prepass[0];
			result[1] = target::GFXS1_DEPTHTEST_LESSEQUAL | target::GFXS1_STENCIL_FRONT_ENABLE | target::GFXS1_STENCILFUNC_FRONTBACK_MASK
				| (target::GFXS_STENCILOP_REPLACE << target::GFXS1_STENCIL_FRONT_PASS_SHIFT) | (target::GFXS_STENCILOP_REPLACE << target::GFXS1_STENCIL_FRONT_FAIL_SHIFT)
				| (prepass[1] & target::GFXS1_POLYGON_OFFSET_MASK) | (writes_depth ? target::GFXS1_DEPTHWRITE : 0);
			result[2] = target::GFXS2_STENCIL_REF_BIT_2 | 0xFFFF;
			result[3] = replace_blend() | (writes_depth ? target::GFXS3_BLEND_COLORWRITE_R | target::GFXS3_BLEND_COLORWRITE_G : target::GFXS3_BLEND_COLORWRITE_MASK);
			return result;
		}

		std::optional<load_bits> find_state(const Material* asset, const std::int32_t h1_slot, const std::uint32_t pass)
		{
			const auto iw7_slot = techset::native::source_slot(asset->techniqueSet, h1_slot);
			if (iw7_slot < 0 || asset->stateBitsEntry[iw7_slot] == 0xFF || asset->stateBitsEntry[iw7_slot] + pass >= asset->stateBitsCount)
			{
				return {};
			}

			auto state = convert_load_bits(asset->stateBitsTable[asset->stateBitsEntry[iw7_slot] + pass]);
			if (techset::native::is_light_slot(h1_slot))
			{
				return make_light_state(state);
			}

			if (techset::native::is_velocity_slot(h1_slot))
			{
				return make_velocity_state(state, h1_slot % target::TECHNIQUE_INSTANCED_BEGIN < target::TECHNIQUE_UNLIT);
			}

			if (is_lit_slot(h1_slot) && (state[1] & target::GFXS1_DEPTHTEST_MASK) == target::GFXS1_DEPTHTEST_EQUAL)
			{
				state[1] = (state[1] & ~target::GFXS1_DEPTHTEST_MASK) | target::GFXS1_DEPTHTEST_LESSEQUAL;
			}

			return state;
		}

		std::array<std::uint64_t, target::GFX_DEPTH_STENCIL_MODE_COUNT> depth_stencil_states(const load_bits& state) // sub_14060B200
		{
			const auto base = state[1] & ~target::GFXS1_POLYGON_OFFSET_MASK;
			const auto depth = base & 0xBF;
			const auto stencil_masks = state[2] != 0xFFFF ? state[2] & 0xFFFF : 0x0909;
			const auto stencil_pass_mask = (7u << target::GFXS1_STENCIL_FRONT_PASS_SHIFT) | (7u << target::GFXS1_STENCIL_BACK_PASS_SHIFT);
			const auto stencil_replace = (3u << target::GFXS1_STENCIL_FRONT_PASS_SHIFT) | (3u << target::GFXS1_STENCIL_BACK_PASS_SHIFT);
			const auto cached_spot = ((base | target::GFXS1_STENCIL_FRONT_ENABLE | target::GFXS1_DEPTHWRITE | target::GFXS1_STENCILFUNC_FRONTBACK_MASK)
				& ~stencil_pass_mask) | stencil_replace;

			const std::array<std::pair<std::uint32_t, std::uint32_t>, target::GFX_DEPTH_STENCIL_MODE_COUNT> states
			{{
				{stencil_masks, base},
				{0x1010, depth | 0xE02E0240},
				{0x0404, base},
				{0x0202, depth | 0xE02E0241},
				{0x1212, depth | 0xE02E0241},
				{0x0909, base | target::GFXS1_DEPTHWRITE},
				{0x1010, depth | 0xE02E0241},
				{0xFFFF, cached_spot},
				{0xFFFF, cached_spot & ~target::GFXS1_DEPTHTEST_MASK},
				{0xFFFF, base},
			}};

			std::array<std::uint64_t, target::GFX_DEPTH_STENCIL_MODE_COUNT> result{};
			for (auto i = 0u; i < result.size(); i++)
			{
				result[i] = (static_cast<std::uint64_t>(states[i].first) << 32) | states[i].second;
			}

			return result;
		}

		std::uint8_t rasterizer_state(const load_bits& state)
		{
			return static_cast<std::uint8_t>(((state[0] & target::GFXS0_CULL_MASK) >> 3) | ((state[1] & target::GFXS1_POLYGON_OFFSET_MASK) >> 2)
				| ((state[0] & target::GFXS0_POLYMODE_LINE) >> 1) | ((state[0] & target::GFXS0_ATEST_MASK) << 4)
				| ((state[0] & target::GFXS0_GAMMAWRITE) << 1));
		}
	}

	const load_bits* state_table::find(const std::int32_t h1_slot) const
	{
		const auto entry = this->entries[h1_slot];
		return entry == 0xFF ? nullptr : &this->states[entry];
	}

	load_bits default_state()
	{
		return {target::GFXS0_ATEST_DISABLE | target::GFXS0_CULL_BACK, target::GFXS1_DEPTHTEST_LESSEQUAL, 0xFFFF, replace_blend()};
	}

	bool is_solid(const load_bits& state)
	{
		return (state[0] & target::GFXS0_ATEST_DISABLE) && (state[1] & target::GFXS1_DEPTHWRITE) && !(state[1] & target::GFXS1_POLYGON_OFFSET_MASK);
	}

	bool is_free_decal(const Material* asset)
	{
		const auto state = find_state(asset, target::TECHNIQUE_LIT, 0);
		return asset->cameraRegion == CAMERA_REGION_LIT_DECAL && state && !((*state)[1] & (target::GFXS1_POLYGON_OFFSET_MASK | target::GFXS1_DEPTHWRITE));
	}

	state_table convert_states(const Material* asset, const zonetool::h1::MaterialTechniqueSet* techset)
	{
		state_table result{};
		result.entries.fill(0xFF);

		std::map<std::vector<load_bits>, std::uint8_t> runs;
		for (auto slot = 0; slot < target::TECHNIQUE_COUNT; slot++)
		{
			const auto* technique = techset->techniques[slot];
			if (!technique)
			{
				continue;
			}

			std::vector<load_bits> run;
			for (auto pass = 0u; pass < technique->hdr.passCount; pass++)
			{
				if (const auto state = find_state(asset, slot, pass))
				{
					run.emplace_back(*state);
				}
			}

			if (run.empty() || run.size() != technique->hdr.passCount)
			{
				ZONETOOL_WARNING("Material \"%s\" has no IW7 state for technique %d of \"%s\"", asset->name, slot, techset->name);
				continue;
			}

			const auto [entry, inserted] = runs.try_emplace(run, static_cast<std::uint8_t>(result.states.size()));
			if (inserted)
			{
				result.states.insert(result.states.end(), run.begin(), run.end());
			}

			result.entries[slot] = entry->second;
		}

		return result;
	}

	void dump_statebits_map(const std::string& techset, const std::string& material, const std::vector<load_bits>& states)
	{
		ordered_json data = ordered_json::array();
		for (const auto& state : states)
		{
			ordered_json entry;
			entry["loadBits"] = state;
			entry["depthStencilStateBits"] = depth_stencil_states(state);
			for (auto i = 0u; i < 3; i++)
			{
				entry["blendStateBits"][i] = state[3 + i] & blend_mask();
			}

			entry["rasterizerState"] = rasterizer_state(state);
			data.push_back(entry);
		}

		auto file_name = material;
		std::ranges::replace(file_name, '*', '_');
		write_file(std::format("techsets\\state\\{}\\{}.statebitsmap", techset, file_name), data.dump(4));
	}
}
