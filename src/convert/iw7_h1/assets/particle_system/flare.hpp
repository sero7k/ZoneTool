#pragma once

#include "emitter.hpp"

namespace zonetool::iw7::converter::h1::particle_system
{
	void set_flare(const emitter_source& source, zonetool::h1::FxElemDef* elem, utils::memory::allocator& allocator);
	void set_occlusion_query(const ParticleSystemDef* asset, const emitter_source& source, zonetool::h1::FxElemDef* elem);
	void set_occlusion_fade(const ParticleSystemDef* asset, zonetool::h1::FxEffectDef* effect);
	int flare_size(const zonetool::h1::FxFlareDef* flare);
}
