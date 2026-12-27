#include <std_include.hpp>
#include "../converter.hpp"

namespace zonetool::jup::converter::t10::dynamicbones
{
	namespace
	{
		namespace target = zonetool::t10;

		std::uint64_t convert_bone_name(const unsigned int name, utils::memory::allocator& allocator)
		{
			auto unresolved = 0u;
			return *xmodel::convert_bone_names(&name, 1, unresolved, allocator);
		}

		void convert_noise(target::XAnimDynamicBoneNoiseProperties& result, const XAnimDynamicBoneNoiseProperties& noise,
			utils::memory::allocator& allocator)
		{
			result.relative = noise.relative;
			for (auto i = 0; i < 3; i++)
			{
				result.axis[i].strength = noise.axis[i].strength;
				result.axis[i].rate = noise.axis[i].rate;
				result.axis[i].start = noise.axis[i].start;
				if (noise.axis[i].curve)
				{
					result.axis[i].curve = name_reference<target::XAnimCurve>(noise.axis[i].curve->name.value, allocator);
				}
			}
		}

		void convert_bone(target::XAnimDynamicBoneProperties& result, const XAnimDynamicBoneProperties& bone, utils::memory::allocator& allocator)
		{
			result.boneName = convert_bone_name(bone.boneName, allocator);
			result.parentDynamicBoneIndex = bone.parentDynamicBoneIndex;
			result.dynamicBoneChainRootIndex = bone.dynamicBoneChainRootIndex;
			result.chainLength = bone.chainLength;
			result.invMass = bone.invMass;
			std::memcpy(&result.centerOfMass, &bone.centerOfMass, sizeof(result.centerOfMass));
			result.invInertiaTensor = bone.invInertiaTensor;
			std::memcpy(&result.twistAxis, &bone.twistAxis, sizeof(result.twistAxis));
			result.minTwistAngle = bone.minTwistAngle;
			result.maxTwistAngle = bone.maxTwistAngle;
			std::memcpy(result.unknown3C, bone.unknown38, sizeof(result.unknown3C));
			std::memcpy(&result.localBasePoseQuat, &bone.localBasePoseQuat, sizeof(result.localBasePoseQuat));
			std::memcpy(&result.localBasePoseTrans, &bone.localBasePoseTrans, sizeof(result.localBasePoseTrans));
			std::memcpy(result.unknown8C, bone.unknown88, sizeof(bone.unknown88));
			std::memcpy(result.unknownB0, bone.unknownA8, sizeof(result.unknownB0));
			std::memcpy(result.unknownC0, bone.unknownB8, sizeof(result.unknownC0));
			result.unknownC2 = 1; // stock value
			std::memcpy(result.unknownC3, bone.unknownBA, sizeof(result.unknownC3));
			std::memcpy(result.unknownCC, bone.unknownC4, sizeof(result.unknownCC));
			result.noise.enable = bone.noise.enable;
			convert_noise(result.noise.translation, bone.noise.translation, allocator);
			convert_noise(result.noise.rotation, bone.noise.rotation, allocator);
			std::memcpy(result.unknown1B0, bone.unknown1A8, sizeof(result.unknown1B0));
		}

		target::XAnimDynamicBones* convert(const XAnimDynamicBones* asset, utils::memory::allocator& allocator)
		{
			const auto result = allocator.allocate<target::XAnimDynamicBones>();
			result->name.value = asset->name.value;

			result->numDynamicBones = asset->numDynamicBones;
			result->dynamicBoneProperties = allocator.allocate_array<target::XAnimDynamicBoneProperties>(asset->numDynamicBones);
			for (auto i = 0u; i < asset->numDynamicBones; i++)
			{
				convert_bone(result->dynamicBoneProperties[i], asset->dynamicBoneProperties[i], allocator);
			}

			result->numCollidableBoneCollisionShapes = asset->numCollidableBoneCollisionShapes;
			if (asset->numCollidableBones)
			{
				result->numCollidableBones = asset->numCollidableBones;
				result->collidableBones = allocator.allocate_array<target::XAnimCollidableBone>(asset->numCollidableBones);
				for (auto i = 0u; i < asset->numCollidableBones; i++)
				{
					result->collidableBones[i].boneName = convert_bone_name(asset->collidableBones[i].boneName, allocator);
					result->collidableBones[i].firstCollisionShapeIndex = asset->collidableBones[i].firstCollisionShapeIndex;
					result->collidableBones[i].numCollisionShapes = asset->collidableBones[i].numCollisionShapes;
				}
			}

			if (asset->numCollisionShapes)
			{
				static_assert(sizeof(target::XAnimCollisionShape) == sizeof(XAnimCollisionShape));
				result->numCollisionShapes = asset->numCollisionShapes;
				result->collisionShapes = allocator.allocate_array<target::XAnimCollisionShape>(asset->numCollisionShapes);
				std::memcpy(result->collisionShapes, asset->collisionShapes, asset->numCollisionShapes * sizeof(target::XAnimCollisionShape));
			}

			if (asset->numCustomPinConstraints)
			{
				static_assert(sizeof(target::XAnimCustomPinConstraint) == sizeof(XAnimCustomPinConstraint));
				result->numCustomPinConstraints = asset->numCustomPinConstraints;
				result->customPinConstraints = allocator.allocate_array<target::XAnimCustomPinConstraint>(asset->numCustomPinConstraints);
				std::memcpy(result->customPinConstraints, asset->customPinConstraints,
					asset->numCustomPinConstraints * sizeof(target::XAnimCustomPinConstraint));
			}

			auto unresolved = 0u;
			result->numPinConstraintBoneNames = asset->numPinConstraintBoneNames;
			result->pinConstraintBoneNames = xmodel::convert_bone_names(asset->pinConstraintBoneNames, asset->numPinConstraintBoneNames, unresolved, allocator);
			return result;
		}
	}

	void dump(XAnimDynamicBones* asset)
	{
		utils::memory::allocator allocator;
		const auto converted = convert(asset, allocator);
		target::dynamic_bones::dump(converted);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_XANIM_DYNAMICBONES),
			target::get_asset_name(target::ASSET_TYPE_XANIM_DYNAMICBONES, converted));
	}
}
