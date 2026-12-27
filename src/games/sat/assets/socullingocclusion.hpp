#pragma once
#include "../sat.hpp"

namespace zonetool::sat
{
	class so_culling_occlusion : public walked_asset<so_culling_occlusion, SOcullingOcclusion, ASSET_TYPE_SOCULLINGOCCLUSION>
	{
	public:
		static constexpr auto folder = "socullingocclusion";
		static constexpr auto extension = ".socullingocclusionb";

		template <typename Walk>
		static void walk(Walk walk, SOcullingOcclusion& asset);
	};

	extern template class walked_asset<so_culling_occlusion, SOcullingOcclusion, ASSET_TYPE_SOCULLINGOCCLUSION>;
}
