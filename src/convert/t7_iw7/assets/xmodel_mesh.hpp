#pragma once

#include "world_material.hpp"

namespace zonetool::t7
{
	namespace converter::iw7
	{
		namespace xmodel_mesh
		{
			struct surface_transform
			{
				float origin[2] = { 0.0f, 0.0f };
				float span[2] = { 1.0f, 1.0f };
				bool white_rgb = false;
				std::optional<world_material::alpha_table> vertex_alpha_map;

				std::uint8_t alpha(const std::uint8_t vertex_alpha) const
				{
					return this->vertex_alpha_map ? (*this->vertex_alpha_map)[vertex_alpha] : vertex_alpha;
				}

				bool operator==(const surface_transform&) const = default;
			};
			using surface_transforms = std::vector<surface_transform>;

			struct bone_map
			{
				std::vector<std::uint16_t> to_iw7;
				std::vector<std::uint16_t> to_bo3;

				bool empty() const
				{
					return this->to_iw7.empty();
				}

				std::uint16_t operator()(const std::uint16_t bone) const
				{
					return this->empty() ? bone : this->to_iw7.at(bone);
				}

				bool operator==(const bone_map&) const = default;
			};

			zonetool::iw7::XModelSurfs* convert(XModelMesh* asset, utils::memory::allocator& allocator, const surface_transforms& transforms = {},
				const bone_map& bones = {});

			std::array<int, 8> part_bits(XModelMesh* asset, const bone_map& bones);

			std::vector<world_material::surface_usage> surface_usage(XModelMesh* asset);

			struct vertex_bones
			{
				std::array<std::uint16_t, 4> bone{};
				std::array<float, 4> weight{};
				unsigned int count = 0;
			};

			void for_each_vertex(XModelMesh* asset, const std::function<void(const float* xyz, const vertex_bones& bones)>& fn);

			bool rigid_with_data(XModelMesh* asset);
			bool skinned(const XModelMesh* asset);

			void model_space_vertices(XModelMesh* asset, std::vector<std::array<float, 6>>& out);

			bool append_placed(XModelMesh* asset, unsigned int surface, const surface_transform& transform, const float* origin,
				const float (*axis)[3], float scale, const float* center, std::vector<zonetool::iw7::GfxPackedVertex>& verts,
				std::vector<zonetool::iw7::Face>& faces, float visibility = 1.0f);

			bool append_placed_world(XModelMesh* asset, unsigned int surface, unsigned int first_triangle, unsigned int triangle_count,
				const float* origin, const float (*axis)[3], float scale, std::vector<zonetool::iw7::GfxWorldVertex>& verts,
				std::vector<unsigned short>& indices, std::size_t max_vertices);

			struct placed_corner
			{
				std::array<float, 3> position;
				std::array<float, 3> normal;
			};

			std::vector<placed_corner> placed_corners(XModelMesh* asset, unsigned int surface, const float* origin, const float (*axis)[3], float scale);
			std::vector<float> placed_triangles(XModelMesh* asset, unsigned int surface, const float* origin, const float (*axis)[3], float scale);

			bool append_posed(XModelMesh* asset, unsigned int surface, const surface_transform& transform,
				const std::vector<std::array<float, 12>>& skin, const float* origin, const float (*axis)[3], float scale, const float* center,
				std::vector<zonetool::iw7::GfxPackedVertex>& verts, std::vector<zonetool::iw7::Face>& faces);

			void add_stream_keys(const XModelMesh* asset, std::vector<std::uint64_t>& keys);

			void dump(XModelMesh* asset);
			std::string dump(XModelMesh* asset, const surface_transforms& transforms, const bone_map& bones = {});
			void dump_remaining();
			void clear();
		}
	}
}
