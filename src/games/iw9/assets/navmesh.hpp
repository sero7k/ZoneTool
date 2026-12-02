#pragma once
#include "../iw9.hpp"

namespace zonetool::iw9
{
	class nav_mesh : public walked_asset<nav_mesh, NavMeshData, ASSET_TYPE_NAVMESH>
	{
	public:
		static constexpr auto folder = "navmesh";
		static constexpr auto extension = ".navmeshb";

		template <typename Walk>
		static void walk(Walk walk, NavMeshData& asset);
	};

	extern template class walked_asset<nav_mesh, NavMeshData, ASSET_TYPE_NAVMESH>;
}
