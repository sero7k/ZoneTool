#include <std_include.hpp>
#include "xmodel.hpp"

namespace zonetool::t8::converter::t9::xmodel
{
	namespace
	{
		namespace target = zonetool::t9;

		target::XModelMesh* convert_mesh(const XModelMesh* source, converted_assets& assets)
		{
			const auto* asset = resolve(ASSET_TYPE_XMODELMESH, source);
			if (!asset || !asset->surface || !asset->entries)
			{
				return nullptr;
			}

			const auto [converted, is_new] = assets.add<target::XModelMesh>(asset);
			if (!is_new)
			{
				return converted;
			}

			auto& allocator = assets.allocator;
			converted->name = convert_name(asset->name);
			converted->streamKey = asset->streamKey;
			auto* surface = converted->surface = allocator.allocate<target::XSurface>();
			surface->flags = asset->surface->flags;
			surface->vertCount = asset->surface->vertCount;
			surface->skinVertCount = asset->surface->skinVertCount;
			surface->indexCount = asset->surface->indexCount;
			surface->meshData = asset->surface->meshData;
			surface->meshDataSize = asset->surface->meshDataSize;
			surface->positionOffset = asset->surface->positionOffset;
			surface->vertexOffset = asset->surface->vertexOffset;
			surface->weightsOffset = asset->surface->weightsOffset;
			converted->entryCount = asset->entryCount;
			converted->entries = allocator.allocate_array<target::XModelMeshEntry>(asset->entryCount);
			for (auto i = 0u; i < asset->entryCount; i++)
			{
				const auto& entry = asset->entries[i];
				converted->entries[i].vertCount = entry.vertCount;
				converted->entries[i].triCount = entry.triCount;
				converted->entries[i].flags = entry.flags;
				converted->entries[i].vertexStart = entry.vertexStart;
				converted->entries[i].indexStart = entry.indexStart;
				converted->entries[i].surface = surface;
			}

			return converted;
		}

		target::XSkeleton* convert_skeleton(const XModel* asset, utils::memory::allocator& allocator)
		{
			auto* skeleton = allocator.allocate<target::XSkeleton>();
			const auto bone_count = static_cast<std::uint32_t>(asset->boneCount) + asset->cosmeticBoneCount;
			skeleton->name = convert_name(asset->name);
			skeleton->numBones = asset->boneCount;
			skeleton->numCosmeticBones = asset->cosmeticBoneCount;
			skeleton->numRootBones = asset->rootBoneCount;
			skeleton->boneNames = reinterpret_cast<target::scr_string_t*>(asset->boneNames);
			skeleton->baseMat = reinterpret_cast<target::DObjAnimMat*>(asset->baseMat);
			skeleton->parentList = allocator.allocate_array<std::uint16_t>(bone_count);
			for (auto i = 0u; asset->parentList && i + asset->rootBoneCount < bone_count; i++)
			{
				const auto bone = i + asset->rootBoneCount;
				skeleton->parentList[i] = static_cast<std::uint16_t>(bone < asset->boneCount ? asset->parentList[i] : bone - asset->parentList[i]);
			}

			return skeleton;
		}
	}

	target::XModel* convert(const XModel* source, converted_assets& assets)
	{
		const auto* asset = resolve(ASSET_TYPE_XMODEL, source);
		if (!asset)
		{
			return nullptr;
		}

		const auto [converted, is_new] = assets.add<target::XModel>(asset);
		if (!is_new)
		{
			return converted;
		}

		auto& allocator = assets.allocator;
		converted->name = convert_name(asset->name);
		converted->numLods = static_cast<std::uint16_t>(std::min<std::uint32_t>(asset->lodCount, 8));
		std::copy_n(asset->averageTriArea, 8, converted->lodThresholds);
		converted->skeleton = convert_skeleton(asset, allocator);
		converted->lodMaterials = allocator.allocate_array<target::XModelLodMaterials>(converted->numLods);
		for (auto lod = 0u; lod < converted->numLods; lod++)
		{
			converted->meshes[lod] = convert_mesh(asset->meshes[lod], assets);
			if (!asset->meshMaterials)
			{
				continue;
			}

			const auto& materials = asset->meshMaterials[lod];
			converted->lodMaterials[lod].count = materials.materialCount;
			converted->lodMaterials[lod].materials = allocator.allocate_array<target::Material*>(materials.materialCount);
			for (auto i = 0u; materials.materials && i < materials.materialCount; i++)
			{
				converted->lodMaterials[lod].materials[i] = material::convert(materials.materials[i], assets);
			}
		}

		converted->attachmentCount = static_cast<std::int8_t>(asset->submodelCount);
		converted->attachments = allocator.allocate_array<target::XModelAttachment>(asset->submodelCount);
		for (auto i = 0u; asset->submodels && i < asset->submodelCount; i++)
		{
			const auto& submodel = asset->submodels[i];
			converted->attachments[i].model = convert(submodel.model, assets);
			converted->attachments[i].tag = submodel.boneName;
			std::copy_n(submodel.trans, 3, converted->attachments[i].origin);
			std::copy_n(submodel.rot, 3, converted->attachments[i].angles);
		}

		return converted;
	}
}
