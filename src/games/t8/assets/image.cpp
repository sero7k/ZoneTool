#include <std_include.hpp>
#include "image.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
{
	void image::read(zone_reader& reader, GfxImage* asset)
	{
		check_layout(reader, *asset, {&asset->pixels, &asset->streamParts});

		reader.push_stream(asset->streaming ? XFILE_BLOCK_STREAMER : XFILE_BLOCK_PHYSICAL);
		reader.read_array(asset->pixels, asset->streaming ? 0xFFFF : 0xFF, asset->pixelSize);
		reader.pop_stream();

		require_empty("streamParts", asset->streamPartCount, asset->streamParts);
	}
}
