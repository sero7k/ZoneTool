#include "std_include.hpp"
#include "image.hpp"

namespace zonetool::t8::converter::t9::image
{
	zonetool::t9::GfxImage* convert(const GfxImage* source, converted_assets& assets)
	{
		const auto* asset = resolve(ASSET_TYPE_IMAGE, source);
		if (!asset)
		{
			return nullptr;
		}

		const auto [converted, is_new] = assets.add<zonetool::t9::GfxImage>(asset);
		if (!is_new)
		{
			return converted;
		}

		converted->name = convert_name(asset->name);
		converted->pixels = asset->pixels;
		converted->pixelSize = asset->pixelSize;
		converted->format = asset->format;
		converted->width = asset->width;
		converted->height = asset->height;
		converted->depth = asset->depth;
		converted->mapType = static_cast<zonetool::t9::GfxImageMapType>(asset->mapType);
		converted->levelCount = asset->levelCount;
		if (asset->streaming)
		{
			converted->flags = zonetool::t9::GFX_IMAGE_FLAG_STREAMED;
			converted->streamPartCount = asset->streamPartCount;
			converted->streamParts = assets.allocator.allocate_array<zonetool::t9::GfxImageStreamPart>(asset->streamPartCount);
			for (auto i = 0u; asset->streamParts && i < asset->streamPartCount; i++)
			{
				converted->streamParts[i].key = asset->streamParts[i].key;
				converted->streamParts[i].packedEnd = asset->streamParts[i].packedEnd;
			}
		}

		return converted;
	}
}
