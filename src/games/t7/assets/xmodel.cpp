#include <std_include.hpp>
#include "xmodel.hpp"

namespace zonetool::t7
{
	namespace
	{
		void read_shared(auto& reader, XSurfaceShared*& field)
		{
			if (const auto shared = reader.read_single(field, 15))
			{
				if (shared->flags & 1)
				{
					reader.push_stream(XFILE_BLOCK_STREAMER);
				}
				else
				{
					reader.push_stream(XFILE_BLOCK_PHYSICAL);
				}

				reader.read_array(shared->data, 0xFF, shared->dataSize);
				reader.pop_stream();
			}
		}

		void read_collision_tree(auto& reader, XSurfaceCollisionTree*& field)
		{
			if (const auto tree = reader.read_single(field, 7))
			{
				reader.push_stream(XFILE_BLOCK_MEMMAPPED);
				reader.read_array(tree->nodes, 15, tree->nodeCount);
				reader.pop_stream();

				reader.push_stream(XFILE_BLOCK_MEMMAPPED);
				reader.read_array(tree->leafs, 1, tree->leafCount);
				reader.pop_stream();
			}
		}

		void read_surface(auto& reader, XSurface* surface)
		{
			read_shared(reader, surface->shared);
			if (const auto lists = reader.read_array(surface->vertList, 7, surface->vertListCount))
			{
				for (auto i = 0; i < surface->vertListCount; i++)
				{
					read_collision_tree(reader, lists[i].collisionTree);
				}
			}
		}

		void read_mesh_materials(auto& reader, XModel* asset)
		{
			if (const auto entries = reader.read_inline_array(asset->meshMaterials, 7, asset->numLods))
			{
				for (auto i = 0; i < asset->numLods; i++)
				{
					reader.read_asset_array(ASSET_TYPE_MATERIAL, entries[i].materials, entries[i].numMaterials);
					reader.read_array(entries[i].himipInvSqRadii, 3, entries[i].numMaterials);
				}
			}
		}

		void read_brush(auto& reader, BrushWrapper*& field)
		{
			if (const auto brush = reader.read_single(field, 15))
			{
				if (const auto sides = reader.read_array(brush->sides, 7, brush->numsides))
				{
					for (auto i = 0u; i < brush->numsides; i++)
					{
						reader.read_single(sides[i].plane, 3);
					}
				}

				reader.read_array(brush->verts, 3, brush->numverts);
				reader.read_array(brush->planes, 3, brush->numsides);
			}
		}

		void read_collmaps(auto& reader, XModel* asset)
		{
			if (const auto collmaps = reader.read_inline_array(asset->collmaps, 7, asset->numCollmaps))
			{
				for (auto i = 0; i < asset->numCollmaps; i++)
				{
					const auto list = reader.read_single(collmaps[i].geomList, 7);
					if (!list)
					{
						continue;
					}

					if (const auto geoms = reader.read_array(list->geoms, 15, list->count))
					{
						for (auto j = 0u; j < list->count; j++)
						{
							read_brush(reader, geoms[j].brush);
						}
					}
				}
			}
		}

		void read_submodels(auto& reader, XModel* asset)
		{
			if (const auto submodels = reader.read_inline_array(asset->submodels, 7, asset->numSubmodels))
			{
				for (auto i = 0; i < asset->numSubmodels; i++)
				{
					reader.read_asset(ASSET_TYPE_XMODEL, submodels[i].model);
					reader.read_script_string(submodels[i].boneName);
				}
			}
		}
	}

	void phys_preset::read(auto& reader, PhysPreset* asset)
	{
		reader.read_string(asset->name);
		reader.read_string(asset->sndAliasPrefix);
		reader.read_asset(ASSET_TYPE_FX, asset->trailFX);
		reader.read_asset(ASSET_TYPE_IMPACT_FX, asset->impactFX);
		reader.read_asset(ASSET_TYPE_IMPACT_SOUND, asset->impactSounds);
	}

	void phys_constraints::read(auto& reader, PhysConstraints* asset)
	{
		reader.read_string(asset->name);
		for (auto& constraint : asset->data)
		{
			reader.read_script_string(constraint.targetname);
			reader.read_script_string(constraint.target_ent1);
			reader.read_script_string(constraint.target_bone1);
			reader.read_script_string(constraint.target_ent2);
			reader.read_script_string(constraint.target_bone2);
			reader.read_asset(ASSET_TYPE_MATERIAL, constraint.material);
		}
	}

	void xmodel_mesh::read(auto& reader, XModelMesh* asset)
	{
		reader.read_string(asset->name);
		read_shared(reader, asset->shared);
		if (const auto surfaces = reader.read_array(asset->surfs, 15, asset->numSurfs))
		{
			for (auto i = 0; i < asset->numSurfs; i++)
			{
				read_surface(reader, &surfaces[i]);
			}
		}
	}

	void xmodel::read(auto& reader, XModel* asset)
	{
		const auto bone_count = asset->numBones + asset->numCosmeticBones;
		const auto child_count = bone_count - asset->numRootBones;

		reader.read_string(asset->name);
		reader.read_script_string_array(asset->boneNames, bone_count);
		reader.read_array(asset->parentList, 0, child_count);
		reader.read_array(asset->tagAngles, 3, child_count);
		reader.read_array(asset->tagPositions, 3, child_count);
		reader.read_array(asset->partClassification, 0, bone_count);
		reader.read_array(asset->baseMat, 3, bone_count);

		for (auto& mesh : asset->meshes)
		{
			reader.read_asset(ASSET_TYPE_XMODELMESH, mesh);
		}

		read_mesh_materials(reader, asset);
		if (const auto surfs = reader.read_inline_array(asset->collSurfs, 7, asset->numCollSurfs))
		{
			for (auto i = 0; i < asset->numCollSurfs; i++)
			{
				reader.read_inline_array(surfs[i].collTris, 3, surfs[i].numCollTris);
			}
		}

		reader.read_array(asset->boneInfo, 3, asset->numBones);
		reader.read_asset(ASSET_TYPE_XMODELMESH, asset->collLod);
		reader.read_asset(ASSET_TYPE_PHYSPRESET, asset->physPreset);
		read_collmaps(reader, asset);
		reader.read_asset(ASSET_TYPE_PHYSCONSTRAINTS, asset->physConstraints);
		read_submodels(reader, asset);
	}
}

namespace zonetool::t7
{
	template void phys_preset::read(zone_reader&, PhysPreset*);
	template void phys_preset::read(zone_script_writer&, PhysPreset*);
	template void phys_constraints::read(zone_reader&, PhysConstraints*);
	template void phys_constraints::read(zone_script_writer&, PhysConstraints*);
	template void xmodel_mesh::read(zone_reader&, XModelMesh*);
	template void xmodel_mesh::read(zone_script_writer&, XModelMesh*);
	template void xmodel::read(zone_reader&, XModel*);
	template void xmodel::read(zone_script_writer&, XModel*);
}
