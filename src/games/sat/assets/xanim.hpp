#pragma once
#include "../sat.hpp"

namespace zonetool::sat
{
	class xanim_parts : public walked_asset<xanim_parts, XAnimParts, ASSET_TYPE_XANIMPARTS>
	{
	public:
		static constexpr auto folder = "xanim";
		static constexpr auto extension = ".xab";

		template <typename Walk>
		static void walk(Walk walk, XAnimParts& asset);
	};

	template <typename Walk, typename T>
	void walk_xanim_notify(Walk& walk, T& notify)
	{
		walk.script_string(notify.name);
		if (const auto params = walk.array(notify.params, notify.paramCount, 3))
		{
			for (auto i = 0u; i < notify.paramCount; i++)
			{
				walk.script_string(params[i].value);
			}
		}
	}

	template <typename Walk>
	void walk_typed_notifies(Walk& walk, XAnimTypedNotify*& field, const unsigned int count)
	{
		if (const auto notifies = walk.array(field, count, 7))
		{
			for (auto i = 0u; i < count; i++)
			{
				walk.script_string(notifies[i].name);
				if (const auto params = walk.shared_array(notifies[i].params, notifies[i].paramCount, 7))
				{
					for (auto j = 0u; j < notifies[i].paramCount; j++)
					{
						if (params[j].type == 1)
						{
							walk.script_string(params[j].value);
						}
					}
				}
			}
		}
	}

	template <typename Walk>
	void walk_xanim_unknown78(Walk& walk, XAnimUnknown78*& field)
	{
		if (const auto unknown = walk.array(field, 1, 7))
		{
			walk.array(unknown->unknown10, unknown->unknown8Count, 3);
			walk.array(unknown->unknown18, unknown->unknown8Count, 7);
			walk.array(unknown->unknown20, unknown->unknown8Count, 3);
			walk.array(unknown->unknown28, unknown->unknown8Count, 3);
		}
	}

	extern template class walked_asset<xanim_parts, XAnimParts, ASSET_TYPE_XANIMPARTS>;
}
