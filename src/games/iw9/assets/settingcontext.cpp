#include <std_include.hpp>
#include "settingcontext.hpp"

namespace zonetool::iw9
{
	template <typename Walk>
	void setting_context::walk(Walk walk, SettingContext& asset)
	{
		walk.string(asset.unknown8);
	}

	template class walked_asset<setting_context, SettingContext, ASSET_TYPE_SETTINGCONTEXT>;
}
