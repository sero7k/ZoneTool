#pragma once
#include "../jup.hpp"

namespace zonetool::jup
{
	class setting_context : public walked_asset<setting_context, SettingContext, ASSET_TYPE_SETTINGCONTEXT>
	{
	public:
		static constexpr auto folder = "settingcontext";
		static constexpr auto extension = ".settingcontextb";

		template <typename Walk>
		static void walk(Walk walk, SettingContext& asset);
	};

	extern template class walked_asset<setting_context, SettingContext, ASSET_TYPE_SETTINGCONTEXT>;
}
