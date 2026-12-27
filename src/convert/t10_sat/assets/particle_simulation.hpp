#pragma once
#include "vfx.hpp"

namespace zonetool::t10::converter::sat::vfx
{
	using sampled_curve = std::array<float, 17>;

	struct simulation_curve
	{
		unsigned int type;
		unsigned short flags;
		std::vector<float> scales;
		std::vector<sampled_curve> samples;
	};

	void convert_simulation(const ParticleEmitterDef& emitter, const ParticleStateDef& state, const ParticleModuleCompute& source,
		target::ParticleModuleCompute& result, utils::memory::allocator& allocator);
}
