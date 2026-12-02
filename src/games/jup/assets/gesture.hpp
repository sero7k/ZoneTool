#pragma once
#include "../jup.hpp"

namespace zonetool::jup
{
	class gesture : public walked_asset<gesture, Gesture, ASSET_TYPE_GESTURE>
	{
	public:
		static constexpr auto folder = "gesture";
		static constexpr auto extension = ".gestureb";

		template <typename Walk>
		static void walk(Walk walk, Gesture& asset);
	};

	extern template class walked_asset<gesture, Gesture, ASSET_TYPE_GESTURE>;
}
