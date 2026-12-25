#pragma once

#include "xmodel_mesh.hpp"

namespace zonetool::t7
{
	namespace converter::iw7
	{
		namespace xmodel_collision
		{
			struct bone_frame
			{
				double q[4];
				double t[3];
			};
			bone_frame frame_of(const zonetool::iw7::DObjAnimMat& mat);
			std::array<float, 3> to_bone(const bone_frame& bone, const std::array<float, 3>& p);
			std::array<float, 3> from_bone(const bone_frame& bone, const std::array<float, 3>& p);

			void convert(XModel* asset, zonetool::iw7::XModel* model, const xmodel_mesh::bone_map& bones, utils::memory::allocator& allocator);

			struct triangle
			{
				std::array<float, 3> verts[3];
				std::uint32_t contents;
				std::uint32_t flags;
				std::uint32_t source_flags;
				int bone;
			};
			std::vector<triangle> triangles(XModel* asset);

			struct physics_cost
			{
				unsigned int bodies;
				unsigned int lod_shapes;
			};
			physics_cost cost(XModel* asset);
		}
	}
}
