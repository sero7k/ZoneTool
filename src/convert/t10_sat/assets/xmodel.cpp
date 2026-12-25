#include <std_include.hpp>
#include "data_blob.hpp"
#include "xmodel.hpp"

namespace zonetool::t10::converter::sat::xmodel
{
	namespace
	{
		void convert_skeleton(const XModelSkeleton& source, target::XModelSkeleton& result)
		{
			result.numBones = source.numBones;
			result.numRootBones = source.numRootBones;
			result.numAimAssistBones = source.numAimAssistBones;
			result.numUnknown48 = source.numUnknown48;
			result.numUnknown10 = source.numUnknown10;
			result.numClientBones = source.numClientBones;
			copy_field(result.unknown8, source.unknown8);
			result.unknown10 = source.unknown10;
			result.unknown18 = source.unknown18;
			result.unknown20 = source.unknown20;
			result.unknown28 = source.unknown28;
			result.proceduralBones = reference<target::XAnimProceduralBones>(source.proceduralBones);
			result.dynamicBones = reference<target::XAnimDynamicBones>(source.dynamicBones);
			result.aimAssistBones = source.aimAssistBones;
			result.unknown48 = source.unknown48;
			result.parentList = source.parentList;
			result.quats = source.quats;
			result.trans = source.trans;
			result.partClassification = source.partClassification;
			result.baseMat = same_layout<target::DObjAnimMat>(source.baseMat);
			result.boneNames = source.boneNames;
			result.boneInfo = same_layout<target::XBoneInfo>(source.boneInfo);
			result.deformer = same_layout<target::XModelDeformer>(source.deformer);
		}
	}

	void dump(XModel* asset)
	{
		utils::memory::allocator allocator;
		target::XModel result{};
		copy_field(result.hash, asset->hash);
		result.name = asset->name;
		result.numsurfs = asset->numsurfs;
		result.numLods = asset->numLods;
		result.unknown13 = asset->unknown13;
		result.unknown14 = asset->unknown14;
		result.mdaoVolumeCount = asset->mdaoVolumeCount;
		result.unknown18 = asset->unknown18;
		result.physicsUseCategory = asset->physicsUseCategory;
		result.unknown1A = asset->unknown1A;
		result.unknown1B = asset->unknown1B;
		result.flags = asset->flags;
		result.contents = asset->contents;
		result.scale = asset->scale;
		result.radius = asset->radius;
		result.unknown2C = asset->unknown2C;
		copy_field(result.bounds, asset->bounds);
		result.unknown48 = asset->unknown48;
		result.lgvData = asset->lgvData;
		result.unknown50 = asset->unknown50;
		result.noScalePartBits = asset->noScalePartBits;
		result.skeleton = convert_array<target::XModelSkeleton>(asset->skeleton, 1, allocator, convert_skeleton);
		result.physics = same_layout<target::XModelPhysics>(asset->physics);
		result.scriptableMoverDef = reference<target::ScriptableDef>(asset->scriptableMoverDef);
		result.charCollBounds = reference<target::CharCollBounds>(asset->charCollBounds);
		result.reactiveMotionInfo = same_layout<target::ReactiveMotionModelInfo>(asset->reactiveMotionInfo);
		result.materialHandles = reference<target::Material>(asset->materialHandles);
		result.lodInfo = same_layout<target::XModelLodInfo>(asset->lodInfo);
		result.himipRadiusInvSq = asset->himipRadiusInvSq;
		copy_field(result.unknownA0, asset->unknownB0);
		result.mdaoVolumes = convert_array<target::MdaoVolume>(asset->mdaoVolumes, asset->mdaoVolumeCount, allocator, [&](const MdaoVolume& from, target::MdaoVolume& to)
		{
			copy_field(to.unknown0, from.unknown0);
			if (!data_blob::convert_texture(from.data, to.data, allocator))
			{
				ZONETOOL_WARNING("Model \"%s\": the streamed data of an MDAO volume is not on disk", asset->name);
			}
		});
		result.decalVolumesInfo = same_layout<target::XModelDecalVolumesInfo>(asset->decalVolumesInfo);
		result.materialAnimation = reference<target::MaterialAnimation>(asset->materialAnimation);
		result.unknownC0 = asset->unknownD0;
		result.blendMapInfo = same_layout<target::XModelBlendMapInfo>(asset->blendMapInfo);
		result.mlDeformers = same_layout<target::XModelMLDeformers>(asset->mlDeformers);

		if (asset->blendShapeInfo)
		{
			ZONETOOL_WARNING("Model \"%s\": BO7 has no blend shape info", asset->name);
		}

		dump_target<target::xmodel>(target::ASSET_TYPE_XMODEL, &result);
	}
}
