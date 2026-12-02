#pragma once
#include "../jup.hpp"

namespace zonetool::jup
{
	class anim_class : public walked_asset<anim_class, AnimationClass, ASSET_TYPE_ANIMCLASS>
	{
	public:
		static constexpr auto folder = "animclass";
		static constexpr auto extension = ".animclassb";

		template <typename Walk>
		static void walk(Walk walk, AnimationClass& asset);
	};

	extern template class walked_asset<anim_class, AnimationClass, ASSET_TYPE_ANIMCLASS>;
}
