#pragma once
#include "../jup.hpp"

namespace zonetool::jup
{
	class ttf_def : public walked_asset<ttf_def, TTFDef, ASSET_TYPE_TTF>
	{
	public:
		static constexpr auto folder = "ttf";
		static constexpr auto extension = ".ttfb";

		template <typename Walk>
		static void walk(Walk walk, TTFDef& asset)
		{
			walk.array(asset.file, asset.fileLen + 1, 0);
		}
	};
}
