#pragma once
#include "../sat.hpp"

namespace zonetool::sat
{
	class glass_world : public walked_asset<glass_world, GlassWorld, ASSET_TYPE_GLASSWORLD>
	{
	public:
		static constexpr auto folder = "glassworld";
		static constexpr auto extension = ".glassworldb";

		template <typename Walk>
		static void walk(Walk walk, GlassWorld& asset);
	};

	extern template class walked_asset<glass_world, GlassWorld, ASSET_TYPE_GLASSWORLD>;
}
