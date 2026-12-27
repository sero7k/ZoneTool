#pragma once

#include "../include.hpp"

namespace zonetool::t10::converter::sat
{
	using material_constant = std::array<unsigned int, 4>;

	struct material_slots
	{
		std::map<unsigned char, GfxImage*> textures;
		std::map<unsigned char, material_constant> constants;
	};

	struct techset_features
	{
		unsigned char unknown72;
		std::array<unsigned int, 2> global_flags;
	};

	techset_features estimate_techset_features(const Material& material, const material_slots& slots);
}
