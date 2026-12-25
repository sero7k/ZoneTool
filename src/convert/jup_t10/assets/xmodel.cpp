#include <std_include.hpp>

#include "../include.hpp"
#include "material.hpp"
#include "xmodel.hpp"

#include <zone/script_strings.hpp>

namespace zonetool::jup::converter::t10::xmodel
{
	namespace
	{
		namespace target = zonetool::t10;

		const std::unordered_map<std::uint32_t, std::string>& known_bone_names()
		{
			static const auto names = []
			{
				std::unordered_map<std::uint32_t, std::string> result;
				for (auto id = 1u; const auto* string = SL_ConvertToString(id); id++)
				{
					result.try_emplace(bone_hash_32(string), string);
				}
				result.try_emplace(bone_hash_32("tag_origin"), "tag_origin");
				return result;
			}();
			return names;
		}

		template <typename T>
		T* copy_array(const T* source, const std::size_t count, utils::memory::allocator& allocator)
		{
			if (!source || !count)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<T>(count);
			std::memcpy(result, source, count * sizeof(T));
			return result;
		}

		target::XModelSkeleton* convert_skeleton(const std::string& name, const XModelSkeleton* skeleton, utils::memory::allocator& allocator)
		{
			if (!skeleton)
			{
				return nullptr;
			}

			const auto bone_count = skeleton->numBones + skeleton->numClientBones;
			const auto child_count = bone_count - skeleton->numRootBones;

			const auto result = allocator.allocate<target::XModelSkeleton>();
			result->numBones = skeleton->numBones;
			result->numRootBones = skeleton->numRootBones;
			result->numAimAssistBones = skeleton->numAimAssistBones;
			result->numUnknown48 = skeleton->numUnknown40;
			result->numClientBones = skeleton->numClientBones;

			if (skeleton->numUnknown8)
			{
				ZONETOOL_WARNING("xmodel \"%s\": %u skeleton unknown8 entries have no T10 conversion", name.data(), skeleton->numUnknown8);
			}

			if (skeleton->proceduralBones)
			{
				ZONETOOL_WARNING("xmodel \"%s\": procedural bones have no T10 conversion", name.data());
			}

			if (skeleton->dynamicBones)
			{
				result->dynamicBones = name_reference<target::XAnimDynamicBones>(skeleton->dynamicBones->name.value, allocator);
			}

			auto unresolved = 0u;
			result->aimAssistBones = convert_bone_names(skeleton->aimAssistBones, skeleton->numAimAssistBones, unresolved, allocator);
			result->unknown48 = convert_bone_names(skeleton->unknown40, skeleton->numUnknown40, unresolved, allocator);
			result->parentList = copy_array(skeleton->parentList, child_count, allocator);
			result->quats = copy_array(skeleton->quats, 4 * child_count, allocator);
			result->trans = copy_array(skeleton->trans, 3 * child_count, allocator);
			result->partClassification = copy_array(skeleton->partClassification, skeleton->numBones, allocator);
			result->baseMat = reinterpret_cast<target::DObjAnimMat*>(copy_array(skeleton->baseMat, bone_count, allocator));
			result->boneNames = convert_bone_names(skeleton->boneNames, bone_count, unresolved, allocator);
			result->boneInfo = reinterpret_cast<target::XBoneInfo*>(copy_array(skeleton->boneInfo, bone_count, allocator));

			if (unresolved)
			{
				ZONETOOL_WARNING("xmodel \"%s\": %u bone names have no known string", name.data(), unresolved);
			}

			return result;
		}

