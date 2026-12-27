#pragma once
#include "../sat.hpp"

namespace zonetool::sat
{
	class xanim_payload : public walked_asset<xanim_payload, XAnimPayload, ASSET_TYPE_XANIMPAYLOAD>
	{
	public:
		static constexpr auto folder = "xanimpayload";
		static constexpr auto extension = ".xanimpayloadb";

		template <typename Walk>
		static void walk(Walk walk, XAnimPayload& asset);
	};

	extern template class walked_asset<xanim_payload, XAnimPayload, ASSET_TYPE_XANIMPAYLOAD>;
}
