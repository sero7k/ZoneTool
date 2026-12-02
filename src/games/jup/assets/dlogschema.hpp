#pragma once
#include "../jup.hpp"

namespace zonetool::jup
{
	class dlog_schema : public walked_asset<dlog_schema, DLogSchema, ASSET_TYPE_DLOG_SCHEMA>
	{
	public:
		static constexpr auto folder = "dlogschema";
		static constexpr auto extension = ".dlogschemab";

		template <typename Walk>
		static void walk(Walk walk, DLogSchema& asset);
	};

	extern template class walked_asset<dlog_schema, DLogSchema, ASSET_TYPE_DLOG_SCHEMA>;
}
