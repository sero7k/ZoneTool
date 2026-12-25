#include <std_include.hpp>

#include "../include.hpp"
#include "map_data/map_data.hpp"
#include "xsurface.hpp"

#include <h1/assets/xsurface.hpp>

namespace zonetool::iw7::converter::h1::xsurface
{
	namespace
	{
		namespace target = zonetool::h1;

		std::map<std::pair<std::string, std::vector<surface_kind>>, std::string> dumped_surfs;
		std::unordered_map<std::string, unsigned int> name_uses;

		bool is_native(const surface_kind kind)
		{
			return kind != surface_kind::removed && kind != surface_kind::stock;
		}

		unsigned short convert_flags(const unsigned short flags)
		{
			auto result = flags & (SURF_FLAG_VERTCOL_GREY | SURF_FLAG_VERTCOL_NONE | SURF_FLAG_SKINNED | SURF_FLAG_REACTIVE_MOTION | SURF_FLAG_LIGHTMAP_COORDS);
			return static_cast<unsigned short>(result);
		}

		void copy_native_vertices(const XSurface* surface, target::XSurface* new_surface, utils::memory::allocator& allocator)
		{
			static_assert(sizeof(target::GfxPackedVertex) == sizeof(GfxPackedVertex));
			static_assert(sizeof(target::GfxPackedMotionVertex) == sizeof(GfxPackedMotionVertex));
			static_assert(offsetof(target::GfxPackedVertex, binormalSign) == offsetof(GfxPackedVertex, selfVisibility));

			new_surface->verts0.packedVerts0 = allocator.allocate_array<target::GfxPackedVertex>(surface->vertCount);
			std::memcpy(new_surface->verts0.packedVerts0, surface->verts0.packedVerts0, surface->vertCount * sizeof(GfxPackedVertex));
			for (auto i = 0; i < surface->vertCount; i++)
			{
				const auto& vertex = surface->verts0.packedVerts0[i];
				std::memcpy(new_surface->unknown0[i].xyz, vertex.xyz, sizeof(vertex.xyz));
				new_surface->unknown0[i].normal.packed = vertex.normal.packed;
			}
		}

		void convert_vertices(const XSurface* surface, target::XSurface* new_surface, const surface_kind kind, utils::memory::allocator& allocator)
		{
			new_surface->unknown0 = allocator.allocate_array<target::UnknownXSurface0>(surface->vertCount);
			if (is_native(kind))
			{
				copy_native_vertices(surface, new_surface, allocator);
				return;
			}

			if (surface->flags & SURF_FLAG_REACTIVE_MOTION)
			{
				new_surface->verts0.packedMotionVerts0 = allocator.allocate_array<target::GfxPackedMotionVertex>(surface->vertCount);
				for (auto i = 0; i < surface->vertCount; i++)
				{
					const auto& vertex = surface->verts0.packedMotionVerts0[i];
					auto& new_vertex = new_surface->verts0.packedMotionVerts0[i];
					std::memcpy(new_vertex.xyz, vertex.xyz, sizeof(new_vertex.xyz));
					new_vertex.binormalSignAndHeight = get_binormal_sign(vertex.tangent.packed) * std::max(0.001f, vertex.pieceIndex.array[2] / 255.0f);
					new_vertex.pieceIndex.packed = vertex.pieceIndex.packed;
					new_vertex.texCoord.packed = vertex.texCoord.packed;
					new_vertex.normal.packed = vertex.normal.packed;
					new_vertex.tangent.packed = vertex.tangent.packed;

					std::memcpy(new_surface->unknown0[i].xyz, vertex.xyz, sizeof(vertex.xyz));
					new_surface->unknown0[i].normal.packed = vertex.normal.packed;
				}

				return;
			}

			new_surface->verts0.packedVerts0 = allocator.allocate_array<target::GfxPackedVertex>(surface->vertCount);
			for (auto i = 0; i < surface->vertCount; i++)
			{
				const auto& vertex = surface->verts0.packedVerts0[i];
				auto& new_vertex = new_surface->verts0.packedVerts0[i];
				std::memcpy(new_vertex.xyz, vertex.xyz, sizeof(new_vertex.xyz));
				new_vertex.binormalSign = get_binormal_sign(vertex.tangent.packed);
				new_vertex.color.packed = (surface->flags & SURF_FLAG_VERTCOL_NONE) ? 0xFFFFFFFF : vertex.color.packed;
				new_vertex.texCoord.packed = vertex.texCoord.packed;
				new_vertex.normal.packed = vertex.normal.packed;
				new_vertex.tangent.packed = vertex.tangent.packed;

				std::memcpy(new_surface->unknown0[i].xyz, vertex.xyz, sizeof(vertex.xyz));
				new_surface->unknown0[i].normal.packed = vertex.normal.packed;
			}
		}

