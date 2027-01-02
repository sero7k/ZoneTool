#pragma once
#include "light_volume.hpp"

namespace zonetool::h1::converter::t7::view_light
{
	struct surface_triangle
	{
		geometry::triangle corners;
		float albedo;
	};

	struct view_grid // light that a view along +x +y +z -x -y -z meters at each vertex, as BO3 reads it (sub_141CE5ED0)
	{
		geometry::box bounds;
		std::array<std::uint16_t, 3> dims;
		std::vector<float> stops; // over 0.18
	};

	view_grid measure(std::vector<surface_triangle> world, const light_volume::volume& light, const geometry::vec3& to_sun, float sun_light, const std::function<float(const geometry::vec3& direction)>& get_sky_light);
}
