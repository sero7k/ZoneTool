#pragma once
#include "../jup.hpp"

namespace zonetool::jup
{
	class physics_library : public walked_asset<physics_library, PhysicsLibrary, ASSET_TYPE_PHYSICSLIBRARY>
	{
	public:
		static constexpr auto folder = "physicslibrary";
		static constexpr auto extension = ".physicslibraryb";

		template <typename Walk>
		static void walk(Walk walk, PhysicsLibrary& asset);
	};

	extern template class walked_asset<physics_library, PhysicsLibrary, ASSET_TYPE_PHYSICSLIBRARY>;
}
