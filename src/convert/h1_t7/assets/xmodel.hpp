#pragma once
#include "geometry.hpp"

namespace zonetool::h1::converter::t7::xmodel
{
	struct vertex
	{
		geometry::vec3 position;
		std::uint32_t color;
		std::uint32_t tex_coord; // two half floats
		std::uint32_t normal;
		std::uint32_t tangent;
	};

	std::vector<vertex> read_vertices(const XSurface& surface);
	const XModel* find_loaded(const XModel* asset); // the model itself when it is only referenced
	const XSurface* find_surfaces(const XModelLodInfo& lod); // null if the mesh is not loaded
	std::string dump(const XModel* asset); // name of the written model
	std::string dump_whole(const XModel* asset, const std::set<std::string>& hidden_bones); // without the parts that only a damaged model shows, <name>_whole
	std::string dump_physical(const XModel* asset); // with a shape for the physics, <name>_dyn
}
