#include <std_include.hpp>

#include "../include.hpp"
#include "pathdata.hpp"

namespace zonetool::iw8::converter::iw9::pathdata
{
	zonetool::iw9::PathData* convert(PathData* asset, utils::memory::allocator& allocator)
	{
		const auto converted = allocator.allocate<zonetool::iw9::PathData>();
		converted->name = zonetool::iw9::xhash_named(map_name(asset->name));
		ZONETOOL_WARNING("aipaths \"%s\": %u path nodes are dropped, the IW9 path data layout is not mapped", asset->name, asset->nodeCount);
		return converted;
	}

	void dump(PathData* asset)
	{
		utils::memory::allocator allocator;
		const auto converted = convert(asset, allocator);
		zonetool::iw9::path_data::dump(converted);
		add_csv_row("aipaths", map_name(asset->name));
	}
}
