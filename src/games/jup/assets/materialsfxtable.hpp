#pragma once
#include "../jup.hpp"

namespace zonetool::jup
{
	class material_sfx_table : public walked_asset<material_sfx_table, MaterialSfxTable, ASSET_TYPE_MATERIALSFXTABLE>
	{
	public:
		static constexpr auto folder = "materialsfxtable";
		static constexpr auto extension = ".materialsfxtableb";

		template <typename Walk>
		static void walk(Walk walk, MaterialSfxTable& asset);
	};

	class foliage_sfx_table : public walked_asset<foliage_sfx_table, FoliageSfxTable, ASSET_TYPE_FOLIAGESFXTABLE>
	{
	public:
		static constexpr auto folder = "foliagesfxtable";
		static constexpr auto extension = ".foliagesfxtableb";

		template <typename Walk>
		static void walk(Walk walk, FoliageSfxTable& asset);
	};

	class footstep_sfx_table : public walked_asset<footstep_sfx_table, FootstepSfxTable, ASSET_TYPE_FOOTSTEPSFXTABLE>
	{
	public:
		static constexpr auto folder = "footstepsfxtable";
		static constexpr auto extension = ".footstepsfxtableb";

		template <typename Walk>
		static void walk(Walk walk, FootstepSfxTable& asset);
	};

	class hand_plant_sfx_table : public walked_asset<hand_plant_sfx_table, HandPlantSfxTable, ASSET_TYPE_HANDPLANTSFXTABLE>
	{
	public:
		static constexpr auto folder = "handplantsfxtable";
		static constexpr auto extension = ".handplantsfxtableb";

		template <typename Walk>
		static void walk(Walk walk, HandPlantSfxTable& asset);
	};

	class ai_impact_vfx_table : public walked_asset<ai_impact_vfx_table, AIImpactVfxTable, ASSET_TYPE_AIIMPACTVFXTABLE>
	{
	public:
		static constexpr auto folder = "aiimpactvfxtable";
		static constexpr auto extension = ".aiimpactvfxtableb";

		template <typename Walk>
		static void walk(Walk walk, AIImpactVfxTable& asset);
	};

	class xanim_node : public walked_asset<xanim_node, XAnimNode, ASSET_TYPE_XANIMNODE>
	{
	public:
		static constexpr auto folder = "xanimnode";
		static constexpr auto extension = ".xanimnodeb";

		template <typename Walk>
		static void walk(Walk walk, XAnimNode& asset);
	};

	extern template class walked_asset<material_sfx_table, MaterialSfxTable, ASSET_TYPE_MATERIALSFXTABLE>;
	extern template class walked_asset<foliage_sfx_table, FoliageSfxTable, ASSET_TYPE_FOLIAGESFXTABLE>;
	extern template class walked_asset<footstep_sfx_table, FootstepSfxTable, ASSET_TYPE_FOOTSTEPSFXTABLE>;
	extern template class walked_asset<hand_plant_sfx_table, HandPlantSfxTable, ASSET_TYPE_HANDPLANTSFXTABLE>;
	extern template class walked_asset<ai_impact_vfx_table, AIImpactVfxTable, ASSET_TYPE_AIIMPACTVFXTABLE>;
	extern template class walked_asset<xanim_node, XAnimNode, ASSET_TYPE_XANIMNODE>;
}
