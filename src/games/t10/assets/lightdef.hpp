#pragma once
#include "../t10.hpp"

namespace zonetool::t10
{
	class light_def : public walked_asset<light_def, GfxLightDef, ASSET_TYPE_LIGHT_DEF>
	{
	public:
		static constexpr auto folder = "lightdef";
		static constexpr auto extension = ".lightdefb";

		template <typename Walk>
		static void walk(Walk walk, GfxLightDef& asset);
	};

	class gobo : public walked_asset<gobo, Gobo, ASSET_TYPE_GOBO>
	{
	public:
		static constexpr auto folder = "gobo";
		static constexpr auto extension = ".gobob";

		template <typename Walk>
		static void walk(Walk walk, Gobo& asset);
	};

	class ies_profile : public walked_asset<ies_profile, GfxLightIesProfile, ASSET_TYPE_IESPROFILE>
	{
	public:
		static constexpr auto folder = "iesprofile";
		static constexpr auto extension = ".iesprofileb";

		template <typename Walk>
		static void walk(Walk walk, GfxLightIesProfile& asset);
	};

	class pbg_postfx_bundle : public walked_asset<pbg_postfx_bundle, PbgPostFxBundle, ASSET_TYPE_PBGPOSTFXBUNDLE>
	{
	public:
		static constexpr auto folder = "pbgpostfxbundle";
		static constexpr auto extension = ".pbgpostfxbundleb";

		template <typename Walk>
		static void walk(Walk walk, PbgPostFxBundle& asset);
	};

	class pbg_curve : public walked_asset<pbg_curve, PbgCurve, ASSET_TYPE_PBGCURVE>
	{
	public:
		static constexpr auto folder = "pbgcurve";
		static constexpr auto extension = ".pbgcurveb";

		template <typename Walk>
		static void walk(Walk walk, PbgCurve& asset);
	};

	extern template class walked_asset<light_def, GfxLightDef, ASSET_TYPE_LIGHT_DEF>;
	extern template class walked_asset<gobo, Gobo, ASSET_TYPE_GOBO>;
	extern template class walked_asset<ies_profile, GfxLightIesProfile, ASSET_TYPE_IESPROFILE>;
	extern template class walked_asset<pbg_postfx_bundle, PbgPostFxBundle, ASSET_TYPE_PBGPOSTFXBUNDLE>;
	extern template class walked_asset<pbg_curve, PbgCurve, ASSET_TYPE_PBGCURVE>;
}
