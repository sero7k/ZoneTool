#pragma once
#include "../sat.hpp"

namespace zonetool::sat
{
	class procedural_bones : public walked_asset<procedural_bones, XAnimProceduralBones, ASSET_TYPE_XANIM_PROCEDURALBONES>
	{
	public:
		static constexpr auto folder = "proceduralbones";
		static constexpr auto extension = ".proceduralbonesb";

		template <typename Walk>
		static void walk(Walk walk, XAnimProceduralBones& asset);
	};

	extern template class walked_asset<procedural_bones, XAnimProceduralBones, ASSET_TYPE_XANIM_PROCEDURALBONES>;

	class bone_follower_mapping_graph : public walked_asset<bone_follower_mapping_graph, BoneFollowerMappingGraph, ASSET_TYPE_BONEFOLLOWERMAPPINGGRAPH>
	{
	public:
		static constexpr auto folder = "bonefollowermappinggraph";
		static constexpr auto extension = ".bonefollowermappinggraphb";

		template <typename Walk>
		static void walk(Walk walk, BoneFollowerMappingGraph& asset);
	};

	class bone_toggle_params : public walked_asset<bone_toggle_params, BoneToggleParams, ASSET_TYPE_BONETOGGLEPARAMS>
	{
	public:
		static constexpr auto folder = "bonetoggleparams";
		static constexpr auto extension = ".bonetoggleparamsb";

		template <typename Walk>
		static void walk(Walk walk, BoneToggleParams& asset);
	};

	extern template class walked_asset<bone_follower_mapping_graph, BoneFollowerMappingGraph, ASSET_TYPE_BONEFOLLOWERMAPPINGGRAPH>;
	extern template class walked_asset<bone_toggle_params, BoneToggleParams, ASSET_TYPE_BONETOGGLEPARAMS>;
}
