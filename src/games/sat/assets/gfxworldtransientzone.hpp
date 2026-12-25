#pragma once
#include "../sat.hpp"

namespace zonetool::sat
{
	class gfx_world_transient_zone : public walked_asset<gfx_world_transient_zone, GfxWorldTransientZone, ASSET_TYPE_GFXWORLD_TRANSIENT_ZONE>
	{
	public:
		static constexpr auto folder = "gfxworldtransientzone";
		static constexpr auto extension = ".gfxworldtransientzoneb";

		template <typename Walk>
		static void walk(Walk walk, GfxWorldTransientZone& asset);
	};

	extern template class walked_asset<gfx_world_transient_zone, GfxWorldTransientZone, ASSET_TYPE_GFXWORLD_TRANSIENT_ZONE>;
}
