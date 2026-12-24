#include <std_include.hpp>

#include "../include.hpp"
#include "dynamicbones.hpp"

namespace zonetool::iw9::converter::jup::dynamicbones
{
	namespace
	{
		namespace target = zonetool::jup;

		std::vector<int> get_solve_order(const XAnimDynamicBones* asset)
		{
			std::vector<unsigned int> bones(asset->numDynamicBones);
			std::iota(bones.begin(), bones.end(), 0u);
			std::ranges::stable_sort(bones, {}, [&](const unsigned int index)
			{
				return asset->dynamicBoneProperties[index].unknown60;
			});

			std::vector<int> result(asset->numDynamicBones);
			for (auto i = 0u; i < asset->numDynamicBones; i++)
			{
				result[bones[i]] = static_cast<int>(i);
			}

			return result;
		}

		void convert_bone(const XAnimDynamicBoneProperties& source, const int solve_order, target::XAnimDynamicBoneProperties& result)
		{
			static_assert(offsetof(target::XAnimDynamicBoneProperties, maxTwistAngle) == offsetof(XAnimDynamicBoneProperties, maxTwistAngle));
			static_assert(sizeof(target::XAnimDynamicBoneNoise) == sizeof(XAnimDynamicBoneNoise));

			constexpr auto swing_limit = -8.74227766e-08f;
			const float limits[] = {source.unknown38, source.unknown3C, 1.0f, source.unknown40, swing_limit, swing_limit, swing_limit, swing_limit};
			static_assert(sizeof(limits) <= sizeof(result.unknown38));

			std::memcpy(&result, &source, offsetof(XAnimDynamicBoneProperties, unknown38));
			std::memcpy(result.unknown38, limits, sizeof(limits));
			std::memcpy(&result.localBasePoseQuat, &source.localBasePoseQuat, sizeof(result.localBasePoseQuat));
			std::memcpy(&result.localBasePoseTrans, &source.localBasePoseTrans, sizeof(result.localBasePoseTrans));
			std::memcpy(result.unknown88, &source.unknown60, sizeof(source.unknown60));
			std::memcpy(result.unknown88 + 4, &source.unknown64, sizeof(source.unknown64));
			std::memcpy(result.unknownA8, &solve_order, sizeof(solve_order));
			std::memcpy(result.unknownA8 + 0xC, &source.unknown88, sizeof(source.unknown88));
			result.unknownB8[0] = source.unknown8C;
			result.unknownB8[1] = source.unknown8D;
			result.unknownBA[0] = source.unknown8E;
			result.unknownBA[3] = source.unknown8F;
			result.unknownBA[5] = source.unknown90;
			result.unknownBA[6] = source.unknown91;
			std::memcpy(result.unknownC4, source.unknown94, sizeof(result.unknownC4));
			std::memcpy(&result.noise, &source.noise, sizeof(result.noise));
		}
	}

	void dump(XAnimDynamicBones* asset)
	{
		static_assert(sizeof(target::XAnimDynamicBones) == sizeof(XAnimDynamicBones));
		static_assert(sizeof(target::XAnimCollidableBone) == sizeof(XAnimCollidableBone));
		static_assert(sizeof(target::XAnimCollisionShape) == sizeof(XAnimCollisionShape));
		static_assert(sizeof(target::XAnimCustomPinConstraint) == sizeof(XAnimCustomPinConstraint));

		utils::memory::allocator allocator;
		target::XAnimDynamicBones converted;
		std::memcpy(&converted, asset, sizeof(converted));
		converted.dynamicBoneProperties = allocator.allocate_array<target::XAnimDynamicBoneProperties>(asset->numDynamicBones);

		const auto solve_order = get_solve_order(asset);
		for (auto i = 0u; i < asset->numDynamicBones; i++)
		{
			convert_bone(asset->dynamicBoneProperties[i], solve_order[i], converted.dynamicBoneProperties[i]);
		}

		target::dynamic_bones::dump(&converted);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_XANIM_DYNAMICBONES), target::get_asset_name(target::ASSET_TYPE_XANIM_DYNAMICBONES, &converted));
	}
}
