#include "std_include.hpp"
#include "image.hpp"

#include <t8/assets/image.hpp>

namespace zonetool::t8::converter::t7::image
{
	namespace
	{
		constexpr auto stream_part_count = std::extent_v<decltype(zonetool::t7::GfxImage::streamedParts)>;

		std::string copy_levels(const DirectX::ScratchImage& image, const std::size_t first_level)
		{
			std::string pixels;
			for (auto level = first_level; level < image.GetMetadata().mipLevels; level++)
			{
				const auto surface = image.GetImage(level, 0, 0);
				pixels.append(reinterpret_cast<const char*>(surface->pixels), surface->slicePitch);
			}

			return pixels;
		}

		bool should_stream(const DirectX::TexMetadata& metadata)
		{
			const auto is_block_aligned = metadata.width % 32 == 0 && metadata.height % 32 == 0;
			return metadata.mipLevels > stream_part_count && metadata.width * metadata.height >= 128 * 128 && is_block_aligned;
		}

		std::size_t get_fallback_level(const DirectX::ScratchImage& image)
		{
			const auto level_count = image.GetMetadata().mipLevels;
			for (std::size_t level = 0; level < level_count; level++)
			{
				const auto surface = image.GetImage(level, 0, 0);
				if (std::min(surface->width, surface->height) <= 4 || surface->width % 8 != 0 || surface->height % 8 != 0)
				{
					return level;
				}
			}

			return level_count - 1;
		}

		void add_streamed_parts(const std::string& name, const DirectX::ScratchImage& image, zonetool::t7::GfxImage* converted,
			utils::memory::allocator& allocator)
		{
			for (std::size_t part = 0; part < stream_part_count; part++)
			{
				const auto first_level = stream_part_count - 1 - part;
				const auto top = image.GetImage(first_level, 0, 0);
				const auto pixels = copy_levels(image, first_level);

				auto& info = converted->streamedParts[part];
				info.levelCountAndSize.levelCount = static_cast<std::uint32_t>(image.GetMetadata().mipLevels - first_level);
				info.levelCountAndSize.pixelSize = static_cast<std::uint32_t>(pixels.size());
				info.width = static_cast<std::uint16_t>(top->width);
				info.height = static_cast<std::uint16_t>(top->height);
				info.xpakEntry.key = zonetool::t7::xpak::make_key(std::format("{}#{}", name, part));
				write_stream(info.xpakEntry.key, pixels);
			}

			const auto fallback_level = get_fallback_level(image);
			const auto fallback = image.GetImage(fallback_level, 0, 0);
			converted->streamedPartCount = static_cast<std::uint8_t>(stream_part_count);
			converted->streaming = 1;
			converted->fallbackLevel = static_cast<std::uint8_t>(fallback_level);
			converted->fallbackSize = static_cast<std::uint32_t>(fallback->slicePitch);
			converted->fallbackPixels = allocator.allocate_array<std::uint8_t>(fallback->slicePitch);
			std::memcpy(converted->fallbackPixels, fallback->pixels, fallback->slicePitch);
			converted->totalSize = converted->streamedParts[stream_part_count - 1].levelCountAndSize.pixelSize;
			converted->pixels = allocator.allocate_array<std::uint8_t>(converted->totalSize);
		}

		zonetool::t7::GfxImage* convert(const GfxImage* asset, const DirectX::ScratchImage& image, utils::memory::allocator& allocator)
		{
			const auto& metadata = image.GetMetadata();
			const auto name = xhash_name(asset->name);

			const auto converted = allocator.allocate<zonetool::t7::GfxImage>();
			converted->name = allocator.duplicate_string(name);
			converted->hash = hash_name(name);
			converted->semantic = zonetool::t7::IMG_SEMANTIC_UNKNOWN;
			converted->mapType = zonetool::t7::MAPTYPE_2D;
			converted->category = zonetool::t7::IMG_CATEGORY_LOAD_FROM_FILE;
			converted->width = converted->width1 = static_cast<std::uint16_t>(metadata.width);
			converted->height = converted->height1 = static_cast<std::uint16_t>(metadata.height);
			converted->depth = 1;
			converted->levelCount = converted->levelCount1 = static_cast<std::uint8_t>(metadata.mipLevels);
			converted->alignment = 16;
			converted->format = static_cast<std::uint32_t>(metadata.format);

			if (should_stream(metadata))
			{
				add_streamed_parts(name, image, converted, allocator);
				return converted;
			}

			const auto pixels = copy_levels(image, 0);
			converted->totalSize = static_cast<std::uint32_t>(pixels.size());
			converted->pixels = allocator.allocate_array<std::uint8_t>(pixels.size());
			std::memcpy(converted->pixels, pixels.data(), pixels.size());
			return converted;
		}
	}

	void dump(const GfxImage* asset)
	{
		const auto name = xhash_name(asset->name);
		if (!asset->format || !mark_written(zonetool::t7::ASSET_TYPE_IMAGE, name))
		{
			return;
		}

		if (asset->mapType != MAPTYPE_2D)
		{
			ZONETOOL_WARNING("Image \"%s\" is not a single 2D texture, it is not converted", name.data());
			return;
		}

		const auto image = load_image(asset);
		if (!image)
		{
			return;
		}

		utils::memory::allocator allocator;
		write_asset(zonetool::t7::ASSET_TYPE_IMAGE, convert(asset, *image, allocator), name);
	}
}
