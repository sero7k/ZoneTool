#pragma once
#include "../sat.hpp"

namespace zonetool::sat
{
	class xmodel_alias : public walked_asset<xmodel_alias, XModelAlias, ASSET_TYPE_XMODELALIAS>
	{
	public:
		static constexpr auto folder = "xmodelalias";
		static constexpr auto extension = ".xmodelaliasb";

		template <typename Walk>
		static void walk(Walk walk, XModelAlias& asset);
	};

	extern template class walked_asset<xmodel_alias, XModelAlias, ASSET_TYPE_XMODELALIAS>;
}