		target::XModelPhysics* convert_physics(const std::string& name, const XModelPhysics* physics, utils::memory::allocator& allocator)
		{
			if (!physics)
			{
				return nullptr;
			}

			const auto result = allocator.allocate<target::XModelPhysics>();
			result->physicsUseCategory = physics->physicsUseCategory;

			if (physics->physicsUseCategory == 4)
			{
				if (physics->ragdollAsset)
				{
					ZONETOOL_WARNING("xmodel \"%s\": ragdoll assets have no T10 conversion", name.data());
				}
			}
			else if (physics->physicsAsset)
			{
				result->physicsAsset = name_reference<target::PhysicsAsset>(physics->physicsAsset->name.value, allocator);
			}

			if (physics->physicsFXShape)
			{
				result->physicsFXShape = name_reference<target::PhysicsFXShape>(physics->physicsFXShape->name.value, allocator);
			}

			if (physics->detailCollision)
			{
				result->detailCollision = name_reference<target::XModelDetailCollision>(physics->detailCollision->name.value, allocator);
			}

			if (physics->physicsBoneGraph || physics->numClothAssets || physics->unknown30)
			{
				ZONETOOL_WARNING("xmodel \"%s\": bone graphs, cloth and physics unknown30 have no T10 conversion", name.data());
			}

			return result;
		}

		target::Material** convert_materials(const XModel* asset, utils::memory::allocator& allocator)
		{
			if (!asset->materialHandles || !asset->numsurfs)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<target::Material*>(asset->numsurfs);
			for (auto i = 0u; i < asset->numsurfs; i++)
			{
				if (asset->materialHandles[i])
				{
					result[i] = name_reference<target::Material>(material::reference_model_material(asset->materialHandles[i]), allocator);
				}
			}

			return result;
		}

		target::XModelLodInfo* convert_lods(const XModel* asset, utils::memory::allocator& allocator)
		{
			if (!asset->lodInfo || !asset->numLods)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<target::XModelLodInfo>(asset->numLods);
			std::memcpy(result, asset->lodInfo, asset->numLods * sizeof(target::XModelLodInfo));
			for (auto i = 0u; i < asset->numLods; i++)
			{
				result[i].modelSurfs = asset->lodInfo[i].modelSurfs
					? name_reference<target::XModelSurfs>(asset->lodInfo[i].modelSurfs->name.value, allocator)
					: nullptr;
			}

			return result;
		}

		target::XModelDecalVolumesInfo* convert_decal_volumes(const std::string& name, const XModelDecalVolumesInfo* info,
			utils::memory::allocator& allocator)
		{
			if (!info || !info->decalVolumes || !info->numDecalVolumes)
			{
				return nullptr;
			}

			const auto result = allocator.allocate<target::XModelDecalVolumesInfo>();
			result->numDecalVolumes = info->numDecalVolumes;
			result->decalVolumes = allocator.allocate_array<target::XModelDecalVolume>(info->numDecalVolumes);
			std::memcpy(result->decalVolumes, info->decalVolumes, info->numDecalVolumes * sizeof(target::XModelDecalVolume));
			for (auto i = 0u; i < info->numDecalVolumes; i++)
			{
				const auto& volume = info->decalVolumes[i];
				result->decalVolumes[i].material = volume.material ? name_reference<target::Material>(volume.material->name.value, allocator) : nullptr;
				result->decalVolumes[i].blendMapOverride = nullptr;
				if (volume.blendMapOverride)
				{
					ZONETOOL_WARNING("xmodel \"%s\": decal volume masks have no T10 conversion", name.data());
				}
			}

			return result;
		}

		target::XModelBlendMapInfo* convert_blend_map(const XModelBlendMapInfo* info, utils::memory::allocator& allocator)
		{
			if (!info)
			{
				return nullptr;
			}

			const auto result = allocator.allocate<target::XModelBlendMapInfo>();
			std::memcpy(result, info, sizeof(target::XModelBlendMapInfo));
			result->unknown8 = copy_array(info->unknown8, info->numVerts, allocator);
			result->blendMapData = copy_array(info->blendMapData, info->numVerts, allocator);
			result->blendMapTriData = copy_array(info->blendMapTriData, info->numTris * info->numVerts, allocator);
			return result;
		}

		void warn_dropped_fields(const std::string& name, const XModel* asset)
		{
			if (asset->scriptableMoverDef)
			{
				ZONETOOL_WARNING("xmodel \"%s\": the scriptable mover def has no T10 conversion", name.data());
			}

			if (asset->reactiveMotionInfo || asset->blendShapeInfo || asset->mdaoVolumes || asset->materialAnimation || asset->unknownD8
				|| asset->numUnknownA0)
			{
				ZONETOOL_WARNING("xmodel \"%s\": reactive motion, blend shapes, MDAO volumes, material animation, unknownA0 and unknownD8 have no T10 conversion",
					name.data());
			}
		}
	}

