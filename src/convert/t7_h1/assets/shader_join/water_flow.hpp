#pragma once

namespace zonetool::t7::converter::h1::shader_join
{
	std::string make_water_volume(const std::string& program, const std::string& vertex_program); // targets of a blended forward surface, reads the scene depth
}
