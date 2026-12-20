#include <std_include.hpp>
#include "converter.hpp"

namespace zonetool::t9::converter::t7::image
{
	namespace
	{
		std::unordered_map<std::string, bool> converted_images;

		std::string copy_levels(const DirectX::ScratchImage& image, const std::size_t first_level = 0)
		{
			std::string pixels;
			for (auto level = first_level; level < image.GetMetadata().mipLevels; level++)
			{
				const auto* surface = image.GetImage(level, 0, 0);
				pixels.append(reinterpret_cast<const char*>(surface->pixels), surface->slicePitch);
			}

			return pixels;
		}

		bool should_stream(const DirectX::TexMetadata&)
		{
			return false; // TODO: BO3 never loads our streamed image parts, the world drew only the fallback mips
		}

		std::size_t get_fallback_level(const DirectX::ScratchImage& image)
		{
			const auto& metadata = image.GetMetadata();
			for (auto level = 0u; level < metadata.mipLevels; level++)
			{
				const auto* surface = image.GetImage(level, 0, 0);
				if (std::min(surface->width, surface->height) <= 4)
				{
					return level;
				}
			}

			return metadata.mipLevels - 1;
		}

		void add_streamed_parts(const std::string& name, const DirectX::ScratchImage& image, zonetool::t7::GfxImage* converted,
			utils::memory::allocator& allocator)
		{
			const auto& metadata = image.GetMetadata();
			const auto part_count = std::size(converted->streamedParts);
			for (auto part = 0u; part < part_count; part++)
			{
				const auto first_level = part_count - 1 - part;
				const auto* top = image.GetImage(first_level, 0, 0);
				const auto pixels = copy_levels(image, first_level);

				auto& info = converted->streamedParts[part];
				info.levelCountAndSize.levelCount = static_cast<std::uint32_t>(metadata.mipLevels - first_level);
				info.levelCountAndSize.pixelSize = static_cast<std::uint32_t>(pixels.size());
				info.width = static_cast<std::uint16_t>(top->width);
				info.height = static_cast<std::uint16_t>(top->height);
				info.xpakEntry.key = zonetool::t7::xpak::make_key(std::format("{}#{}", name, part));
				write_stream(info.xpakEntry.key, pixels);
			}

			const auto fallback_level = get_fallback_level(image);
			const auto* fallback = image.GetImage(fallback_level, 0, 0);
			converted->streamedPartCount = static_cast<std::uint8_t>(part_count);
			converted->streaming = 1;
			converted->fallbackLevel = static_cast<std::uint8_t>(fallback_level);
			converted->fallbackSize = static_cast<std::uint32_t>(fallback->slicePitch);
			converted->fallbackPixels = allocator.allocate_array<std::uint8_t>(fallback->slicePitch);
			std::memcpy(converted->fallbackPixels, fallback->pixels, fallback->slicePitch);
		}
	}

	std::uint32_t hash_name(const std::string& name)
	{
		std::uint32_t hash = 0;
		for (const auto c : name)
		{
			hash = hash * 33 ^ static_cast<std::uint8_t>(c);
		}

		return hash;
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

		const auto stream = should_stream(metadata);
		const auto pixels = stream ? std::string() : copy_levels(*image);

		auto* converted = allocator.allocate<zonetool::t7::GfxImage>();
		converted->name = allocator.duplicate_string(name);
		converted->hash = hash_name(name);
		converted->semantic = semantic;
		converted->mapType = zonetool::t7::MAPTYPE_2D;
		converted->category = zonetool::t7::IMG_CATEGORY_LOAD_FROM_FILE;
		converted->width = converted->width1 = static_cast<std::uint16_t>(metadata.width);
		converted->height = converted->height1 = static_cast<std::uint16_t>(metadata.height);
		converted->depth = 1;
		converted->levelCount = converted->levelCount1 = static_cast<std::uint8_t>(metadata.mipLevels);
		converted->alignment = 16;
		converted->format = static_cast<std::uint32_t>(metadata.format);

		if (stream)
		{
			add_streamed_parts(name, *image, converted, allocator);
			converted->totalSize = converted->streamedParts[std::size(converted->streamedParts) - 1].levelCountAndSize.pixelSize;
			converted->pixels = allocator.allocate_array<std::uint8_t>(converted->totalSize);
			return converted;
		}

		converted->totalSize = static_cast<std::uint32_t>(pixels.size());
		converted->pixels = allocator.allocate_array<std::uint8_t>(pixels.size());
		std::memcpy(converted->pixels, pixels.data(), pixels.size());
		return converted;
	}

