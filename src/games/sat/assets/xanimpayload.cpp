#include <std_include.hpp>
#include "xanimpayload.hpp"

namespace zonetool::sat
{
	template <typename Walk>
	void xanim_payload::walk(Walk walk, XAnimPayload& asset)
	{
		walk.array(asset.data, asset.dataCount, 0);
	}

	template class walked_asset<xanim_payload, XAnimPayload, ASSET_TYPE_XANIMPAYLOAD>;
}
