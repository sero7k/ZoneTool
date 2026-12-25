#pragma once

#include "../../include.hpp"

namespace zonetool::t7::converter::h1::xmodel::collision
{
	const PhysPreset* get_loaded(const PhysPreset* preset);
	target::PhysPreset* dump_preset(const PhysPreset* asset, utils::memory::allocator& allocator);
	void convert_surfaces(const XModel* asset, const std::vector<const zonetool::iw7::XModelSurfs*>& lods, const std::vector<const Material*>& materials,
		target::XModel* new_asset, utils::memory::allocator& allocator);
	target::Bounds get_bounds(const zonetool::iw7::XModelSurfs& surfs);
	void make_box(const PhysPreset* preset, target::XModel* new_asset, utils::memory::allocator& allocator); // physics from the bounds
	void convert_physics(const XModel* asset, target::XModel* new_asset, utils::memory::allocator& allocator);
	void clear();
}
