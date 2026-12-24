#pragma once

#include "havok_mesh.hpp"

namespace zonetool::t10::converter::sat::havok
{
	struct hull_face
	{
		std::array<double, 3> normal;
		double offset;
		std::vector<std::uint8_t> indices;
	};

	struct hull_edge
	{
		std::uint16_t face;
		std::uint8_t edge;
	};

	struct hull
	{
		std::vector<vec3> points;
		std::vector<hull_face> faces;
		std::vector<hull_edge> links;
		std::vector<hull_edge> vertex_edges;
	};

	node make_convex_shape(const std::vector<vec3>& points, float tolerance, float convex_radius);
}
