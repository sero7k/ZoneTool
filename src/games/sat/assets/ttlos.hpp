#pragma once
#include "../sat.hpp"

namespace zonetool::sat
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
