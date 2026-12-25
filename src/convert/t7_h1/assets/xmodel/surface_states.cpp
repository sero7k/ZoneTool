#include <std_include.hpp>
#include "surface_states.hpp"

namespace zonetool::t7::converter::h1::xmodel::surface_states
{
	namespace
	{
		using zonetool::iw7::XSurface;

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
}