		void generate_blend_verts_table(target::XSurface* surface)
		{
			auto blend_index = 0u;
			auto table_index = 0u;
			for (auto bone_count = 1u; bone_count <= 8; bone_count++)
			{
				for (auto i = 0; i < surface->blendVertCounts[bone_count - 1]; i++)
				{
					auto& entry = surface->blendVertsTable[table_index++];
					const auto* blend = &surface->blendVerts[blend_index];

					entry.b[0] = blend[0] / 64;
					for (auto bone = 1u; bone < bone_count; bone++)
					{
						entry.b[bone] = blend[bone * 2 - 1] / 64;
						entry.b[7 + bone] = blend[bone * 2];
					}

					entry.blendVertCountIndex = static_cast<unsigned short>(bone_count);
					blend_index += bone_count * 2 - 1;
				}
			}
		}

		void convert_blend_verts(const XSurface* surface, target::XSurface* new_surface, utils::memory::allocator& allocator)
		{
			if (!surface->blendVerts)
			{
				return;
			}

			std::array<std::vector<unsigned short>, 8> levels;
			const auto* in = surface->blendVerts;
			for (auto bone_count = 1u; bone_count <= 8; bone_count++)
			{
				for (auto i = 0; i < surface->blendVertCounts[bone_count - 1]; i++)
				{
					auto new_bone_count = bone_count;
					while (new_surface->blendVertCounts[new_bone_count - 1] == std::numeric_limits<short>::max()) // signed (sp 0x1E1023)
					{
						new_bone_count++;
					}

					auto& out = levels[new_bone_count - 1];
					const auto first_bone = static_cast<unsigned short>(*in++ * 64);
					out.push_back(first_bone);
					for (auto bone = 1u; bone < bone_count; bone++)
					{
						out.push_back(static_cast<unsigned short>(*in++ * 64));
						out.push_back(*in++);
					}

					for (auto bone = bone_count; bone < new_bone_count; bone++)
					{
						out.push_back(first_bone);
						out.push_back(0);
					}

					new_surface->blendVertCounts[new_bone_count - 1]++;
					in++;
				}
			}

			std::vector<unsigned short> blend_verts;
			for (const auto& level : levels)
			{
				blend_verts.insert(blend_verts.end(), level.begin(), level.end());
			}

			if (blend_verts.empty())
			{
				return;
			}

			new_surface->blendVertsTable = allocator.allocate_array<target::BlendVertsUnknown>(surface->vertCount);
			new_surface->blendVerts = allocator.allocate_array<unsigned short>(blend_verts.size());
			std::ranges::copy(blend_verts, new_surface->blendVerts);
			generate_blend_verts_table(new_surface);
		}

