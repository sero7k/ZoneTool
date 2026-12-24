#include <std_include.hpp>
#include "xmodelalias.hpp"

namespace zonetool::sat
{
	template <typename Walk>
	void xmodel_alias::walk(Walk walk, XModelAlias& asset)
	{
		walk.array(asset.models, asset.modelCount, 7);
	}

	template class walked_asset<xmodel_alias, XModelAlias, ASSET_TYPE_XMODELALIAS>;
}
