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

	void texture_combo::read(zone_reader& reader, TextureCombo* asset)
	{
		check_layout(reader, *asset, {&asset->records});
		const auto records = reader.read_array(asset->records, 7, asset->recordCount);
		for (auto i = 0u; records && i < asset->recordCount; i++)
		{
			check_layout(reader, records[i], {&records[i].unknown0, &records[i].images, &records[i].image});
			reader.read_asset(ASSET_TYPE_IMAGE, records[i].unknown0);
			const auto images = reader.read_array(records[i].images, 7, records[i].imageCount);
			for (auto j = 0u; images && j < records[i].imageCount; j++)
			{
				reader.read_asset(ASSET_TYPE_IMAGE, images[j].image);
			}
			reader.read_asset(ASSET_TYPE_IMAGE, records[i].image);
		}
	}
}