		void convert_rigid_vert_lists(const XSurface* surface, target::XSurface* new_surface, utils::memory::allocator& allocator)
		{
			if (!surface->rigidVertLists || !surface->rigidVertListCount)
			{
				return;
			}

			new_surface->rigidVertListCount = surface->rigidVertListCount;
			new_surface->rigidVertLists = allocator.allocate_array<target::XRigidVertList>(surface->rigidVertListCount);
			for (auto i = 0; i < surface->rigidVertListCount; i++)
			{
				const auto& list = surface->rigidVertLists[i];
				auto& new_list = new_surface->rigidVertLists[i];
				new_list.boneOffset = static_cast<unsigned short>(list.boneOffsetIndex * 64);
				new_list.vertCount = list.vertCount;
				new_list.triOffset = list.triOffset;
				new_list.triCount = list.triCount;
				if (list.collisionTree)
				{
					const auto* tree = list.collisionTree;
					auto* new_tree = allocator.allocate<target::XSurfaceCollisionTree>();
					std::memcpy(new_tree->trans, tree->trans, sizeof(new_tree->trans));
					std::memcpy(new_tree->scale, tree->scale, sizeof(new_tree->scale));
					new_tree->nodeCount = tree->nodeCount;
					new_tree->nodes = reinterpret_cast<target::XSurfaceCollisionNode*>(tree->nodes);
					new_tree->leafCount = tree->leafCount;
					new_tree->leafs = reinterpret_cast<target::XSurfaceCollisionLeaf*>(tree->leafs);
					new_list.collisionTree = new_tree;
				}
			}
		}

		const SHProbeSimplexData1* get_vertex_probes(const XSurface& surface, const int vertex)
		{
			const auto& data = surface.shProbeSimplexVertData;
			if (!data.data || !(surface.flags & SURF_FLAG_SECONDUV))
			{
				return nullptr;
			}

			return surface.flags & SURF_FLAG_MAYHEM_SELFVIS ? &data.data0[vertex].probes : &data.data1[vertex];
		}

		void convert_reactive_vertex_probes(const XSurface* surface, target::XSurface* new_surface)
		{
			new_surface->flags &= ~(SURF_FLAG_SKINNED | SURF_FLAG_LIGHTMAP_COORDS);
			for (auto i = 0; i < surface->vertCount; i++)
			{
				const auto tuple = add_vertex_probe_tuple(*surface, i);
				const auto index = tuple <= std::numeric_limits<std::uint16_t>::max() ? tuple : 0;
				auto& color = new_surface->verts0.packedMotionVerts0[i].pieceIndex;
				color.array[0] = static_cast<unsigned char>(index);
				color.array[3] = static_cast<unsigned char>(index >> 8);
			}
		}

		void convert_vertex_probes(const XSurface* surface, target::XSurface* new_surface, utils::memory::allocator& allocator)
		{
			new_surface->flags &= ~SURF_FLAG_SKINNED;
			new_surface->flags |= SURF_FLAG_LIGHTMAP_COORDS;
			new_surface->lmapUnwrap = allocator.allocate_array<target::alignVertBufFloat16Vec2_t>(surface->vertCount);
			for (auto i = 0; i < surface->vertCount; i++)
			{
				const auto texcoord = map_data::encode_probe_tuple(add_vertex_probe_tuple(*surface, i));
				new_surface->lmapUnwrap[i][0] = texcoord[0];
				new_surface->lmapUnwrap[i][1] = texcoord[1];
			}
		}

		void convert_lightmap_coords(const XSurface* surface, target::XSurface* new_surface, utils::memory::allocator& allocator)
		{
			if (!surface->lmapUnwrap || !(surface->flags & SURF_FLAG_LIGHTMAP_COORDS))
			{
				new_surface->flags &= ~SURF_FLAG_LIGHTMAP_COORDS;
				return;
			}

			new_surface->lmapUnwrap = allocator.allocate_array<target::alignVertBufFloat16Vec2_t>(surface->vertCount);
			for (auto i = 0; i < surface->vertCount; i++)
			{
				new_surface->lmapUnwrap[i][0] = half_float::float_to_half(surface->lmapUnwrap[i][0]);
				new_surface->lmapUnwrap[i][1] = half_float::float_to_half(surface->lmapUnwrap[i][1]);
			}
		}

