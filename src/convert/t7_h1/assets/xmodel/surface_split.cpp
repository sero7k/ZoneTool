#include <std_include.hpp>
#include "surface_split.hpp"

namespace zonetool::t7::converter::h1::xmodel::surface_split
{
	namespace
	{
		namespace source = zonetool::iw7;

		struct blend_vertex
		{
			unsigned int level;
			std::span<const source::XBlendInfo> data;
		};

		std::set<int> get_states(const source::XSurface& surface, const std::vector<int>& bone_states)
		{
			std::set<int> states;
			for (const auto& list : std::span(surface.rigidVertLists, surface.rigidVertListCount))
			{
				states.insert(bone_states.at(list.boneOffsetIndex));
			}

			return states;
		}

		std::array<unsigned short, 3> get_indices(const source::Face& face)
		{
			return {face.v1, face.v2, face.v3};
		}

		bool has_own_vertices(const source::XSurface& surface)
		{
			auto first_vertex = 0;
			auto triangle_count = 0;
			for (const auto& list : std::span(surface.rigidVertLists, surface.rigidVertListCount))
			{
				const auto last_vertex = first_vertex + list.vertCount;
				for (const auto& face : std::span(surface.triIndices + list.triOffset, list.triCount))
				{
					if (std::ranges::any_of(get_indices(face), [&](const int index) { return index < first_vertex || index >= last_vertex; }))
					{
						return false;
					}
				}

				first_vertex = last_vertex;
				triangle_count += list.triCount;
			}

			return first_vertex == surface.vertCount && triangle_count == surface.triCount;
		}

		std::vector<blend_vertex> get_blend_vertices(const source::XSurface& surface)
		{
			std::vector<blend_vertex> vertices;
			const auto* data = surface.blendVerts;
			for (auto level = 0u; data && level < std::size(surface.blendVertCounts); level++)
			{
				const auto size = level * 2 + 2;
				for (auto i = 0; i < surface.blendVertCounts[level]; i++)
				{
					vertices.emplace_back(level, std::span(data, size));
					data += size;
				}
			}

			return vertices;
		}

		bool has_mixed_blends(const source::XSurface& surface, const std::vector<int>& bone_states)
		{
			std::set<int> states;
			for (const auto& vertex : get_blend_vertices(surface))
			{
				states.insert(bone_states.at(vertex.data[0]));
				for (auto bone = 1u; bone + 1 < vertex.data.size(); bone += 2)
				{
					states.insert(bone_states.at(vertex.data[bone]));
				}
			}

			return states.size() > 1;
		}

		void set_part_bit(int (&bits)[8], const unsigned int bone)
		{
			bits[bone >> 5] |= static_cast<int>(0x80000000u >> (bone & 31));
		}

		template <typename T>
		T* copy(const std::vector<T>& values, utils::memory::allocator& allocator)
		{
			auto* result = allocator.allocate_array<T>(values.size());
			std::ranges::copy(values, result);
			return result;
		}

		source::XSurfaceCollisionTree* move_tree(const source::XSurfaceCollisionTree* tree, const int triangle_shift, utils::memory::allocator& allocator)
		{
			if (!tree || !triangle_shift)
			{
				return const_cast<source::XSurfaceCollisionTree*>(tree);
			}

			auto* result = allocator.allocate<source::XSurfaceCollisionTree>();
			*result = *tree;
			result->leafs = allocator.allocate_array<source::XSurfaceCollisionLeaf>(tree->leafCount);
			for (auto i = 0u; i < tree->leafCount; i++)
			{
				result->leafs[i].triangleBeginIndex = static_cast<unsigned short>(tree->leafs[i].triangleBeginIndex - triangle_shift);
			}

			return result;
		}

