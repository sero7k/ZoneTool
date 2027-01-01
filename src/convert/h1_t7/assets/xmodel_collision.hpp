#pragma once
#include "geometry.hpp"

namespace zonetool::h1::converter::t7::xmodel_collision
{
	void add_trace_surfaces(zonetool::t7::XModel& converted, const XModel* source, utils::memory::allocator& allocator);
	void add_physics_shape(zonetool::t7::XModel& converted, const XModel* source, utils::memory::allocator& allocator);
}
