#include <std_include.hpp>
#include "proceduralbones.hpp"

namespace zonetool::t10::converter::sat::proceduralbones
{
	namespace
	{
		void convert_constraint(const XAnimConstraint& source, target::XAnimConstraint& result)
		{
			result.type = source.type;
			copy_field(result.unknown1, source.unknown1);
			result.unknown1[5] = 0;
			result.unknown1[6] = source.unknown1[5];
			copy_field(result.followerData, source.followerData);
			copy_field(result.unknown180, source.unknown180);
			result.boneToggleParams = reference<target::BoneToggleParams>(source.boneToggleParams);
			result.unknown1A0[0] = 5;
		}
	}

	void dump(XAnimProceduralBones* asset)
	{
		utils::memory::allocator allocator;
		target::XAnimProceduralBones result{};
		copy_field(result.name, asset->name);
		result.constraints = convert_array<target::XAnimConstraint>(asset->constraints, asset->numConstraints, allocator, convert_constraint);
		result.unknown10 = same_layout<target::XAnimProceduralBonesUnknown10>(asset->unknown10);
		result.numConstraints = asset->numConstraints;
		copy_field(result.unknown1A, asset->unknown1A);
		result.numTargetBones = asset->numTargetBones;
		result.unknown10Count = asset->unknown10Count;
		result.targetBoneNames = asset->targetBoneNames;
		result.unknown30 = asset->unknown38;
		result.unknown30Count = asset->unknown38Count;
		dump_target<target::procedural_bones>(target::ASSET_TYPE_XANIM_PROCEDURALBONES, &result);
	}
}