	std::uint32_t bone_hash_32(const std::string_view name)
	{
		auto hash = 0x811C9DC5u;
		for (const auto c : name)
		{
			hash = (hash ^ static_cast<std::uint8_t>(c)) * 0x01000193u;
		}

		return hash;
	}

	std::uint64_t bone_hash_64(const std::string_view name)
	{
		auto hash = 0xCBF29CE484222325ull;
		for (const auto c : name)
		{
			hash = (hash ^ static_cast<std::uint8_t>(c)) * 0x100000001B3ull;
		}

		return hash;
	}

	std::uint64_t* convert_bone_names(const unsigned int* names, const std::size_t count, unsigned int& unresolved,
		utils::memory::allocator& allocator)
	{
		if (!names || !count)
		{
			return nullptr;
		}

		const auto result = allocator.allocate_array<std::uint64_t>(count);
		for (auto i = 0u; i < count; i++)
		{
			const auto& known = known_bone_names();
			if (const auto name = known.find(names[i]); name != known.end())
			{
				result[i] = bone_hash_64(name->second);
				continue;
			}

			result[i] = bone_hash_64(std::format("#{:08x}", names[i]));
			unresolved++;
		}

		return result;
	}

	target::XModel* reference(const XModel* asset, utils::memory::allocator& allocator)
	{
		const auto result = allocator.allocate<target::XModel>();
		result->hash.value = asset->hash.value;
		result->name = allocator.duplicate_string(asset->name ? asset->name : xhash_name(asset->hash));
		return result;
	}

	target::XModel* convert(XModel* asset, utils::memory::allocator& allocator)
	{
		const auto result = reference(asset, allocator);
		const std::string name = result->name;
		result->numsurfs = asset->numsurfs;
		result->numLods = asset->numLods;
		result->unknown13 = asset->unknown13;
		result->unknown14 = asset->unknown14;
		result->unknown18 = asset->unknown19;
		result->physicsUseCategory = asset->physicsUseCategory;
		result->unknown1A = asset->unknown1B;
		result->flags = asset->flags;
		result->contents = static_cast<int>(material::convert_contents(static_cast<unsigned int>(asset->contents)));
		result->scale = asset->scale;
		result->radius = asset->radius;
		result->unknown2C = asset->unknown30;
		std::memcpy(&result->bounds, &asset->bounds, sizeof(result->bounds));
		result->unknown48 = asset->unknown4C;
		result->lgvData = asset->lgvData & ~0x04000000u;
		result->unknown50 = asset->unknown54;

		if (asset->noScalePartBits)
		{
			result->noScalePartBits = allocator.allocate_array<unsigned char>(0x20);
			std::memcpy(result->noScalePartBits, asset->noScalePartBits, 0x20);
		}

		result->skeleton = convert_skeleton(name, asset->skeleton, allocator);
		result->physics = convert_physics(name, asset->physics, allocator);
		result->materialHandles = convert_materials(asset, allocator);
		result->lodInfo = convert_lods(asset, allocator);
		result->himipRadiusInvSq = copy_array(asset->himipRadiusInvSq, asset->numsurfs, allocator);
		std::memcpy(result->unknownB0, asset->unknownB8, sizeof(result->unknownB0));
		result->decalVolumesInfo = convert_decal_volumes(name, asset->decalVolumesInfo, allocator);
		result->blendMapInfo = convert_blend_map(asset->blendMapInfo, allocator);

		warn_dropped_fields(name, asset);
		return result;
	}

	void dump(XModel* asset)
	{
		utils::memory::allocator allocator;
		const auto converted = convert(asset, allocator);
		target::xmodel::dump(converted);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_XMODEL), target::get_asset_name(target::ASSET_TYPE_XMODEL, converted));
	}
}
