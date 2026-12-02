#pragma once
#include "../iw9.hpp"

namespace zonetool::iw9
{
	class movie : public walked_asset<movie, Movie, ASSET_TYPE_MOVIE>
	{
	public:
		static constexpr auto folder = "movie";
		static constexpr auto extension = ".movieb";

		template <typename Walk>
		static void walk(Walk walk, Movie& asset);
	};

	extern template class walked_asset<movie, Movie, ASSET_TYPE_MOVIE>;
}
