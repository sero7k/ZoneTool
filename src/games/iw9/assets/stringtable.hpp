#pragma once
#include "../iw9.hpp"

namespace zonetool::iw9
{
	class string_table : public walked_asset<string_table, StringTable, ASSET_TYPE_STRINGTABLE>
	{
	public:
		static constexpr auto folder = "stringtable";
		static constexpr auto extension = ".stringtableb";

		template <typename Walk>
		static void walk(Walk walk, StringTable& asset);
	};

	extern template class walked_asset<string_table, StringTable, ASSET_TYPE_STRINGTABLE>;
}
