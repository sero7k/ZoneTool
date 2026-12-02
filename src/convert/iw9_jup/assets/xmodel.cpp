#include <std_include.hpp>

#include "../include.hpp"
#include "xmodel.hpp"

namespace zonetool::iw9::converter::jup::xmodel
{
	namespace
	{
		namespace target = zonetool::jup;

		template <typename T, typename S>
		T* same_layout(S* source)
		{
			static_assert(sizeof(T) == sizeof(S));
			return reinterpret_cast<T*>(source);
		}

		template <typename T, typename S>
		T* asset_reference(S* source)
		{
			static_assert(offsetof(T, name) == 0 && offsetof(S, name) == 0);
			return reinterpret_cast<T*>(source);
		}

		target::XModelSkeleton* convert_skeleton(const XModel* asset, utils::memory::allocator& allocator)
		{
			const auto skeleton = allocator.allocate<target::XModelSkeleton>();
			skeleton->numBones = asset->numBones;
			skeleton->numRootBones = asset->numRootBones;
			skeleton->numAimAssistBones = asset->numAimAssistBones;
			skeleton->numUnknown8 = asset->numUnknown30;
			skeleton->numClientBones = asset->numClientBones;
			skeleton->unknown8 = asset->unknown30;
			skeleton->unknown10 = asset->unknown38;
			skeleton->unknown18 = asset->unknown40;
			skeleton->unknown20 = asset->unknown48;
			skeleton->proceduralBones = asset_reference<target::XAnimProceduralBones>(asset->proceduralBones);
			skeleton->dynamicBones = asset_reference<target::XAnimDynamicBones>(asset->dynamicBones);
			skeleton->aimAssistBones = asset->aimAssistBones;
			skeleton->parentList = asset->parentList;
			skeleton->quats = asset->quats;
			skeleton->trans = asset->trans;
			skeleton->partClassification = asset->partClassification;
			skeleton->baseMat = same_layout<target::DObjAnimMat>(asset->baseMat);
			skeleton->boneNames = asset->boneNames;
			skeleton->boneInfo = same_layout<target::XBoneInfo>(asset->boneInfo);

			if (asset->ikHingeAxis)
			{
				ZONETOOL_WARNING("xmodel \"%s\": JUP has no ikHingeAxis, dropped", asset->name);
			}

			return skeleton;
		}

		target::XModelPhysics* convert_physics(const XModel* asset, utils::memory::allocator& allocator)
		{
			const auto physics = allocator.allocate<target::XModelPhysics>();
			physics->numClothAssets = asset->numClothAssets;
			physics->physicsUseCategory = asset->physicsUseCategory;
			physics->physicsAsset = asset_reference<target::PhysicsAsset>(asset->physicsAsset);
			physics->physicsFXShape = asset_reference<target::PhysicsFXShape>(asset->physicsFXShape);
			physics->detailCollision = asset_reference<target::XModelDetailCollision>(asset->detailCollision);
			physics->physicsBoneGraph = asset_reference<target::PhysicsBoneGraph>(asset->physicsBoneGraph);
			physics->clothAssets = reinterpret_cast<target::ClothAsset**>(asset->clothAssets);
			return physics;
		}
	}

	target::XModel* convert(XModel* asset, utils::memory::allocator& allocator)
	{
		const auto result = allocator.allocate<target::XModel>();
		result->hash.value = asset->hash.value;
		result->name = asset->name;
		result->numsurfs = asset->numsurfs;
		result->numLods = asset->numLods;
		result->unknown13 = asset->unknown13;
		result->unknown14 = static_cast<unsigned short>(asset->unknown14 | (asset->unknown15 << 8));
		result->mdaoVolumeCount = asset->mdaoVolumeCount;
		result->numUnknownA0 = asset->numUnknown108;
		result->unknown19 = asset->unknown19;
		result->physicsUseCategory = asset->physicsUseCategory;
		result->flags = asset->flags;
		result->contents = asset->contents;
		result->scale = asset->scale;
		result->radius = asset->radius;
		result->unknown30 = asset->unknown58;
		std::memcpy(&result->bounds, &asset->bounds, sizeof(result->bounds));
		result->unknown4C = asset->unknown74;
		result->lgvData = asset->lgvData;
		result->unknown54 = asset->unknown7C;
		std::memcpy(result->unknown58, asset->unknown80, sizeof(result->unknown58));

		result->noScalePartBits = asset->noScalePartBits;
		result->skeleton = convert_skeleton(asset, allocator);
		result->physics = convert_physics(asset, allocator);
		result->scriptableMoverDef = asset_reference<target::ScriptableDef>(asset->scriptableMoverDef);
		result->reactiveMotionInfo = same_layout<target::ReactiveMotionModelInfo>(asset->reactiveMotionInfo);
		result->materialHandles = reinterpret_cast<target::Material**>(asset->materialHandles);
		result->lodInfo = same_layout<target::XModelLodInfo>(asset->lodInfo);
		result->unknownA0 = asset->unknown108;
		result->himipRadiusInvSq = asset->himipRadiusInvSq;
		result->blendShapeInfo = same_layout<target::XModelBlendShapeInfo>(asset->blendShapeInfo);
		std::memcpy(result->unknownB8, asset->unknown150, sizeof(result->unknownB8));
		result->mdaoVolumes = same_layout<target::MdaoVolume>(asset->mdaoVolumes);
		result->decalVolumesInfo = same_layout<target::XModelDecalVolumesInfo>(asset->decalVolumesInfo);
		result->materialAnimation = asset_reference<target::MaterialAnimation>(asset->materialAnimation);
		result->unknownD8 = asset->unknown170;
		result->blendMapInfo = same_layout<target::XModelBlendMapInfo>(asset->blendMapInfo);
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
