#include <std_include.hpp>
#include "xmodel.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
{
	namespace
	{
		void read_surface(zone_reader& reader, XSurface*& field)
		{
			const auto surface = reader.read_array(field, 15);
			if (!surface)
			{
				return;
			}

			reader.push_stream((surface->flags & XSURFACE_FLAG_STREAMED) ? XFILE_BLOCK_STREAMER : XFILE_BLOCK_PHYSICAL);
			reader.read_array(surface->meshData, 255, surface->meshDataSize);
			reader.pop_stream();

			reader.read_array(surface->boneNames, 3, surface->boneCount);
			reader.read_array(surface->boneRefs, 3, surface->boneCount);
		}

		void read_materials(zone_reader& reader, XModel* asset)
		{
			const auto materials = reader.read_array(asset->meshMaterials, 7, asset->lodCount);
			for (auto i = 0u; materials && i < asset->lodCount; i++)
			{
				check_layout(reader, materials[i], {&materials[i].materials, &materials[i].himipInvSqRadii});
				reader.read_asset_array(ASSET_TYPE_MATERIAL, materials[i].materials, materials[i].materialCount);
				reader.read_array(materials[i].himipInvSqRadii, 3, materials[i].materialCount);
			}
		}

		void read_havok_blob(zone_reader& reader, HavokBlobPointer*& field)
		{
			if (const auto blob = reader.read_array(field, 7))
			{
				reader.push_stream(XFILE_BLOCK_MEMMAPPED);
				reader.read_array(blob->data, 0, blob->size);
				reader.pop_stream();
			}
		}

		void read_collision_surfaces(zone_reader& reader, XModel* asset)
		{
			const auto surfaces = reader.read_array(asset->collisionSurfaces, 7, asset->collisionSurfaceCount);
			for (auto i = 0u; surfaces && i < asset->collisionSurfaceCount; i++)
			{
				check_layout(reader, surfaces[i], {&surfaces[i].triangles, &surfaces[i].blob});
				reader.push_stream(XFILE_BLOCK_MEMMAPPED);
				reader.read_array(surfaces[i].triangles, 3, surfaces[i].triangleCount);
				reader.pop_stream();
				read_havok_blob(reader, surfaces[i].blob);
			}
		}

		void read_collision_list(zone_reader& reader, XModelCollisionList*& field)
		{
			const auto list = reader.read_array(field, 7);
			if (!list)
			{
				return;
			}

			const auto entries = reader.read_array(list->entries, 7, list->entryCount);
			for (auto i = 0u; entries && i < list->entryCount; i++)
			{
				if (const auto geometry = reader.read_array(entries[i].geometry, 15))
				{
					reader.read_array(geometry->planes, 3, geometry->planeCount);
					reader.push_stream(XFILE_BLOCK_MEMMAPPED);
					reader.read_array(geometry->vertices, 3, geometry->vertexCount);
					reader.pop_stream();
				}
				reader.read_array(entries[i].transform, 15);
			}
			read_havok_blob(reader, list->blob);
		}
	}

	void xmodel_mesh::read(zone_reader& reader, XModelMesh* asset)
	{
		check_layout(reader, *asset, {&asset->entries, &asset->surface, &asset->extents});
		reader.read_array(asset->extents, 3);
		read_surface(reader, asset->surface);

		const auto entries = reader.read_array(asset->entries, 7, asset->entryCount);
		for (auto i = 0; entries && i < asset->entryCount; i++)
		{
			check_layout(reader, entries[i], {&entries[i].surface, &entries[i].vertLists, &entries[i].extents});
			read_surface(reader, entries[i].surface);
			reader.read_array(entries[i].extents, 3);
			reader.read_array(entries[i].vertLists, 1, entries[i].vertListCount);
		}
	}

	void xmodel::read(zone_reader& reader, XModel* asset)
	{
		check_layout(reader, *asset, {&asset->boneNames, &asset->extraBones, &asset->parentList, &asset->quats, &asset->trans,
			&asset->partClassification, &asset->baseMat, &asset->boneInfo, &asset->collisionSurfaces, &asset->physPreset, &asset->collisions,
			&asset->physConstraints, &asset->submodels, &asset->meshes[0], &asset->meshes[1], &asset->meshes[2], &asset->meshes[3],
			&asset->meshes[4], &asset->meshes[5], &asset->meshes[6], &asset->meshes[7], &asset->meshMaterials, &asset->extents});

		const auto bone_count = asset->boneCount + asset->cosmeticBoneCount;
		const auto child_count = bone_count - asset->rootBoneCount;
		reader.read_array(asset->boneNames, 3, bone_count);
		reader.read_array(asset->extraBones, 3, asset->boneCount);
		reader.read_array(asset->parentList, 0, child_count);
		reader.read_array(asset->quats, 7, child_count);
		reader.read_array(asset->trans, 3, child_count);
		reader.read_array(asset->partClassification, 0, bone_count);
		reader.read_array(asset->baseMat, 15, bone_count);

		for (auto& mesh : asset->meshes)
		{
			reader.read_asset(ASSET_TYPE_XMODELMESH, mesh);
		}

		read_materials(reader, asset);
		read_collision_surfaces(reader, asset);
		reader.read_array(asset->boneInfo, 3, asset->boneCount);
		reader.read_array(asset->extents, 3);
		reader.read_asset(ASSET_TYPE_PHYSPRESET, asset->physPreset);

		const auto collisions = reader.read_array(asset->collisions, 7, asset->collisionCount);
		for (auto i = 0u; collisions && i < asset->collisionCount; i++)
		{
			check_layout(reader, collisions[i], {&collisions[i].list, &collisions[i].bones});
			read_collision_list(reader, collisions[i].list);
			reader.read_array(collisions[i].bones, 3, collisions[i].boneCount);
		}

		reader.read_asset(ASSET_TYPE_PHYSCONSTRAINTS, asset->physConstraints);

		const auto submodels = reader.read_array(asset->submodels, 7, asset->submodelCount);
		for (auto i = 0u; submodels && i < asset->submodelCount; i++)
		{
			check_layout(reader, submodels[i], {&submodels[i].model});
			reader.read_asset(ASSET_TYPE_XMODEL, submodels[i].model);
		}
	}

	void group_lod_model::read(zone_reader& reader, GroupLodModel* asset)
	{
		check_layout(reader, *asset, {&asset->model, &asset->meshes});
		reader.read_asset(ASSET_TYPE_XMODEL, asset->model);
		reader.read_asset_array(ASSET_TYPE_XMODELMESH, asset->meshes, asset->meshCount);
	}
}
