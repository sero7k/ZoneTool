#include <std_include.hpp>
#include "surface_states.hpp"

namespace zonetool::t7::converter::h1::xmodel::surface_states
{
	namespace
	{
		using zonetool::iw7::XSurface;

		constexpr std::size_t max_surfaces = 255;

		std::vector<vertex_blend> read_blends(const XSurface& surface)
		{
			std::vector<vertex_blend> result;
			const auto* data = surface.blendVerts;
			for (auto level = 0u; data && level < std::size(surface.blendVertCounts); level++)
			{
				const auto size = 2 * level + 2;
				for (auto i = 0u; i < surface.blendVertCounts[level]; i++)
				{
					auto& vertex = result.emplace_back();
					vertex.level = level;
					vertex.data.assign(data, data + size);
					vertex.bones.push_back(data[0]);
					for (auto bone = 0u; bone < level; bone++)
					{
						vertex.bones.push_back(data[1 + 2 * bone]);
					}

					data += size;
				}
			}

			return result;
		}

		bool is_rigid(const XSurface& surface, const std::vector<vertex_blend>& blends)
		{
			std::size_t vertex = 0;
			for (const auto& list : std::span(surface.rigidVertLists, surface.rigidVertListCount))
			{
				for (auto i = 0u; i < list.vertCount; i++, vertex++)
				{
					if (vertex >= blends.size() || std::ranges::any_of(blends[vertex].bones, [&](const unsigned short bone) { return bone != list.boneOffsetIndex; }))
					{
						return false;
					}
				}
			}

			return vertex == surface.vertCount;
		}

		std::vector<unsigned int> get_vertex_states(const XSurface& surface, const std::vector<vertex_blend>& blends, const std::vector<unsigned int>& states)
		{
			std::vector<unsigned int> result(surface.vertCount);
			for (std::size_t i = 0; i < std::min(blends.size(), result.size()); i++)
			{
				result[i] = std::ranges::max(blends[i].bones | std::views::transform([&](const unsigned short bone) { return states.at(bone); }));
			}

			std::size_t vertex = 0;
			for (const auto& list : std::span(surface.rigidVertLists, surface.rigidVertListCount))
			{
				for (auto i = 0u; i < list.vertCount && vertex < result.size(); i++)
				{
					result[vertex++] = states.at(list.boneOffsetIndex);
				}
			}

			return result;
		}

		std::vector<unsigned int> get_triangle_states(const XSurface& surface, const std::vector<unsigned int>& vertex_states)
		{
			std::vector<unsigned int> result;
			for (const auto& triangle : std::span(surface.triIndices, surface.triCount))
			{
				result.push_back(std::max({vertex_states[triangle.v1], vertex_states[triangle.v2], vertex_states[triangle.v3]}));
			}

			return result;
		}

		template <typename T>
		void copy_vertices(T*& data, const std::vector<unsigned short>& vertices, utils::memory::allocator& allocator)
		{
			if (!data)
			{
				return;
			}

			auto* result = allocator.allocate_array<T>(vertices.size());
			std::ranges::transform(vertices, result, [&](const unsigned short vertex) { return data[vertex]; });
			data = result;
		}

		void write_blends(XSurface& surface, const std::vector<vertex_blend>& blends, const std::vector<unsigned short>& vertices, utils::memory::allocator& allocator)
		{
			std::vector<unsigned short> data;
			std::ranges::fill(surface.blendVertCounts, static_cast<unsigned short>(0));
			for (const auto vertex : vertices)
			{
				data.insert(data.end(), blends[vertex].data.begin(), blends[vertex].data.end());
				surface.blendVertCounts[blends[vertex].level]++;
			}

			surface.blendVertSize = static_cast<unsigned int>(data.size() * sizeof(unsigned short));
			surface.blendVerts = allocator.allocate_array<unsigned short>(data.size());
			std::ranges::copy(data, surface.blendVerts);
		}

		void write_lists(XSurface& surface, const XSurface& source, const std::vector<int>& new_vertices, const std::vector<int>& new_triangles,
			utils::memory::allocator& allocator)
		{
			std::vector<zonetool::iw7::XRigidVertList> lists;
			std::size_t vertex = 0;
			for (const auto& list : std::span(source.rigidVertLists, source.rigidVertListCount))
			{
				if (list.vertCount && new_vertices[vertex] >= 0)
				{
					auto& new_list = lists.emplace_back(list);
					new_list.triOffset = static_cast<unsigned short>(list.triCount ? new_triangles[list.triOffset] : 0);
					new_list.collisionTree = new_list.triOffset == list.triOffset ? list.collisionTree : nullptr;
				}

				vertex += list.vertCount;
			}

			surface.rigidVertListCount = static_cast<unsigned char>(lists.size());
			surface.rigidVertLists = allocator.allocate_array<zonetool::iw7::XRigidVertList>(lists.size());
			std::ranges::copy(lists, surface.rigidVertLists);
		}

