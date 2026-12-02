#pragma once
#include "../jup.hpp"

namespace zonetool::jup
{
	class xanim_parts : public walked_asset<xanim_parts, XAnimParts, ASSET_TYPE_XANIMPARTS>
	{
	public:
		static constexpr auto folder = "xanim";
		static constexpr auto extension = ".xab";

		template <typename Walk>
		static void walk(Walk walk, XAnimParts& asset);
	};

	template <typename Walk>
	void walk_xanim_notify(Walk& walk, XAnimPartsNotify& notify)
	{
		walk.script_string(notify.name);
		if (const auto params = walk.array(notify.params, notify.paramCount, 3))
		{
			for (auto i = 0u; i < notify.paramCount; i++)
			{
				if (params[i].type == 1)
				{
					walk.script_string(params[i].value);
				}
			}
		}
	}

	extern template class walked_asset<xanim_parts, XAnimParts, ASSET_TYPE_XANIMPARTS>;
}
