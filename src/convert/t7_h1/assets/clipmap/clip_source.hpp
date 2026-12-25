#pragma once

#include "../../include.hpp"

#include <t7_iw7/convex.hpp>
#include <t7_iw7/map_entities.hpp>

namespace zonetool::t7::converter::h1::clipmap
{
	using vec3 = std::array<float, 3>;

	struct source_solid
	{
		iw7::convex::hull hull;
		std::vector<std::uint32_t> face_flags; // one for each hull face
		std::uint32_t contents;
	};

	struct source_triangle
	{
		std::array<vec3, 3> verts;
		std::uint32_t contents;
		std::uint32_t flags;
	};

	struct source_shape
	{
		std::vector<source_solid> solids;
		std::vector<source_triangle> triangles;
	};

	std::vector<iw7::map_entities::entity> read_entities(const map_source& source);
	std::vector<std::string> brush_model_classes(const map_source& source);
	std::vector<int> model_brushes(const clipMap_t* asset, unsigned int model);

	source_shape read_world_shape(const clipMap_t* asset);
	source_shape read_model_shape(const clipMap_t* asset, unsigned int model);
	void append_moved(source_shape& output, source_shape part, const vec3& offset);
}
