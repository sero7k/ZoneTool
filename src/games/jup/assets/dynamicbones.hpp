#pragma once
#include "../jup.hpp"

namespace zonetool::jup
{
	class dynamic_bones : public walked_asset<dynamic_bones, XAnimDynamicBones, ASSET_TYPE_XANIM_DYNAMICBONES>
	{
	public:
		static constexpr auto folder = "dynamicbones";
		static constexpr auto extension = ".dynamicbonesb";

		template <typename Walk>
		static void walk(Walk walk, XAnimDynamicBones& asset);
	};

	class anim_curve : public walked_asset<anim_curve, XAnimCurve, ASSET_TYPE_XANIMCURVE>
	{
	public:
		static constexpr auto folder = "animcurve";
		static constexpr auto extension = ".animcurveb";

		template <typename Walk>
		static void walk(Walk walk, XAnimCurve& asset);
	};

	class curve : public walked_asset<curve, Curve, ASSET_TYPE_CURVE>
	{
	public:
		static constexpr auto folder = "curve";
		static constexpr auto extension = ".curveb";

		template <typename Walk>
		static void walk(Walk walk, Curve& asset);
	};

	extern template class walked_asset<dynamic_bones, XAnimDynamicBones, ASSET_TYPE_XANIM_DYNAMICBONES>;
	extern template class walked_asset<anim_curve, XAnimCurve, ASSET_TYPE_XANIMCURVE>;
	extern template class walked_asset<curve, Curve, ASSET_TYPE_CURVE>;
}
