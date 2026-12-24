#pragma once
#include "../sat.hpp"

namespace zonetool::sat
{
	class gfx_world : public walked_asset<gfx_world, GfxWorld, ASSET_TYPE_GFXWORLD>
	{
	public:
		static constexpr auto folder = "gfxworld";
		static constexpr auto extension = ".gfxworldb";

		void init(const std::string& name, zone_memory* mem) override;

		template <typename Walk>
		static void walk(Walk walk, GfxWorld& asset);
	};

	class ground_deformation_vis : public walked_asset<ground_deformation_vis, GroundDeformationVis, ASSET_TYPE_GROUNDDEFORMATIONVIS>
	{
	public:
		static constexpr auto folder = "grounddeformationvis";
		static constexpr auto extension = ".grounddeformationvisb";

		template <typename Walk>
		static void walk(Walk walk, GroundDeformationVis& asset);
	};

	extern template class walked_asset<gfx_world, GfxWorld, ASSET_TYPE_GFXWORLD>;
	extern template class walked_asset<ground_deformation_vis, GroundDeformationVis, ASSET_TYPE_GROUNDDEFORMATIONVIS>;
}
