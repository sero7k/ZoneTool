#include <std_include.hpp>
#include "bulletpenetration.hpp"

namespace zonetool::sat
{
	template <typename Walk>
	void bullet_penetration::walk(Walk walk, BulletPenetration& asset)
	{
		for (auto& reference : asset.sets)
		{
			walk.asset(ASSET_TYPE_BULLETPENETRATIONSET, reference);
		}
	}

	template class walked_asset<bullet_penetration, BulletPenetration, ASSET_TYPE_BULLET_PENETRATION>;
}
