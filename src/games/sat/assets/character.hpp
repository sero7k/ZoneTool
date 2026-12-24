#pragma once
#include "../sat.hpp"

namespace zonetool::sat
{
	class character : public walked_asset<character, Character, ASSET_TYPE_CHARACTER>
	{
	public:
		static constexpr auto folder = "character";
		static constexpr auto extension = ".characterb";

		template <typename Walk>
		static void walk(Walk walk, Character& asset);
	};

	extern template class walked_asset<character, Character, ASSET_TYPE_CHARACTER>;
}