		void convert_surface(const XSurface* surface, target::XSurface* new_surface, const surface_kind kind, const unsigned int vertex_lighting_index,
			utils::memory::allocator& allocator)
		{
			new_surface->flags = convert_flags(surface->flags);
			new_surface->vertCount = surface->vertCount;
			new_surface->triCount = surface->triCount;

			new_surface->triIndices = reinterpret_cast<target::Face*>(surface->triIndices);
			new_surface->triIndices2 = allocator.allocate_array<target::Face>(surface->triCount);
			std::memcpy(new_surface->triIndices2, surface->triIndices, surface->triCount * sizeof(target::Face));

			convert_vertices(surface, new_surface, kind, allocator);
			convert_rigid_vert_lists(surface, new_surface, allocator);
			if (kind == surface_kind::native_static)
			{
				convert_vertex_probes(surface, new_surface, allocator);
			}
			else if (kind == surface_kind::native_reactive)
			{
				convert_reactive_vertex_probes(surface, new_surface);
			}
			else
			{
				convert_blend_verts(surface, new_surface, allocator);
				convert_lightmap_coords(surface, new_surface, allocator);
			}

			new_surface->vertexLightingIndex = vertex_lighting_index;
			std::memcpy(new_surface->partBits, surface->partBits, sizeof(new_surface->partBits));
		}

		target::XModelSurfs* convert(const XModelSurfs* asset, const char* name, unsigned int vertex_lighting_index,
			const std::vector<surface_kind>& kinds, const target::XSurface* extra_surface, utils::memory::allocator& allocator)
		{
			static_assert(sizeof(target::XSurfaceCollisionNode) == sizeof(XSurfaceCollisionNode));
			static_assert(sizeof(target::XSurfaceCollisionLeaf) == sizeof(XSurfaceCollisionLeaf));
			static_assert(sizeof(target::Face) == sizeof(Face));

			const auto new_asset = allocator.allocate<target::XModelSurfs>();
			new_asset->name = name;
			new_asset->surfs = allocator.allocate_array<target::XSurface>(asset->numsurfs + (extra_surface ? 1 : 0));
			std::memcpy(new_asset->partBits, asset->partBits, sizeof(new_asset->partBits));

			for (auto i = 0; i < asset->numsurfs; i++)
			{
				if (kinds[i] == surface_kind::removed)
				{
					continue;
				}

				convert_surface(&asset->surfs[i], &new_asset->surfs[new_asset->numsurfs++], kinds[i], vertex_lighting_index, allocator);
				vertex_lighting_index += asset->surfs[i].vertCount;
			}

			if (extra_surface)
			{
				auto& surface = new_asset->surfs[new_asset->numsurfs++];
				surface = *extra_surface;
				surface.vertexLightingIndex = vertex_lighting_index;
				for (auto i = 0; i < 8; i++)
				{
					new_asset->partBits[i] |= surface.partBits[i];
				}
			}

			return new_asset;
		}
	}

	float get_binormal_sign(const std::uint32_t packed_tangent)
	{
		return (packed_tangent >> 30) >= 2 ? -1.0f : 1.0f;
	}

	std::uint32_t add_vertex_probe_tuple(const XSurface& surface, const int vertex)
	{
		const auto* probes = get_vertex_probes(surface, vertex);
		return probes ? map_data::add_probe_tuple(std::to_array(probes->probeIndices), std::to_array(probes->probeWeights)) : 0;
	}

	std::string dump(const XModelSurfs* asset, const std::string& suffix, unsigned int vertex_lighting_index, const std::vector<surface_kind>& kinds,
		const target::XSurface* extra_surface)
	{
		const auto name = asset->name + suffix;
		const auto key = std::make_pair(name, kinds);
		if (const auto entry = dumped_surfs.find(key); entry != dumped_surfs.end() && !extra_surface)
		{
			return entry->second;
		}

		const auto uses = name_uses[name]++;
		const auto new_name = uses ? std::format("{}_{}", name, uses) : name;
		utils::memory::allocator allocator;
		target::xsurface::dump(convert(asset, new_name.data(), vertex_lighting_index, kinds, extra_surface, allocator));
		if (!extra_surface)
		{
			dumped_surfs.emplace(key, new_name);
		}

		return new_name;
	}
}
