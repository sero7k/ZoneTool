#include <std_include.hpp>
#include "converter.hpp"

#include <formats/image_compress.hpp>

#include <list>

namespace zonetool::t9::converter::t7::image
{
	namespace
	{
		std::unordered_map<std::string, bool> converted_images;

		const GfxImage* resolve(const GfxImage* asset)
		{
			if (zonetool::t9::image::is_placeholder(asset))
			{
				if (const auto* loaded = static_cast<const GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, xhash_name(asset->name))))
				{
					return loaded;
				}
			}

			return asset;
		}

		const DirectX::ScratchImage* decode_rgba8(const GfxImage* asset)
		{
			static std::list<std::pair<std::string, std::optional<DirectX::ScratchImage>>> cache;
			const auto name = xhash_name(asset->name);
			for (auto entry = cache.begin(); entry != cache.end(); ++entry)
			{
				if (entry->first == name)
				{
					cache.splice(cache.begin(), cache, entry);
					return cache.front().second ? &*cache.front().second : nullptr;
				}
			}

			if (cache.size() >= 8)
			{
				cache.pop_back();
			}

			auto& decoded = cache.emplace_front(name, std::nullopt).second;
			const auto loaded = load_image(asset);
			if (!loaded)
			{
				return nullptr;
			}

			const auto& surface = *loaded->GetImage(0, 0, 0);
			const auto format = DirectX::IsSRGB(surface.format) ? DXGI_FORMAT_R8G8B8A8_UNORM_SRGB : DXGI_FORMAT_R8G8B8A8_UNORM;
			DirectX::ScratchImage texels;
			const auto result = DirectX::IsCompressed(surface.format) ? DirectX::Decompress(surface, format, texels)
				: DirectX::Convert(surface, format, DirectX::TEX_FILTER_DEFAULT, DirectX::TEX_THRESHOLD_DEFAULT, texels);
			if (FAILED(result))
			{
				return nullptr;
			}

			decoded = std::move(texels);
			return &*decoded;
		}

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

		bool should_stream(const DirectX::TexMetadata& metadata)
		{
			return metadata.mipLevels > 4 && metadata.width * metadata.height >= 128 * 128;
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

	zonetool::t7::GfxImage* convert(const std::string& name, const DirectX::ScratchImage* image, const zonetool::t7::GfxImageSemantic semantic,
		utils::memory::allocator& allocator)
	{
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

	zonetool::t7::GfxImage* convert(const GfxImage* asset, const zonetool::t7::GfxImageSemantic semantic, utils::memory::allocator& allocator)
	{
		const auto image = load_image(asset);
		return image ? convert(xhash_name(asset->name), &*image, semantic, allocator) : nullptr;
	}

	std::optional<std::string> dump_with_alpha(const GfxImage* color, const GfxImage* alpha, const zonetool::t7::GfxImageSemantic semantic)
	{
		color = resolve(color);
		alpha = resolve(alpha);
		const auto name = std::format("{}_{}", xhash_name(color->name), xhash_name(alpha->name).substr(5));
		if (const auto known = converted_images.find(name); known != converted_images.end())
		{
			return known->second ? std::optional(name) : std::nullopt;
		}

		auto& converted = converted_images[name];
		const auto color_image = load_image(color);
		const auto alpha_image = load_image(alpha);
		if (!color_image || !alpha_image)
		{
			return {};
		}

		DirectX::ScratchImage color_texels, alpha_texels;
		const auto& color_surface = *color_image->GetImage(0, 0, 0);
		const auto& alpha_surface = *alpha_image->GetImage(0, 0, 0);
		if (FAILED(DirectX::Decompress(color_surface, DXGI_FORMAT_R32G32B32A32_FLOAT, color_texels))
			|| FAILED(DirectX::Decompress(alpha_surface, DXGI_FORMAT_R32G32B32A32_FLOAT, alpha_texels)))
		{
			return {};
		}

		DirectX::ScratchImage resized_alpha;
		const auto* alpha_values = reinterpret_cast<const float*>(alpha_texels.GetPixels());
		if (alpha_surface.width != color_surface.width || alpha_surface.height != color_surface.height)
		{
			if (FAILED(DirectX::Resize(*alpha_texels.GetImage(0, 0, 0), color_surface.width, color_surface.height, DirectX::TEX_FILTER_LINEAR, resized_alpha)))
			{
				return {};
			}

			alpha_values = reinterpret_cast<const float*>(resized_alpha.GetPixels());
		}

		auto* values = reinterpret_cast<float*>(color_texels.GetPixels());
		for (auto i = 0u; i < color_surface.width * color_surface.height; i++)
		{
			values[i * 4 + 3] = alpha_values[i * 4 + 3];
		}

		DirectX::ScratchImage mips;
		if (FAILED(DirectX::GenerateMipMaps(*color_texels.GetImage(0, 0, 0), DirectX::TEX_FILTER_DEFAULT, 0, mips)))
		{
			return {};
		}

		const auto compressed = image_compress::compress(mips, DXGI_FORMAT_BC7_UNORM_SRGB, DirectX::TEX_COMPRESS_DEFAULT);
		if (!compressed)
		{
			return {};
		}

		utils::memory::allocator allocator;
		auto* image = convert(name, &*compressed, semantic, allocator);
		if (!image)
		{
			return {};
		}

		write_asset(zonetool::t7::ASSET_TYPE_IMAGE, image, name);
		converted = true;
		return name;
	}

	std::optional<std::string> dump_tinted(const GfxImage* color, const std::array<float, 3>& tint, const GfxImage* mask, const zonetool::t7::GfxImageSemantic semantic)
	{
		color = resolve(color);
		mask = mask ? resolve(mask) : nullptr;
		auto key = std::format("{}{}{}{}", tint[0], tint[1], tint[2], mask ? xhash_name(mask->name) : std::string());
		const auto name = std::format("{}_t{:08x}", xhash_name(color->name), hash_name(key));
		if (const auto known = converted_images.find(name); known != converted_images.end())
		{
			return known->second ? std::optional(name) : std::nullopt;
		}

		auto& converted = converted_images[name];
		const auto* color_texels = decode_rgba8(color);
		if (!color_texels)
		{
			return {};
		}

		const auto& color_surface = *color_texels->GetImage(0, 0, 0);
		const std::uint8_t* mask_values = nullptr;
		DirectX::ScratchImage resized_mask;
		if (mask)
		{
			const auto* mask_texels = decode_rgba8(mask);
			if (!mask_texels)
			{
				return {};
			}

			const auto& mask_surface = *mask_texels->GetImage(0, 0, 0);
			mask_values = mask_surface.pixels;
			if (mask_surface.width != color_surface.width || mask_surface.height != color_surface.height)
			{
				if (FAILED(DirectX::Resize(mask_surface, color_surface.width, color_surface.height, DirectX::TEX_FILTER_LINEAR, resized_mask)))
				{
					return {};
				}

				mask_values = resized_mask.GetPixels();
			}
		}

		DirectX::ScratchImage tinted;
		if (FAILED(tinted.Initialize2D(color_surface.format, color_surface.width, color_surface.height, 1, 1)))
		{
			return {};
		}

		const auto* source = color_surface.pixels;
		auto* values = tinted.GetPixels();
		const auto count = color_surface.width * color_surface.height;
		for (auto i = 0u; i < count; i++)
		{
			const auto amount = mask_values ? mask_values[i * 4] / 255.0f : 1.0f;
			for (auto c = 0; c < 3; c++)
			{
				const auto value = source[i * 4 + c] * (1.0f + amount * (tint[c] - 1.0f)); // diffuseConsts.colorTint by tintMask (t9_iw8 dump_color)
				values[i * 4 + c] = static_cast<std::uint8_t>(std::clamp(value + 0.5f, 0.0f, 255.0f));
			}

			values[i * 4 + 3] = source[i * 4 + 3];
		}

		DirectX::ScratchImage mips;
		if (FAILED(DirectX::GenerateMipMaps(*tinted.GetImage(0, 0, 0), DirectX::TEX_FILTER_DEFAULT, 0, mips)))
		{
			return {};
		}

		const auto compressed = image_compress::compress(mips, DirectX::IsSRGB(color_surface.format) ? DXGI_FORMAT_BC7_UNORM_SRGB : DXGI_FORMAT_BC7_UNORM, DirectX::TEX_COMPRESS_DEFAULT);
		if (!compressed)
		{
			return {};
		}

		utils::memory::allocator allocator;
		auto* image = convert(name, &*compressed, semantic, allocator);
		if (!image)
		{
			return {};
		}

		write_asset(zonetool::t7::ASSET_TYPE_IMAGE, image, name);
		converted = true;
		return name;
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

	std::string dump_grade_lut(const std::string& name, const GfxImage* grade, unsigned int grade_table)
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

		const auto source = grade ? load_image(resolve(grade)) : std::nullopt;
		DirectX::ScratchImage table;
		if (source && (source->GetMetadata().format == DXGI_FORMAT_R10G10B10A2_UNORM ||
			SUCCEEDED(DirectX::Convert(*source->GetImage(0, 0, 0), DXGI_FORMAT_R10G10B10A2_UNORM, DirectX::TEX_FILTER_DEFAULT, 0.0f, table))))
		{
			const auto* texture = source->GetMetadata().format == DXGI_FORMAT_R10G10B10A2_UNORM ? source->GetImage(0, 0, 0) : table.GetImage(0, 0, 0);
			if (grade_table >= 4)
			{
				ZONETOOL_WARNING("LUT \"%s\": T9 grade table %u is not in the picture, table 0 is used", name.data(), grade_table);
				grade_table = 0;
			}

			if (texture->width >= size * size && texture->height >= size * 4)
			{
				for (auto y = 0u; y < image->height; y++)
				{
					const auto* row = reinterpret_cast<const std::uint32_t*>(texture->pixels + (grade_table * size + y % size) * texture->rowPitch); // TODO: hint (CodLegacyClient grade.rs)
					std::copy_n(row, size * size, texels + static_cast<std::size_t>(y) * image->width);
				}

				ZONETOOL_INFO("LUT \"%s\": T9 grade table %u of \"%s\" in every band", name.data(), grade_table, xhash_name(grade->name).data());
			}
			else
			{
				ZONETOOL_WARNING("LUT \"%s\": T9 grade picture %zux%zu is smaller than 4 tables of 32^3", name.data(), texture->width, texture->height);
			}
		}
		else if (grade)
		{
			ZONETOOL_WARNING("LUT \"%s\": T9 grade picture \"%s\" cannot be read", name.data(), xhash_name(grade->name).data());
		}

		image->pixels = reinterpret_cast<zonetool::t7::byte*>(texels);
		image->totalSize = static_cast<std::uint32_t>(texel_count * sizeof(std::uint32_t));
		write_asset(zonetool::t7::ASSET_TYPE_IMAGE, image, name);
		return name;
	}

	bool dump(const GfxImage* asset, const zonetool::t7::GfxImageSemantic semantic)
	{
		asset = resolve(asset);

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
