#include <std_include.hpp>
#include "tracer.hpp"

namespace zonetool::jup
{
	template <typename Walk>
	void tracer_def::walk(Walk walk, TracerDef& asset)
	{
		for (auto& effect : asset.effects)
		{
			walk.asset(ASSET_TYPE_VFX, effect.particleSystemDef);
		}
		walk.asset(ASSET_TYPE_TRACER, asset.unknownC8);
		walk.asset(ASSET_TYPE_MATERIAL, asset.material);
	}

	template class walked_asset<tracer_def, TracerDef, ASSET_TYPE_TRACER>;
}
