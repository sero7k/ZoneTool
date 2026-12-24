#include <std_include.hpp>
#include "techset_features.hpp"

namespace zonetool::t10::converter::sat
{
	techset_features estimate_techset_features(const Material& material, const material_slots& slots)
	{
		techset_features features{6};
		const auto global = slots.constants.find(0x08);
		const auto layer = slots.constants.find(0x67);
		if (global == slots.constants.end() || layer == slots.constants.end())
		{
			return features;
		}

		const auto is_plain = !(layer->second[0] & 0x400);
		const auto is_single_layer = !slots.constants.contains(0x71);
		if (is_plain && is_single_layer && material.unknown10 & MATERIAL_UNKNOWN10_MODEL && !(material.unknown10 & 0x4000000))
		{
			features.unknown72 = 2;
			features.global_flags[0] |= 0x2000000;
		}

		if (is_single_layer && material.unknown10 & 0x10000 && !(layer->second[0] & 0x4000) && !(global->second[1] & 0x20000000))
		{
			features.unknown72 = 0;
			features.global_flags[1] |= 0x4;
		}

		if (material.unknown10 & MATERIAL_UNKNOWN10_VERTEX_BLEND && layer->second[0] & 0x800)
		{
			features.global_flags[0] |= 0x200000;
		}

		if (is_plain && is_single_layer && slots.constants.contains(0x0B) && !(global->second[1] & 0x2))
		{
			features.global_flags[0] |= 0x1000000;
		}

		if (is_plain && is_single_layer && material.unknown10 & 0x8)
		{
			features.global_flags[0] |= 0x40000000;
		}

		return features;
	}
}
