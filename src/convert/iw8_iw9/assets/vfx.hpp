#pragma once

namespace zonetool::iw8::converter::iw9::vfx
{
	zonetool::iw9::ParticleSystemDef* convert(const ParticleSystemDef* asset, utils::memory::allocator& allocator);
	void dump(ParticleSystemDef* asset);
}
