#pragma once

#include "../material.hpp"
#include "emitter.hpp"

namespace zonetool::iw7::converter::h1::particle_system
{
	using color = std::array<float, 3>;

	struct color_basis
	{
		color first;
		color second;
	};

	std::vector<material::material_constant> pack_emissive_scale(const std::string& effect, const emitter_source& source, zonetool::h1::FxElemDef* elem);
}
