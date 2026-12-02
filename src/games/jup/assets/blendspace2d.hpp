#pragma once
#include "../jup.hpp"

namespace zonetool::jup
{
	class blend_space_2d : public walked_asset<blend_space_2d, BlendSpace2DDef, ASSET_TYPE_BLEND_SPACE_2D>
	{
	public:
		static constexpr auto folder = "blendspace2d";
		static constexpr auto extension = ".blendspace2db";

		template <typename Walk>
		static void walk(Walk walk, BlendSpace2DDef& asset);
	};

	extern template class walked_asset<blend_space_2d, BlendSpace2DDef, ASSET_TYPE_BLEND_SPACE_2D>;
}
