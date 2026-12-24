#pragma once

#include "xmodel_mesh.hpp"

namespace zonetool::t7
{
	namespace converter::iw7
	{
		namespace xmodel
		{
			zonetool::iw7::XModel* convert(XModel* asset, const xmodel_mesh::bone_map& bones, utils::memory::allocator& allocator);
			void dump(XModel* asset, bool static_only = false);

			std::string collision_name(const XModel* asset);
			void dump_collision(XModel* asset);

			std::string iw7_name(const char* bo3_name);

			bool dumped(const char* name);
			void clear();

			std::vector<const Material*> materials(const XModel* asset);

			unsigned int lod_count(const XModel* asset);
			float lod_dist(const XModel* asset, unsigned int lod);
			std::uint32_t part_count(const XModel* asset, std::uint32_t max_surfaces);

			std::vector<std::vector<float>> himip_inv_sq_radii(const XModel* asset);

			inline unsigned short inv_high_mip_radius(const float inv_sq_radius) // inverse radius x 65536 (DB_StreamModels 0x140A86AB0)
			{
				const auto value = std::sqrt(std::max(inv_sq_radius, 0.0f)) * 65536.0f;
				return static_cast<unsigned short>(std::clamp(std::lround(value), 0l, 65535l));
			}

			std::vector<std::pair<XModelMesh*, std::vector<const Material*>>> lod_meshes(const XModel* asset);
		}
	}
}
