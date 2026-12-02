#include <std_include.hpp>
#include "particlesimanimation.hpp"

namespace zonetool::jup
{
	template <typename Walk>
	void particle_sim_animation::walk(Walk walk, FxParticleSimAnimation& asset)
	{
		const auto& header = asset.header;
		walk.asset(ASSET_TYPE_MATERIAL, asset.material);
		walk.array(asset.particleData, header.particleDataCount, 31);
		walk.array(asset.particleDataOrientation3D, header.hasOrientation3D ? header.particleDataCount : 0, 7);
		walk.array(asset.particleDataIndex, header.hasIndex ? header.particleDataCount : 0, 0);
		walk.array(asset.frames, header.frameCount, 3);
		walk.array(asset.colorTable, header.colorTableSize, 3);
	}

	template class walked_asset<particle_sim_animation, FxParticleSimAnimation, ASSET_TYPE_PARTICLE_SIM_ANIMATION>;
}
