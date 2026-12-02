#pragma once
#include "../jup.hpp"

namespace zonetool::jup
{
	class physics_bone_graph : public walked_asset<physics_bone_graph, PhysicsBoneGraph, ASSET_TYPE_PHYSICSBONEGRAPH>
	{
	public:
		static constexpr auto folder = "physicsbonegraph";
		static constexpr auto extension = ".physicsbonegraphb";

		template <typename Walk>
		static void walk(Walk walk, PhysicsBoneGraph& asset);
	};

	extern template class walked_asset<physics_bone_graph, PhysicsBoneGraph, ASSET_TYPE_PHYSICSBONEGRAPH>;
}
