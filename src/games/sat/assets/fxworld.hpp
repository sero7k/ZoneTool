#pragma once
#include "../sat.hpp"

namespace zonetool::sat
{
	class fx_world : public walked_asset<fx_world, FxWorld, ASSET_TYPE_FXWORLD>
	{
	public:
		static constexpr auto folder = "fxworld";
		static constexpr auto extension = ".fxworldb";

		template <typename Walk>
		static void walk(Walk walk, FxWorld& asset);
	};

	class fx_world_transient_zone : public walked_asset<fx_world_transient_zone, FxWorldTransientZone, ASSET_TYPE_FXWORLD_TRANSIENT_ZONE>
	{
	public:
		static constexpr auto folder = "fxworldtransientzone";
		static constexpr auto extension = ".fxworldtransientzoneb";

		template <typename Walk>
		static void walk(Walk walk, FxWorldTransientZone& asset);
	};

	class water_system : public walked_asset<water_system, WaterSystem, ASSET_TYPE_WATERSYSTEM>
	{
	public:
		static constexpr auto folder = "watersystem";
		static constexpr auto extension = ".watersystemb";

		template <typename Walk>
		static void walk(Walk walk, WaterSystem& asset);
	};

	class water_vis : public walked_asset<water_vis, WaterVis, ASSET_TYPE_WATERVIS>
	{
	public:
		static constexpr auto folder = "watervis";
		static constexpr auto extension = ".watervisb";

		template <typename Walk>
		static void walk(Walk walk, WaterVis& asset);
	};

	class scriptable_variant : public walked_asset<scriptable_variant, ScriptableVariant, ASSET_TYPE_SCRIPTABLEVARIANT>
	{
	public:
		static constexpr auto folder = "scriptablevariant";
		static constexpr auto extension = ".scriptablevariantb";

		template <typename Walk>
		static void walk(Walk walk, ScriptableVariant& asset);
	};

	class map_voxelized_state_format : public walked_asset<map_voxelized_state_format, MapVoxelizedStateFormat, ASSET_TYPE_MAPVOXELIZEDSTATEFORMAT>
	{
	public:
		static constexpr auto folder = "mapvoxelizedstateformat";
		static constexpr auto extension = ".mapvoxelizedstateformatb";

		template <typename Walk>
		static void walk(Walk walk, MapVoxelizedStateFormat& asset);
	};

	extern template class walked_asset<fx_world, FxWorld, ASSET_TYPE_FXWORLD>;
	extern template class walked_asset<fx_world_transient_zone, FxWorldTransientZone, ASSET_TYPE_FXWORLD_TRANSIENT_ZONE>;
	extern template class walked_asset<water_system, WaterSystem, ASSET_TYPE_WATERSYSTEM>;
	extern template class walked_asset<water_vis, WaterVis, ASSET_TYPE_WATERVIS>;
	extern template class walked_asset<scriptable_variant, ScriptableVariant, ASSET_TYPE_SCRIPTABLEVARIANT>;
	extern template class walked_asset<map_voxelized_state_format, MapVoxelizedStateFormat, ASSET_TYPE_MAPVOXELIZEDSTATEFORMAT>;
}
