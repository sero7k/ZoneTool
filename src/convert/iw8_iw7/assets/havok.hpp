#pragma once
#include <formats/havok_tagfile.hpp>
#include <iw7/common/havok.hpp>

namespace zonetool::iw8::converter::iw7::havok
{
	struct converted_mesh
	{
		std::vector<zonetool::iw7::hkcdStaticMeshTreeBasePrimitive> primitives;
		std::vector<unsigned short> shared_vertices_index;
		std::vector<unsigned long long> shared_vertices;
		std::vector<unsigned int> quad_is_flat;
		int num_triangles;
		int num_convex_shapes;
	};

	const ::havok::tagfile::file* find_type_compendium();
	std::uint64_t convert_user_data(std::uint64_t user_data);
	std::size_t write_mesh_shape(zonetool::iw7::havok::binary::packfile_writer& writer, const ::havok::tagfile::value& shape);
	std::uint32_t convert_contents(std::uint32_t contents);
	zonetool::iw7::SurfaceType convert_surface_type(SurfaceType type);
	std::string convert_world_shape(std::string_view tagfile);
	std::string convert_ents_shapes(std::string_view tagfile);
}
