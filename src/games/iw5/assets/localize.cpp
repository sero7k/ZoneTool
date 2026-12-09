#include <std_include.hpp>
#include "localize.hpp"

namespace zonetool::iw5
{
	void localize::read(zone_reader32& reader, LocalizeEntry* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		reader.read_string(asset->value);
		reader.read_string(asset->name);
		reader.pop_stream();
	}
}
