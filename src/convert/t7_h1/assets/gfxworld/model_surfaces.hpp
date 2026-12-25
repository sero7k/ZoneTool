#pragma once

#include "../gfxworld.hpp"

namespace zonetool::t7::converter::h1::gfxworld
{
	class play_area
	{
	public:
		explicit play_area(const NavMeshData* navmesh);

		float distance(const float (&origin)[3]) const; // 0 without a navmesh

	private:
		std::vector<std::array<float, 3>> points_;
	};

	std::unordered_set<const XModel*> find_repeated_foliage(const GfxWorld* world, const play_area& area); // too many triangles for copies in the world
	bool draws_as_surfaces(const GfxStaticModelDrawInst& inst);
	bool add_model_surfaces(world_build& build, const GfxStaticModelDrawInst& inst, const play_area& area); // a large model needs a lightmap, not one light grid sample
}
