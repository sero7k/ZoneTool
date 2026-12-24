#include <std_include.hpp>
#include "streamkey.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
{
	void stream_key::read(zone_reader& reader, StreamKey* asset)
	{
		check_layout(reader, *asset, {&asset->data});

		const auto location = asset->flags & STREAM_KEY_LOCATION_MASK;
		if (location == STREAM_KEY_LOCATION_STREAMER || location == STREAM_KEY_LOCATION_STREAMER_CPU)
		{
			reader.push_stream(location == STREAM_KEY_LOCATION_STREAMER ? XFILE_BLOCK_STREAMER : XFILE_BLOCK_STREAMER_CPU);
			reader.read_array(asset->data, 0xFFFF, asset->size);
			reader.pop_stream();
			return;
		}

		reader.read_array(asset->data, 0xFFFF, asset->size);
	}
}
