#pragma once
#include <formats/havok_tagfile.hpp>
#include <iw7/common/havok.hpp>

namespace zonetool::iw8::converter::iw7::physicsasset
{
	struct polytope
	{
		std::vector<zonetool::iw7::hkVector4> vertices;
		std::vector<zonetool::iw7::hkVector4> planes;
		std::vector<zonetool::iw7::hknpConvexPolytopeShapeFace> faces;
		std::vector<unsigned char> indices;
		std::vector<zonetool::iw7::hknpConvexPolytopeShapeConnectivityEdge> vertex_edges;
		std::vector<zonetool::iw7::hknpConvexPolytopeShapeConnectivityEdge> face_links;
	};

	class shape_writer
	{
	public:
		explicit shape_writer(zonetool::iw7::havok::binary::packfile_writer& writer);

		std::size_t write(const ::havok::tagfile::value& shape);

	private:
		std::size_t write_polytope(const ::havok::tagfile::value& shape, const polytope& hull);
		std::size_t write_compound(const ::havok::tagfile::value& shape);
		void write_mass_properties(const ::havok::tagfile::value& shape, std::size_t properties_field);

		zonetool::iw7::havok::binary::packfile_writer& writer_;
	};

	zonetool::iw7::PhysicsAsset* convert(const PhysicsAsset* asset, utils::memory::allocator& allocator);
	void convert_detail_collision(const XModelDetailCollision* collision, zonetool::iw7::XModel* result, utils::memory::allocator& allocator);
}
