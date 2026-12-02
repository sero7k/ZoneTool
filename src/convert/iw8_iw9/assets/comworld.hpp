#pragma once

namespace zonetool::iw8::converter::iw9::comworld
{
	std::vector<const GfxLightDef*> ies_light_defs(const ComWorld* asset);
	zonetool::iw9::Bounds light_mesh_bounds(const GfxWorld* world, unsigned int light);
	std::vector<unsigned int> light_tree_lights(const ComWorld* asset, const GfxWorld* world);
	zonetool::iw9::ComWorld* convert(ComWorld* asset, utils::memory::allocator& allocator);
	void dump(ComWorld* asset);
}
