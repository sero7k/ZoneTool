#pragma once
#include "material.hpp"

namespace zonetool::t9::converter::t7::siege
{
	struct playing_model
	{
		std::uint32_t smid;
		const GfxWorldAnimation* animation;
	};

	const GfxWorldAnimation* find_animation(const GfxWorld* world, const StaticModelPlacement& placement);
	std::string dump_model(const XModel* model, const SAnim* animation);
	void build(const std::vector<playing_model>& models, zonetool::t7::GfxWorld& world, utils::memory::allocator& allocator);
}