		void write_part_bits(XSurface& surface, const std::vector<vertex_blend>& blends, const std::vector<unsigned short>& vertices)
		{
			std::ranges::fill(surface.partBits, 0);
			const auto add = [&](const unsigned short bone) { surface.partBits[bone >> 5] |= static_cast<int>(0x80000000u >> (bone & 31)); };
			for (const auto vertex : vertices)
			{
				if (vertex < blends.size())
				{
					std::ranges::for_each(blends[vertex].bones, add);
				}
			}

			for (const auto& list : std::span(surface.rigidVertLists, surface.rigidVertListCount))
			{
				add(list.boneOffsetIndex);
			}
		}

		XSurface make_part(const XSurface& source, const std::vector<vertex_blend>& blends, const std::vector<unsigned int>& triangle_states, const unsigned int state,
			utils::memory::allocator& allocator)
		{
			std::vector<int> new_vertices(source.vertCount, -1);
			std::vector<int> new_triangles(source.triCount, -1);
			std::vector<zonetool::iw7::Face> triangles;
			for (auto i = 0u; i < source.triCount; i++)
			{
				if (triangle_states[i] == state)
				{
					new_triangles[i] = static_cast<int>(triangles.size());
					const auto& triangle = triangles.emplace_back(source.triIndices[i]);
					for (const auto index : {triangle.v1, triangle.v2, triangle.v3})
					{
						new_vertices[index] = 0;
					}
				}
			}

			std::size_t vertex = 0;
			for (const auto& list : std::span(source.rigidVertLists, source.rigidVertListCount))
			{
				const std::span list_vertices(new_vertices.data() + vertex, list.vertCount);
				if (std::ranges::any_of(list_vertices, [](const int index) { return !index; }))
				{
					std::ranges::fill(list_vertices, 0); // a list keeps its vertex count
				}

				vertex += list.vertCount;
			}

			std::vector<unsigned short> vertices;
			for (auto i = 0u; i < source.vertCount; i++)
			{
				if (new_vertices[i] >= 0)
				{
					new_vertices[i] = static_cast<int>(vertices.size());
					vertices.push_back(static_cast<unsigned short>(i));
				}
			}

			for (auto& triangle : triangles)
			{
				triangle.v1 = static_cast<unsigned short>(new_vertices[triangle.v1]);
				triangle.v2 = static_cast<unsigned short>(new_vertices[triangle.v2]);
				triangle.v3 = static_cast<unsigned short>(new_vertices[triangle.v3]);
			}

			auto result = source;
			result.vertCount = static_cast<unsigned short>(vertices.size());
			result.triCount = static_cast<unsigned short>(triangles.size());
			result.triIndices = allocator.allocate_array<zonetool::iw7::Face>(triangles.size());
			std::ranges::copy(triangles, result.triIndices);
			copy_vertices(result.verts0.packedVerts0, vertices, allocator);
			copy_vertices(result.shProbeSimplexVertData.data1, vertices, allocator);
			if (!blends.empty())
			{
				write_blends(result, blends, vertices, allocator);
			}

			if (source.rigidVertListCount)
			{
				write_lists(result, source, new_vertices, new_triangles, allocator);
			}

			write_part_bits(result, blends, vertices);
			return result;
		}

		void attach_to_root(XSurface& surface, utils::memory::allocator& allocator)
		{
			surface.flags &= ~zonetool::iw7::SURF_FLAG_SKINNED;
			surface.blendVerts = nullptr;
			surface.blendVertSize = 0;
			std::ranges::fill(surface.blendVertCounts, static_cast<unsigned short>(0));
			surface.rigidVertListCount = 1;
			surface.rigidVertLists = allocator.allocate<zonetool::iw7::XRigidVertList>();
			surface.rigidVertLists->vertCount = surface.vertCount;
			surface.rigidVertLists->triCount = surface.triCount;
			std::ranges::fill(surface.partBits, 0);
			surface.partBits[0] = static_cast<int>(0x80000000u);
		}
	}

	bool is_skinned(XModelMesh* mesh)
	{
		using zonetool::t7::converter::iw7::xmodel_mesh::vertex_bones;
		std::vector<vertex_bones> vertices;
		zonetool::t7::converter::iw7::xmodel_mesh::for_each_vertex(mesh, [&](const float*, const vertex_bones& bones) { vertices.push_back(bones); });

		std::size_t first = 0;
		for (const auto& surface : std::span(mesh->surfs, mesh->numSurfs))
		{
			auto vertex = first;
			first += surface.vertCount;
			if (!(surface.flags & XSURFACE_FLAG_SKINNED))
			{
				continue;
			}

			for (const auto& list : std::span(surface.vertList, surface.vertListCount))
			{
				for (auto i = 0; i < list.vertCount; i++, vertex++)
				{
					if (vertex >= vertices.size() || vertices[vertex].count != 1 || vertices[vertex].bone[0] != list.boneOffset)
					{
						return true;
					}
				}
			}

			if (vertex != first)
			{
				return true;
			}
		}

		return first != vertices.size();
	}

