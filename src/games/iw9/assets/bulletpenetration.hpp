#pragma once
#include "../iw9.hpp"

namespace zonetool::iw9
{
	class bullet_penetration : public walked_asset<bullet_penetration, BulletPenetration, ASSET_TYPE_BULLET_PENETRATION>
	{
	public:
		static constexpr auto folder = "bulletpenetration";
		static constexpr auto extension = ".bulletpenetrationb";

		template <typename Walk>
		static void walk(Walk walk, BulletPenetration& asset);
	};

	extern template class walked_asset<bullet_penetration, BulletPenetration, ASSET_TYPE_BULLET_PENETRATION>;
}
