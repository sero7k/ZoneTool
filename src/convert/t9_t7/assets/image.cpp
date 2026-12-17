#include <std_include.hpp>
#include "converter.hpp"

namespace zonetool::t9::converter::t7::image
{
	namespace
	{
		std::uint32_t hash_image_name(const std::string& name)
		{
			std::uint32_t hash = 0;
			for (const auto c : name)
			{
				hash = hash * 33 ^ static_cast<std::uint8_t>(c);
			}

			return hash;
		}

		std::string copy_levels(const DirectX::ScratchImage& image)
		{
			std::string pixels;
			for (auto level = 0u; level < image.GetMetadata().mipLevels; level++)
			{
				const auto* surface = image.GetImage(level, 0, 0);
				pixels.append(reinterpret_cast<const char*>(surface->pixels), surface->slicePitch);
			}

			return pixels;
		}
	}

	zonetool::t7::GfxImage* convert(const GfxImage* asset, const zonetool::t7::GfxImageSemantic semantic, utils::memory::allocator& allocator)
	{
		const auto name = xhash_name(asset->name);
		const auto image = load_image(asset);
		if (!image)
		{
			return nullptr;
		}

		const auto& metadata = image->GetMetadata();
		if (metadata.dimension != DirectX::TEX_DIMENSION_TEXTURE2D || metadata.arraySize != 1)
		{
			ZONETOOL_WARNING("Image \"%s\" is not a single 2D texture, it is not converted", name.data());
			return nullptr;
		}

		const auto pixels = copy_levels(*image);

		auto* converted = allocator.allocate<zonetool::t7::GfxImage>();
		converted->name = allocator.duplicate_string(name);
		converted->hash = hash_image_name(name);
		converted->semantic = semantic;
		converted->mapType = zonetool::t7::MAPTYPE_2D;
		converted->category = zonetool::t7::IMG_CATEGORY_LOAD_FROM_FILE;
		converted->width = converted->width1 = static_cast<std::uint16_t>(metadata.width);
		converted->height = converted->height1 = static_cast<std::uint16_t>(metadata.height);
		converted->depth = 1;
		converted->levelCount = converted->levelCount1 = static_cast<std::uint8_t>(metadata.mipLevels);
		converted->alignment = 16;
		converted->format = static_cast<std::uint32_t>(metadata.format);
		converted->totalSize = static_cast<std::uint32_t>(pixels.size());
		converted->pixels = allocator.allocate_array<std::uint8_t>(pixels.size());
		std::memcpy(converted->pixels, pixels.data(), pixels.size());
		return converted;
	}

	void dump(const GfxImage* asset, const zonetool::t7::GfxImageSemantic semantic)
	{
		const auto name = xhash_name(asset->name);
		if (!mark_written(zonetool::t7::ASSET_TYPE_IMAGE, name))
		{
			return;
		}

		utils::memory::allocator allocator;
		if (auto* converted = convert(asset, semantic, allocator))
		{
			write_asset(zonetool::t7::ASSET_TYPE_IMAGE, converted, name);
		}
	}
}