		source::XSurface get_part(const source::XSurface& surface, const std::vector<int>& bone_states, const int state, utils::memory::allocator& allocator)
		{
			std::vector<source::GfxPackedVertex> vertices;
			std::vector<source::Face> faces;
			std::vector<source::XRigidVertList> lists;
			std::vector<source::SHProbeSimplexData1> probes;
			std::vector<source::XBlendInfo> blend_verts;
			const auto blend_vertices = get_blend_vertices(surface);

			auto part = surface;
			std::ranges::fill(part.blendVertCounts, static_cast<unsigned short>(0));
			std::ranges::fill(part.partBits, 0);
			auto first_vertex = 0;
			for (const auto& list : std::span(surface.rigidVertLists, surface.rigidVertListCount))
			{
				const auto first = first_vertex;
				first_vertex += list.vertCount;
				if (bone_states[list.boneOffsetIndex] != state)
				{
					continue;
				}

				const auto vertex_shift = first - static_cast<int>(vertices.size());
				const auto triangle_shift = list.triOffset - static_cast<int>(faces.size());
				auto& new_list = lists.emplace_back(list);
				new_list.triOffset = static_cast<unsigned short>(faces.size());
				new_list.collisionTree = move_tree(list.collisionTree, triangle_shift, allocator);
				set_part_bit(part.partBits, list.boneOffsetIndex);

				vertices.insert(vertices.end(), surface.verts0.packedVerts0 + first, surface.verts0.packedVerts0 + first_vertex);
				for (const auto& face : std::span(surface.triIndices + list.triOffset, list.triCount))
				{
					const auto [v1, v2, v3] = get_indices(face);
					faces.emplace_back(static_cast<unsigned short>(v1 - vertex_shift), static_cast<unsigned short>(v2 - vertex_shift),
						static_cast<unsigned short>(v3 - vertex_shift));
				}

				if (const auto* data = surface.shProbeSimplexVertData.data1)
				{
					probes.insert(probes.end(), data + first, data + first_vertex);
				}

				for (const auto& vertex : std::span(blend_vertices).subspan(blend_vertices.empty() ? 0 : first, blend_vertices.empty() ? 0 : list.vertCount))
				{
					part.blendVertCounts[vertex.level]++;
					blend_verts.insert(blend_verts.end(), vertex.data.begin(), vertex.data.end());
				}
			}

			part.vertCount = static_cast<unsigned short>(vertices.size());
			part.triCount = static_cast<unsigned short>(faces.size());
			part.rigidVertListCount = static_cast<unsigned char>(lists.size());
			part.blendVertSize = static_cast<unsigned int>(blend_verts.size() * sizeof(source::XBlendInfo));
			part.verts0.packedVerts0 = copy(vertices, allocator);
			part.triIndices = copy(faces, allocator);
			part.rigidVertLists = copy(lists, allocator);
			part.shProbeSimplexVertData.data1 = probes.empty() ? nullptr : copy(probes, allocator);
			part.blendVerts = blend_verts.empty() ? nullptr : copy(blend_verts, allocator);
			return part;
		}
	}

	split_surfaces split(const zonetool::iw7::XModelSurfs* asset, const std::vector<int>& bone_states, utils::memory::allocator& allocator)
	{
		split_surfaces result{};
		std::vector<source::XSurface> surfaces;
		for (auto i = 0; i < asset->numsurfs; i++)
		{
			const auto& surface = asset->surfs[i];
			const auto states = get_states(surface, bone_states);
			if (states.size() < 2)
			{
				if (!surface.rigidVertListCount && has_mixed_blends(surface, bone_states))
				{
					ZONETOOL_WARNING("XModelSurfs \"%s\": skinned surface %d joins damage states, H1 hides it with each of them", asset->name, i);
				}

				surfaces.emplace_back(surface);
			}
			else if (!has_own_vertices(surface))
			{
				ZONETOOL_WARNING("XModelSurfs \"%s\": surface %d joins %zu damage states by its triangles, H1 hides it with each of them", asset->name, i, states.size());
				surfaces.emplace_back(surface);
			}
			else
			{
				for (const auto state : states)
				{
					surfaces.emplace_back(get_part(surface, bone_states, state, allocator));
				}
			}

			result.sources.resize(surfaces.size(), i);
		}

		auto* new_asset = allocator.allocate<source::XModelSurfs>();
		*new_asset = *asset;
		new_asset->numsurfs = static_cast<unsigned short>(surfaces.size());
		new_asset->surfs = copy(surfaces, allocator);
		result.surfs = new_asset;
		return result;
	}
}