	void separate_rigid(zonetool::iw7::XModelSurfs* surfs)
	{
		for (auto& surface : std::span(surfs->surfs, surfs->numsurfs))
		{
			if (!surface.blendVerts || !surface.rigidVertListCount)
			{
				continue;
			}

			if (is_rigid(surface, read_blends(surface)))
			{
				surface.flags &= ~zonetool::iw7::SURF_FLAG_SKINNED;
				surface.blendVerts = nullptr;
				surface.blendVertSize = 0;
				std::ranges::fill(surface.blendVertCounts, static_cast<unsigned short>(0));
			}
			else
			{
				surface.rigidVertLists = nullptr; // H1 adds the lists to the blend vertices (1.4 0x1405F17B0)
				surface.rigidVertListCount = 0;
			}
		}
	}

	bool split(zonetool::iw7::XModelSurfs* surfs, std::vector<const Material*>& materials, std::vector<float>& mip_radii, const std::vector<unsigned int>& states,
		utils::memory::allocator& allocator)
	{
		std::vector<XSurface> surfaces;
		std::vector<const Material*> new_materials;
		std::vector<float> new_mip_radii;
		for (auto i = 0u; i < surfs->numsurfs; i++)
		{
			const auto& surface = surfs->surfs[i];
			const auto blends = read_blends(surface);
			const auto vertex_states = get_vertex_states(surface, blends, states);
			const auto triangle_states = get_triangle_states(surface, vertex_states);
			const std::set<unsigned int> used(triangle_states.begin(), triangle_states.end());
			for (const auto state : used)
			{
				surfaces.push_back(used.size() == 1 ? surface : make_part(surface, blends, triangle_states, state, allocator));
				new_materials.push_back(materials[i]);
				new_mip_radii.push_back(mip_radii[i]);
			}

			if (used.empty())
			{
				surfaces.push_back(surface);
				new_materials.push_back(materials[i]);
				new_mip_radii.push_back(mip_radii[i]);
			}
		}

		if (surfaces.size() == surfs->numsurfs)
		{
			return false;
		}

		if (surfaces.size() > max_surfaces)
		{
			ZONETOOL_WARNING("mesh \"%s\": %zu surfaces when split by damage state, H1 allows %zu. Its mixed surfaces vanish", surfs->name, surfaces.size(), max_surfaces);
			return false;
		}

		surfs->numsurfs = static_cast<unsigned short>(surfaces.size());
		surfs->surfs = allocator.allocate_array<XSurface>(surfaces.size());
		std::ranges::copy(surfaces, surfs->surfs);
		materials = std::move(new_materials);
		mip_radii = std::move(new_mip_radii);
		return true;
	}

	bool take_out(zonetool::iw7::XModelSurfs* surfs, std::vector<const Material*>& materials, std::vector<float>& mip_radii, const std::vector<unsigned int>& states,
		const float* origin, utils::memory::allocator& allocator)
	{
		std::vector<XSurface> surfaces;
		std::vector<const Material*> new_materials;
		std::vector<float> new_mip_radii;
		for (auto i = 0u; i < surfs->numsurfs; i++)
		{
			const auto& surface = surfs->surfs[i];
			const auto blends = read_blends(surface);
			const auto triangle_states = get_triangle_states(surface, get_vertex_states(surface, blends, states));
			if (std::ranges::find(triangle_states, 1u) == triangle_states.end())
			{
				continue;
			}

			auto& part = surfaces.emplace_back(make_part(surface, blends, triangle_states, 1, allocator));
			for (auto& vertex : std::span(part.verts0.packedVerts0, part.vertCount))
			{
				std::ranges::transform(vertex.xyz, std::span(origin, 3), vertex.xyz, std::minus{});
			}

			attach_to_root(part, allocator);
			new_materials.push_back(materials[i]);
			new_mip_radii.push_back(mip_radii[i]);
		}

		surfs->numsurfs = static_cast<unsigned short>(surfaces.size());
		surfs->surfs = allocator.allocate_array<XSurface>(surfaces.size());
		std::ranges::copy(surfaces, surfs->surfs);
		std::ranges::fill(surfs->partBits, 0);
		surfs->partBits[0] = static_cast<int>(0x80000000u);
		materials = std::move(new_materials);
		mip_radii = std::move(new_mip_radii);
		return !surfaces.empty();
	}
}
