#pragma once
#include "../sat.hpp"

namespace zonetool::sat
{
	class carry_object : public walked_asset<carry_object, CarryObjectDef, ASSET_TYPE_CARRY_OBJECT>
	{
	public:
		static constexpr auto folder = "carryobject";
		static constexpr auto extension = ".carryobjectb";

		template <typename Walk>
		static void walk(Walk walk, CarryObjectDef& asset);
	};

	extern template class walked_asset<carry_object, CarryObjectDef, ASSET_TYPE_CARRY_OBJECT>;
}
