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

	struct rig_bone
	{
		std::string name;
		const DObjAnimMat* rest; // null: as the root
	};

	struct rig // a model whose parts BO3 shows and hides one by one
	{
		std::vector<rig_bone> bones; // after the root
		std::vector<std::uint32_t> drawn_bones; // the new bone of each bone of MWR
		std::vector<std::uint32_t> hit_bones; // the part that a bullet hits there
		const XModel* wreck;
		std::uint32_t wreck_bone;
	};

	std::vector<vertex> read_vertices(const XSurface& surface);
	const XModel* find_loaded(const XModel* asset); // the model itself when it is only referenced
	const XSurface* find_surfaces(const XModelLodInfo& lod); // null if the mesh is not loaded
	std::vector<std::uint32_t> read_triangle_bones(const XSurface& surface);
	std::string dump(const XModel* asset); // name of the written model
	std::string dump_whole(const XModel* asset, const std::set<std::string>& hidden_bones); // without the parts that only a damaged model shows, <name>_whole
	std::string dump_physical(const XModel* asset); // with a shape for the physics, <name>_dyn
	std::string dump_thrown(const XModel* asset); // BO3 throws it out of effects and destructibles, <name>_thrown
	std::string dump_rigged(const XModel* asset, const rig& rig); // <name>_dest
}
