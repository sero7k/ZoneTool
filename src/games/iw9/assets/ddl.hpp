#pragma once
#include "../iw9.hpp"

namespace zonetool::iw9
{
	class ddl_file : public walked_asset<ddl_file, DDLFile, ASSET_TYPE_DDL>
	{
	public:
		static constexpr auto folder = "ddlfile";
		static constexpr auto extension = ".ddlfileb";

		template <typename Walk>
		static void walk(Walk walk, DDLFile& asset);
	};

	extern template class walked_asset<ddl_file, DDLFile, ASSET_TYPE_DDL>;
}
