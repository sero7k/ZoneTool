#include <std_include.hpp>
#include "dynamicbones.hpp"

namespace zonetool::t10::converter::sat::dynamicbones
{
	namespace
	{
		void convert_bone(const XAnimDynamicBoneProperties& source, target::XAnimDynamicBoneProperties& result)
		{
			result.boneName = source.boneName;
			result.parentDynamicBoneIndex = source.parentDynamicBoneIndex;
			result.dynamicBoneChainRootIndex = source.dynamicBoneChainRootIndex;
			result.chainLength = source.chainLength;
			result.invMass = source.invMass;
			copy_field(result.centerOfMass, source.centerOfMass);
			result.invInertiaTensor = source.invInertiaTensor;
			copy_field(result.twistAxis, source.twistAxis);
			result.minTwistAngle = source.minTwistAngle;
			result.maxTwistAngle = source.maxTwistAngle;
			copy_field(result.unknown3C, source.unknown3C);
			copy_field(result.localBasePoseQuat, source.localBasePoseQuat);
			copy_field(result.localBasePoseTrans, source.localBasePoseTrans);
			copy_field(result.unknown8C, source.unknown8C);
			copy_field(result.unknownB0, source.unknownB0);
			copy_field(result.unknownC0, source.unknownC0);
			result.unknownC2 = source.unknownC2;
			copy_field(result.unknownC3, source.unknownC3);
			std::ranges::copy(std::span(source.unknownCC).first<sizeof(result.unknownCC)>(), result.unknownCC);
			std::ranges::copy(std::span(source.unknownCC).last<sizeof(result.unknownF8)>(), result.unknownF8);
			copy_field(result.noise, source.noise);
			copy_field(result.unknown1B8, source.unknown1B0);
			result.boneToggleParams = reference<target::BoneToggleParams>(source.boneToggleParams);
			result.unknown1D0[0] = 5;
		}
	}

	void dump(XAnimDynamicBones* asset)
	{
		utils::memory::allocator allocator;
		target::XAnimDynamicBones result{};
		copy_field(result.name, asset->name);
		result.numDynamicBones = asset->numDynamicBones;
		result.dynamicBoneProperties = convert_array<target::XAnimDynamicBoneProperties>(asset->dynamicBoneProperties, asset->numDynamicBones, allocator, convert_bone);
		result.numCollidableBones = asset->numCollidableBones;
		result.collidableBones = same_layout<target::XAnimCollidableBone>(asset->collidableBones);
		result.numCollidableBoneCollisionShapes = asset->numCollidableBoneCollisionShapes;
		result.numCollisionShapes = asset->numCollisionShapes;
		result.collisionShapes = same_layout<target::XAnimCollisionShape>(asset->collisionShapes);
		result.numCustomPinConstraints = asset->numCustomPinConstraints;
		result.customPinConstraints = same_layout<target::XAnimCustomPinConstraint>(asset->customPinConstraints);
		result.numPinConstraintBoneNames = asset->numPinConstraintBoneNames;
		result.pinConstraintBoneNames = asset->pinConstraintBoneNames;
		dump_target<target::dynamic_bones>(target::ASSET_TYPE_XANIM_DYNAMICBONES, &result);
	}
}
