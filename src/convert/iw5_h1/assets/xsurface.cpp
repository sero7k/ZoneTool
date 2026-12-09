#include <std_include.hpp>

#include "../include.hpp"
#include "xsurface.hpp"

#include <h1/assets/xsurface.hpp>

namespace zonetool::iw5::converter::h1
{
	namespace xsurface
	{
		namespace
		{
			unsigned int blend_vert_shorts(const short counts[4])
			{
				return counts[0] + 3u * counts[1] + 5u * counts[2] + 7u * counts[3];
			}

			void convert_blend_verts(const zonetool::iw5::XSurface* source, zonetool::h1::XSurface* target,
				utils::memory::allocator& allocator)
			{
				const auto count = blend_vert_shorts(source->vertInfo.vertCount);
				if (!count)
				{
					return;
				}

				target->blendVerts = allocator.allocate_array<zonetool::h1::XBlendInfo>(count);
				std::memcpy(target->blendVerts, source->vertInfo.vertsBlend.get(), count * sizeof(unsigned short));

				target->blendVertsTable = allocator.allocate_array<zonetool::h1::BlendVertsUnknown>(source->vertCount);
				const auto blend = target->blendVerts;
				unsigned int in = 0;
				unsigned int out = 0;
				for (auto weights = 0; weights < 4; weights++)
				{
					for (auto vert = 0; vert < source->vertInfo.vertCount[weights]; vert++)
					{
						auto& entry = target->blendVertsTable[out++];
						entry.b[0] = blend[in] / 64;
						for (auto extra = 0; extra < weights; extra++)
						{
							entry.b[1 + extra] = blend[in + 1 + extra * 2] / 64;
							entry.b[8 + extra] = blend[in + 2 + extra * 2];
						}

						entry.blendVertCountIndex = static_cast<unsigned short>(weights + 1);
						in += 1 + weights * 2;
					}
				}
			}

			void convert_vertices(const zonetool::iw5::XSurface* source, zonetool::h1::XSurface* target,
				utils::memory::allocator& allocator)
			{
				static_assert(sizeof(zonetool::iw5::GfxPackedVertex) == sizeof(zonetool::h1::GfxPackedVertex));

				const auto verts = source->verts0.packedVerts0.get();
				const auto new_verts = allocator.allocate_array<zonetool::h1::GfxPackedVertex>(source->vertCount);
				target->verts0.packedVerts0 = new_verts;
				target->unknown0 = allocator.allocate_array<zonetool::h1::UnknownXSurface0>(source->vertCount);

				for (unsigned short i = 0; i < source->vertCount; i++)
				{
					auto& vert = new_verts[i];
					std::memcpy(vert.xyz, verts[i].xyz, sizeof(vert.xyz));
					vert.binormalSign = verts[i].binormalSign;

					float texture_coordinates[2]{};
					PackedVec::Vec2UnpackTexCoords(verts[i].texCoord.packed, texture_coordinates);
					std::swap(texture_coordinates[0], texture_coordinates[1]);
					vert.texCoord.packed = PackedVec::Vec2PackTexCoords(texture_coordinates);

					float normal[3]{};
					PackedVec::Vec3UnpackUnitVec_T6(reinterpret_cast<const std::uint8_t*>(verts[i].normal.array), normal);
					vert.normal.packed = PackedVec::Vec3PackUnitVec_H1(normal);

					float tangent[3]{};
					PackedVec::Vec3UnpackUnitVec_T6(reinterpret_cast<const std::uint8_t*>(verts[i].tangent.array), tangent);
					vert.tangent.packed = PackedVec::Vec3PackUnitVec_H1(tangent);

					vert.color.array[0] = verts[i].color.array[2];
					vert.color.array[1] = verts[i].color.array[1];
					vert.color.array[2] = verts[i].color.array[0];
					vert.color.array[3] = verts[i].color.array[3];

					std::memcpy(target->unknown0[i].xyz, vert.xyz, sizeof(vert.xyz));
					target->unknown0[i].normal = vert.normal;
				}
			}

