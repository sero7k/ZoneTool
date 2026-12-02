#include <std_include.hpp>
#include "laser.hpp"

namespace zonetool::jup
{
	template <typename Walk>
	void laser_def::walk(Walk walk, LaserDef& asset)
	{
		walk.asset(ASSET_TYPE_MATERIAL, asset.laserMaterial);
		walk.asset(ASSET_TYPE_MATERIAL, asset.laserLightMaterial);
		walk.asset(ASSET_TYPE_VFX, asset.beamEffect.particleSystemDef);
		walk.asset(ASSET_TYPE_VFX, asset.laserEndEffect.particleSystemDef);
	}

	template class walked_asset<laser_def, LaserDef, ASSET_TYPE_LASER>;
}