	zonetool::t7::GfxImage* dump_blank(const std::string& name, const DXGI_FORMAT format, const unsigned int width, const unsigned int height,
		utils::memory::allocator& allocator)
	{
		auto* image = allocator.allocate<zonetool::t7::GfxImage>();
		image->name = allocator.duplicate_string(name);
		image->hash = hash_name(name);
		image->mapType = zonetool::t7::MAPTYPE_2D;
		image->category = zonetool::t7::IMG_CATEGORY_LIGHTMAP;
		image->width = image->width1 = static_cast<std::uint16_t>(width);
		image->height = image->height1 = static_cast<std::uint16_t>(height);
		image->depth = 1;
		image->levelCount = image->levelCount1 = 1;
		image->alignment = 16;
		image->format = format;
		image->totalSize = static_cast<std::uint32_t>(width * height * DirectX::BitsPerPixel(format) / 8);
		image->pixels = allocator.allocate_array<zonetool::t7::byte>(image->totalSize);
		write_asset(zonetool::t7::ASSET_TYPE_IMAGE, image, name);
		return image;
	}

	zonetool::t7::GfxImage* dump_white_cookie_array(utils::memory::allocator& allocator)
	{
		const auto size = 512u;
		const auto levels = 10u;
		const std::string name = "*cookie_array"; // stock name, bound without a null check
		auto* image = allocator.allocate<zonetool::t7::GfxImage>();
		image->name = allocator.duplicate_string(name);
		image->hash = hash_name(name);
		image->mapType = zonetool::t7::MAPTYPE_2D_ARRAY;
		image->category = zonetool::t7::IMG_CATEGORY_LIGHTMAP;
		image->width = image->width1 = size;
		image->height = image->height1 = size;
		image->depth = 1;
		image->levelCount = image->levelCount1 = levels;
		image->alignment = 16;
		image->format = DXGI_FORMAT_R8G8B8A8_UNORM;

		auto texels = 0u;
		for (auto level = 0u, side = size; level < levels; level++, side = std::max(side / 2, 1u))
		{
			texels += side * side;
		}

		image->totalSize = texels * 4;
		image->pixels = allocator.allocate_array<zonetool::t7::byte>(image->totalSize);
		std::memset(image->pixels, 0xFF, image->totalSize);
		write_asset(zonetool::t7::ASSET_TYPE_IMAGE, image, name);
		return image;
	}

	std::string dump_identity_lut(const std::string& name)
	{
		const auto size = 32u;
		const auto bands = 32u; // stock LUT pages, band 0 is the default grade
		utils::memory::allocator allocator;
		auto* image = allocator.allocate<zonetool::t7::GfxImage>();
		image->name = allocator.duplicate_string(name);
		image->hash = hash_name(name);
		image->semantic = zonetool::t7::IMG_SEMANTIC_LUT_TPAGE;
		image->mapType = zonetool::t7::MAPTYPE_2D;
		image->category = zonetool::t7::IMG_CATEGORY_LOAD_FROM_FILE;
		image->width = image->width1 = static_cast<std::uint16_t>(size * size);
		image->height = image->height1 = static_cast<std::uint16_t>(size * bands);
		image->depth = 1;
		image->levelCount = image->levelCount1 = 1;
		image->alignment = 16;
		image->format = DXGI_FORMAT_R10G10B10A2_UNORM;

		const auto texel_count = static_cast<std::size_t>(image->width) * image->height;
		auto* texels = allocator.allocate_array<std::uint32_t>(texel_count);
		const auto step = 1023u / (size - 1);
		for (auto y = 0u; y < image->height; y++)
		{
			for (auto x = 0u; x < image->width; x++)
			{
				const auto red = x % size * step;
				const auto green = y % size * step;
				const auto blue = x / size * step;
				texels[y * image->width + x] = red | green << 10 | blue << 20 | 3u << 30;
			}
		}

		image->pixels = reinterpret_cast<zonetool::t7::byte*>(texels);
		image->totalSize = static_cast<std::uint32_t>(texel_count * sizeof(std::uint32_t));
		write_asset(zonetool::t7::ASSET_TYPE_IMAGE, image, name);
		return name;
	}

	bool dump(const GfxImage* asset, const zonetool::t7::GfxImageSemantic semantic)
	{
		if (zonetool::t9::image::is_placeholder(asset))
		{
			if (const auto* loaded = static_cast<const GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, xhash_name(asset->name))))
			{
				asset = loaded;
			}
		}

		const auto name = xhash_name(asset->name);
		if (const auto known = converted_images.find(name); known != converted_images.end())
		{
			return known->second;
		}

		utils::memory::allocator allocator;
		auto* converted = convert(asset, semantic, allocator);
		if (converted)
		{
			write_asset(zonetool::t7::ASSET_TYPE_IMAGE, converted, name);
		}

		return converted_images[name] = converted != nullptr;
	}

	void clear()
	{
		converted_images.clear();
	}
}
