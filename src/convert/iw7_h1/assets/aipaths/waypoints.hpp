#pragma once
#include "nav_surface.hpp"

namespace zonetool::iw7::converter::h1::aipaths
{
	struct waypoint
	{
		surface_point point;
		std::vector<std::uint16_t> links;
	};

	struct waypoint_candidate
	{
		surface_point point;
		int clearance;
	};

	std::vector<waypoint> build_waypoints(const nav_surface& surface, const std::vector<vec3>& fixed_points);
}
