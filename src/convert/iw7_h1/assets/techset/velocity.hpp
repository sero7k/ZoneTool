#pragma once

#include "shader_stage.hpp"
#include "slots.hpp"

namespace zonetool::iw7::converter::h1::techset::native
{
	const char* velocity_suffix(velocity_type type);
	shader_stage make_velocity_pixel(group_rows& rows);
	void patch_velocity(shader_stage& vertex, shader_stage& pixel, velocity_type type);
}
