#include <std_include.hpp>
#include "image.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
{
	void image::read(zone_reader& reader, GfxImage* asset)
	{
		check_layout(reader, *asset, {&asset->fallback, &asset->pixels, &asset->streamParts});

		if (const auto fallback = reader.read_array(asset->fallback, 7))
		{
			check_layout(reader, *fallback, {&fallback->pixels});
			reader.read_array(fallback->pixels, 0xFF, fallback->pixelSize);
		}

		reader.push_stream(asset->streaming ? XFILE_BLOCK_STREAMER : XFILE_BLOCK_PHYSICAL);
		reader.read_array(asset->pixels, asset->streaming ? 0xFFFF : 0xFF, asset->pixelSize);
		reader.pop_stream();

		reader.read_array(asset->streamParts, 7, asset->streamPartCount);
	}
}
