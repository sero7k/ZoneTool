#include <std_include.hpp>
#include "movie.hpp"

namespace zonetool::jup
{
	template <typename Walk>
	void movie::walk(Walk walk, Movie& asset)
	{
		walk.array(asset.unknown18, asset.unknown18Count, 7);
		walk.asset(ASSET_TYPE_IMAGE, asset.image);
	}

	template class walked_asset<movie, Movie, ASSET_TYPE_MOVIE>;
}