			void convert_rigid_vert_lists(const zonetool::iw5::XSurface* source, zonetool::h1::XSurface* target,
				utils::memory::allocator& allocator)
			{
				if (!source->vertListCount)
				{
					return;
				}

				static_assert(sizeof(zonetool::iw5::XSurfaceCollisionNode) == sizeof(zonetool::h1::XSurfaceCollisionNode));
				static_assert(sizeof(zonetool::iw5::XSurfaceCollisionLeaf) == sizeof(zonetool::h1::XSurfaceCollisionLeaf));

				const auto lists = source->vertList.get();
				target->rigidVertLists = allocator.allocate_array<zonetool::h1::XRigidVertList>(source->vertListCount);
				for (unsigned int i = 0; i < source->vertListCount; i++)
				{
					auto& list = target->rigidVertLists[i];
					list.boneOffset = lists[i].boneOffset;
					list.vertCount = lists[i].vertCount;
					list.triOffset = lists[i].triOffset;
					list.triCount = lists[i].triCount;

					const auto tree = lists[i].collisionTree.get();
					if (!tree)
					{
						continue;
					}

					list.collisionTree = allocator.allocate<zonetool::h1::XSurfaceCollisionTree>();
					std::memcpy(list.collisionTree->trans, tree->trans, sizeof(tree->trans));
					std::memcpy(list.collisionTree->scale, tree->scale, sizeof(tree->scale));
					list.collisionTree->nodeCount = tree->nodeCount;
					list.collisionTree->nodes = allocator.allocate_array<zonetool::h1::XSurfaceCollisionNode>(tree->nodeCount);
					std::memcpy(list.collisionTree->nodes, tree->nodes.get(), sizeof(zonetool::h1::XSurfaceCollisionNode) * tree->nodeCount);
					list.collisionTree->leafCount = tree->leafCount;
					list.collisionTree->leafs = allocator.allocate_array<zonetool::h1::XSurfaceCollisionLeaf>(tree->leafCount);
					std::memcpy(list.collisionTree->leafs, tree->leafs.get(), sizeof(zonetool::h1::XSurfaceCollisionLeaf) * tree->leafCount);
				}
			}

			void convert_surface(const zonetool::iw5::XSurface* source, zonetool::h1::XSurface* target,
				utils::memory::allocator& allocator)
			{
				if (source->flags & zonetool::iw5::SURF_FLAG_VERTCOL_GREY)
				{
					target->flags |= zonetool::h1::SURF_FLAG_VERTCOL_GREY;
				}

				if (source->flags & zonetool::iw5::SURF_FLAG_VERTCOL_NONE)
				{
					target->flags |= zonetool::h1::SURF_FLAG_VERTCOL_NONE;
				}

				if (source->flags & zonetool::iw5::SURF_FLAG_SKINNED)
				{
					target->flags |= zonetool::h1::SURF_FLAG_SKINNED;
				}

				target->vertCount = source->vertCount;
				target->triCount = source->triCount;
				target->rigidVertListCount = static_cast<unsigned char>(source->vertListCount);
				for (auto i = 0; i < 4; i++)
				{
					target->blendVertCounts[i] = source->vertInfo.vertCount[i];
				}

				static_assert(sizeof(zonetool::h1::Face) == sizeof(unsigned short[3]));
				target->triIndices = reinterpret_cast<zonetool::h1::Face*>(source->triIndices.get());
				target->triIndices2 = allocator.allocate_array<zonetool::h1::Face>(source->triCount);
				std::memcpy(target->triIndices2, target->triIndices, sizeof(zonetool::h1::Face) * source->triCount);

				convert_vertices(source, target, allocator);
				convert_blend_verts(source, target, allocator);
				convert_rigid_vert_lists(source, target, allocator);

				std::memcpy(target->partBits, source->partBits, sizeof(source->partBits));
			}
		}

		zonetool::h1::XModelSurfs* convert(zonetool::iw5::XModelSurfs* asset, utils::memory::allocator& allocator)
		{
			const auto new_asset = allocator.allocate<zonetool::h1::XModelSurfs>();
			new_asset->name = asset->name.get();
			new_asset->numsurfs = asset->numsurfs;
			std::memcpy(new_asset->partBits, asset->partBits, sizeof(asset->partBits));

			new_asset->surfs = allocator.allocate_array<zonetool::h1::XSurface>(asset->numsurfs);
			for (unsigned short i = 0; i < asset->numsurfs; i++)
			{
				convert_surface(&asset->surfs.get()[i], &new_asset->surfs[i], allocator);
			}

			return new_asset;
		}

		void dump(zonetool::iw5::XModelSurfs* asset)
		{
			utils::memory::allocator allocator;
			zonetool::h1::xsurface::dump(convert(asset, allocator));
		}
	}
}
