#pragma once
#include "../iw9.hpp"

namespace zonetool::iw9
{
	class xanim_parts : public walked_asset<xanim_parts, XAnimParts, ASSET_TYPE_XANIMPARTS>
	{
	public:
		static constexpr auto folder = "xanim";
		static constexpr auto extension = ".xab";

		template <typename Walk>
		static void walk(Walk walk, XAnimParts& asset);
	};

	extern template class walked_asset<xanim_parts, XAnimParts, ASSET_TYPE_XANIMPARTS>;
}
