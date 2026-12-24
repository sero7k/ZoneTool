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

			const auto bone_count = surface->boneCounts[0] + surface->boneCounts[1];
			reader.read_array(surface->boneNames, 3, bone_count);
			reader.read_array(surface->boneRefs, 3, bone_count);
			reader.read_array(surface->boneData, 3, bone_count);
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
			reader.read_array(entries[i].vertLists, 1, entries[i].vertListCount);
			read_surface(reader, entries[i].surface);
			reader.read_array(entries[i].extents, 3);
		}
	}

	void xmodel::read(zone_reader& reader, XModel* asset)
	{
		check_layout(reader, *asset, {&asset->physConstraints, &asset->submodels, &asset->meshes[0], &asset->meshes[1], &asset->meshes[2],
			&asset->meshes[3], &asset->meshes[4], &asset->meshes[5], &asset->meshes[6], &asset->meshes[7], &asset->meshMaterials});

		if (asset->lodCount > std::size(asset->meshes))
		{
			throw std::runtime_error(std::format("{} lods", asset->lodCount));
		}

		for (auto& mesh : asset->meshes)
		{
			reader.read_asset(ASSET_TYPE_XMODELMESH, mesh);
		}

		const auto materials = reader.read_array(asset->meshMaterials, 7, asset->lodCount);
		for (auto i = 0u; materials && i < asset->lodCount; i++)
		{
			check_layout(reader, materials[i], {&materials[i].materials, &materials[i].himipInvSqRadii});
			reader.read_asset_array(ASSET_TYPE_MATERIAL, materials[i].materials, materials[i].materialCount);
			reader.read_array(materials[i].himipInvSqRadii, 3, materials[i].materialCount);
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
