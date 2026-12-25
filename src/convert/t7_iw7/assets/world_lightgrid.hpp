#pragma once

#include "world_lightmap.hpp"

namespace zonetool::t7
{
	namespace converter::iw7::world_lightgrid
	{
		struct probe_box
		{
			double lo[3];
			double hi[3];
			float fallback[3];
		};
		const std::optional<probe_box>& probes_built();

		void build(const GfxWorld* asset, zonetool::iw7::GfxWorld* world, const zonetool::iw7::GfxWorldTransientZone* zone,
			const std::vector<std::uint8_t>& occluders, const world_lightmap::sun_blockers& sun_blockers,
			utils::memory::allocator& allocator);
	}
}
