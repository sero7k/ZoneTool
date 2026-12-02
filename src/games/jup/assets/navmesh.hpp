#pragma once
#include "../jup.hpp"

namespace zonetool::jup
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
