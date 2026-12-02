#pragma once
#include "../iw9.hpp"

namespace zonetool::iw9
{
	class path_data : public walked_asset<path_data, PathData, ASSET_TYPE_PATHDATA>
	{
	public:
		static constexpr auto folder = "pathdata";
		static constexpr auto extension = ".pathdatab";

		template <typename Walk>
		static void walk(Walk walk, PathData& asset);
	};

	class ai_markup : public walked_asset<ai_markup, AIMarkup, ASSET_TYPE_AIMARKUP>
	{
	public:
		static constexpr auto folder = "aimarkup";
		static constexpr auto extension = ".aimarkupb";

		template <typename Walk>
		static void walk(Walk walk, AIMarkup& asset);
	};

	extern template class walked_asset<path_data, PathData, ASSET_TYPE_PATHDATA>;
	extern template class walked_asset<ai_markup, AIMarkup, ASSET_TYPE_AIMARKUP>;
}
