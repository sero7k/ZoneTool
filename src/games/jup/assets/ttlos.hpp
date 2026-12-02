#pragma once
#include "../jup.hpp"

namespace zonetool::jup
{
	class ttlos : public walked_asset<ttlos, TTLOS, ASSET_TYPE_TTLOS>
	{
	public:
		static constexpr auto folder = "ttlos";
		static constexpr auto extension = ".ttlosb";

		template <typename Walk>
		static void walk(Walk walk, TTLOS& asset);
	};

	extern template class walked_asset<ttlos, TTLOS, ASSET_TYPE_TTLOS>;
}
