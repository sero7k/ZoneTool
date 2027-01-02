#include <std_include.hpp>
#include "converter.hpp"
#include "../color_space.hpp"
#include "../look.hpp"

#include <formats/images/image_compress.hpp>
#include <io/output_cache.hpp>
#include <utils/flags.hpp>

#include <bit>
#include <execution>
#include <functional>
#include <list>
#include <numbers>
#include <ranges>

namespace zonetool::t9::converter::t7::image
{
	namespace
	{
		using rgb = std::array<float, 3>;

		std::size_t get_max_image_size()
		{
			static const auto max_size = std::stoull(utils::flags::get_flag("max_image_size").value_or("0"));
			return max_size;
		}

		std::optional<DirectX::ScratchImage> load_limited_image(const GfxImage* asset)
		{
			auto image = load_image(asset);
			const auto max_size = get_max_image_size();
			if (!image || !max_size || image->GetMetadata().dimension != DirectX::TEX_DIMENSION_TEXTURE2D || image->GetMetadata().arraySize != 1)
			{
				return image;
			}

			auto metadata = image->GetMetadata();
			auto first_level = 0u;
			while (metadata.mipLevels > 1 && std::max(metadata.width, metadata.height) > max_size)
			{
				metadata.width = std::max<std::size_t>(metadata.width / 2, 1);
				metadata.height = std::max<std::size_t>(metadata.height / 2, 1);
				metadata.mipLevels--;
				first_level++;
			}

			DirectX::ScratchImage limited;
			if (!first_level || FAILED(limited.Initialize(metadata)))
			{
				return image;
			}

			for (auto level = 0u; level < metadata.mipLevels; level++)
			{
				const auto* surface = image->GetImage(first_level + level, 0, 0);
				std::memcpy(limited.GetImage(level, 0, 0)->pixels, surface->pixels, surface->slicePitch);
			}

			return limited;
		}

		std::optional<DirectX::ScratchImage> generate_cutout_mips(const DirectX::Image& surface) // colors weighted by alpha, alpha test coverage kept
		{
			const auto alpha_reference = 0.5f; // gbuffer_lit
			auto* values = reinterpret_cast<float*>(surface.pixels);
			for (auto i = 0u; i < surface.width * surface.height; i++)
			{
				const auto weight = std::max(values[i * 4 + 3], 1.0f / 1024.0f);
				std::transform(values + i * 4, values + i * 4 + 3, values + i * 4, [weight](const float value) { return value * weight; });
			}

			DirectX::ScratchImage weighted;
			if (FAILED(DirectX::GenerateMipMaps(surface, DirectX::TEX_FILTER_FORCE_NON_WIC, 0, weighted)))
			{
				return {};
			}

			auto* texels = reinterpret_cast<float*>(weighted.GetPixels());
			for (auto i = 0u; i < weighted.GetPixelsSize() / sizeof(float); i += 4)
			{
				const auto weight = std::max(texels[i + 3], 1.0f / 1024.0f);
				std::transform(texels + i, texels + i + 3, texels + i, [weight](const float value) { return std::min(value / weight, 1.0f); });
			}

			DirectX::ScratchImage mips;
			if (FAILED(mips.Initialize(weighted.GetMetadata()))
				|| FAILED(DirectX::ScaleMipMapsAlphaForCoverage(weighted.GetImages(), weighted.GetImageCount(), weighted.GetMetadata(), 0, alpha_reference, mips)))
			{
				return {};
			}

			return mips;
		}

		std::unordered_map<std::string, bool> converted_images;
		auto exposure_ratio = 0.5f / 0.18f;
		std::unordered_map<std::string, float> peaks;
		std::unordered_set<std::string> whole_images;
		std::unordered_map<std::string, std::optional<leaf_scatter>> leaf_scatters;

		std::uint64_t get_fingerprint(const std::string& name, const zonetool::t7::GfxImageSemantic semantic) // the name holds the source hash and the bake settings
		{
			return fingerprint{}.add_value(cache_revision::t9_t7_image).add_value(get_max_image_size()).add(name).add_value(semantic).add_value<std::uint8_t>(whole_images.contains(name) ? 2 : 0).value();
		}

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

		HRESULT decode_surface(const DirectX::Image& surface, const DXGI_FORMAT format, DirectX::ScratchImage& texels)
		{
			if (surface.format == format)
			{
				return texels.InitializeFromImage(surface); // DirectX::Convert refuses it
			}

			return DirectX::IsCompressed(surface.format) ? DirectX::Decompress(surface, format, texels)
				: DirectX::Convert(surface, format, DirectX::TEX_FILTER_FORCE_NON_WIC, DirectX::TEX_THRESHOLD_DEFAULT, texels);
		}

		const DirectX::ScratchImage* decode_rgba8(const GfxImage* asset)
		{
			asset = resolve(asset);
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
			const auto loaded = load_limited_image(asset);
			if (!loaded)
			{
				return nullptr;
			}

			const auto& surface = *loaded->GetImage(0, 0, 0);
			const auto format = DirectX::IsSRGB(surface.format) ? DXGI_FORMAT_R8G8B8A8_UNORM_SRGB : DXGI_FORMAT_R8G8B8A8_UNORM;
			DirectX::ScratchImage texels;
			if (FAILED(decode_surface(surface, format, texels)))
			{
				return nullptr;
			}

			decoded = std::move(texels);
			return &*decoded;
		}

		std::optional<DirectX::ScratchImage> decode_levels(const GfxImage* asset)
		{
			asset = resolve(asset);
			auto loaded = load_limited_image(asset);
			if (!loaded)
			{
				return {};
			}

			const auto metadata = loaded->GetMetadata();
			if (metadata.format == DXGI_FORMAT_R8G8B8A8_UNORM || metadata.format == DXGI_FORMAT_R8G8B8A8_UNORM_SRGB)
			{
				return loaded; // DirectX::Convert refuses it
			}

			DirectX::ScratchImage texels;
			const auto result = DirectX::IsCompressed(metadata.format)
				? DirectX::Decompress(loaded->GetImages(), loaded->GetImageCount(), metadata, DirectX::IsSRGB(metadata.format) ? DXGI_FORMAT_R8G8B8A8_UNORM_SRGB : DXGI_FORMAT_R8G8B8A8_UNORM, texels)
				: DirectX::Convert(loaded->GetImages(), loaded->GetImageCount(), metadata, DXGI_FORMAT_R8G8B8A8_UNORM, DirectX::TEX_FILTER_FORCE_NON_WIC, DirectX::TEX_THRESHOLD_DEFAULT, texels);
			return SUCCEEDED(result) ? std::optional(std::move(texels)) : std::nullopt;
		}

		std::optional<DirectX::ScratchImage> decode_float(const GfxImage* asset)
		{
			const auto loaded = load_limited_image(asset);
			if (!loaded)
			{
				return {};
			}

			DirectX::ScratchImage texels;
			return SUCCEEDED(decode_surface(*loaded->GetImage(0, 0, 0), DXGI_FORMAT_R32G32B32A32_FLOAT, texels)) ? std::optional(std::move(texels)) : std::nullopt;
		}

		std::optional<DirectX::ScratchImage> decode_light(const GfxImage* asset) // HDR pictures are BT.2020, T9 converts only the others (PS 1d64c07657aee4b6)
		{
			auto texels = decode_float(asset);
			auto* values = texels ? reinterpret_cast<float*>(texels->GetPixels()) : nullptr;
			for (auto i = 0ull; values && i < texels->GetPixelsSize() / sizeof(float); i += 4)
			{
				const auto light = bt2020_to_bt709({values[i], values[i + 1], values[i + 2]});
				std::ranges::copy(light, values + i);
			}

			return texels;
		}

		void copy_opacity_levels(const DirectX::ScratchImage& mips, const GfxImage* opacity, const std::size_t channel, const float scale) // T9 keeps thin leaves in its small levels
		{
			const auto loaded = load_image(opacity);
			DirectX::ScratchImage levels;
			if (!loaded || (DirectX::IsCompressed(loaded->GetMetadata().format)
				? FAILED(DirectX::Decompress(loaded->GetImages(), loaded->GetImageCount(), loaded->GetMetadata(), DXGI_FORMAT_R32G32B32A32_FLOAT, levels))
				: FAILED(DirectX::Convert(loaded->GetImages(), loaded->GetImageCount(), loaded->GetMetadata(), DXGI_FORMAT_R32G32B32A32_FLOAT,
					DirectX::TEX_FILTER_FORCE_NON_WIC, DirectX::TEX_THRESHOLD_DEFAULT, levels))))
			{
				return;
			}

			const std::span sources(levels.GetImages(), levels.GetImageCount());
			for (const auto& target : std::span(mips.GetImages(), mips.GetImageCount()))
			{
				const auto source = std::ranges::find_if(sources, [&](const DirectX::Image& level) { return level.width == target.width && level.height == target.height; });
				const auto* opacities = source != sources.end() ? reinterpret_cast<const float*>(source->pixels) : nullptr;
				auto* texels = reinterpret_cast<float*>(target.pixels);
				for (auto i = 0u; opacities && i < target.width * target.height; i++)
				{
					texels[i * 4 + 3] = std::min(opacities[i * 4 + channel] * scale, 1.0f);
				}
			}
		}

		std::atomic_bool has_undefined_texel = false;

		float saturate(const float value) // NaN is 0, as in a shader
		{
			if (std::isnan(value))
			{
				has_undefined_texel = true;
			}

			return value > 0.0f ? std::min(value, 1.0f) : 0.0f;
		}

		void report_undefined_texels(const std::string& name)
		{
			if (has_undefined_texel.exchange(false))
			{
				ZONETOOL_WARNING("Image \"%s\": some texels are not a number, they are black", name.data());
			}
		}

		std::uint8_t encode_unorm(const float value)
		{
			return static_cast<std::uint8_t>(saturate(value) * 255.0f + 0.5f);
		}

		float decode_srgb(const std::uint8_t value)
		{
			const auto encoded = value / 255.0f;
			return encoded <= 0.04045f ? encoded / 12.92f : std::pow((encoded + 0.055f) / 1.055f, 2.4f);
		}

		std::uint8_t encode_srgb(const float value)
		{
			static const auto table = []
			{
				std::vector<std::uint8_t> values(0x4001);
				for (auto i = 0u; i < values.size(); i++)
				{
					const auto linear = i / static_cast<float>(values.size() - 1);
					values[i] = encode_unorm(linear <= 0.0031308f ? linear * 12.92f : 1.055f * std::pow(linear, 1.0f / 2.4f) - 0.055f);
				}

				return values;
			}();
			return table[static_cast<std::size_t>(saturate(value) * (table.size() - 1) + 0.5f)];
		}

		const std::array<float, 256>& get_channel_values(const bool is_srgb)
		{
			static const auto tables = []
			{
				std::array<std::array<float, 256>, 2> values{};
				for (auto i = 0u; i < 256; i++)
				{
					values[0][i] = i / 255.0f;
					values[1][i] = decode_srgb(static_cast<std::uint8_t>(i));
				}

				return values;
			}();
			return tables[is_srgb];
		}

		void for_each_row(const std::size_t count, const std::function<void(std::size_t)>& callback)
		{
			const auto rows = std::views::iota(std::size_t{}, count);
			std::for_each(std::execution::par, rows.begin(), rows.end(), callback);
		}

		std::array<float, 4> sample_wrap(const DirectX::Image& surface, const float u, const float v)
		{
			const auto& values = get_channel_values(DirectX::IsSRGB(surface.format));
			const auto x = (u - std::floor(u)) * static_cast<float>(surface.width) - 0.5f + static_cast<float>(surface.width);
			const auto y = (v - std::floor(v)) * static_cast<float>(surface.height) - 0.5f + static_cast<float>(surface.height);
			const auto column = static_cast<std::size_t>(x);
			const auto row = static_cast<std::size_t>(y);
			std::array<float, 4> result{};
			for (auto corner = 0u; corner < 4; corner++)
			{
				const auto dx = corner & 1, dy = corner >> 1;
				const auto weight = (dx ? x - static_cast<float>(column) : 1.0f - (x - static_cast<float>(column))) * (dy ? y - static_cast<float>(row) : 1.0f - (y - static_cast<float>(row)));
				const auto* texel = surface.pixels + (row + dy) % surface.height * surface.rowPitch + (column + dx) % surface.width * 4;
				for (auto c = 0; c < 4; c++)
				{
					result[c] += weight * (c < 3 ? values[texel[c]] : static_cast<float>(texel[c]) / 255.0f);
				}
			}

			return result;
		}

		std::optional<DirectX::ScratchImage> generate_rgba8_mips(const DirectX::Image& surface) // 2x2 box filter in linear light
		{
			DirectX::ScratchImage mips;
			if (!std::has_single_bit(surface.width) || !std::has_single_bit(surface.height))
			{
				return SUCCEEDED(DirectX::GenerateMipMaps(surface, DirectX::TEX_FILTER_FORCE_NON_WIC, 0, mips)) ? std::optional(std::move(mips)) : std::nullopt;
			}

			if (FAILED(mips.Initialize2D(surface.format, surface.width, surface.height, 1, 0)))
			{
				return {};
			}

			const auto is_srgb = DirectX::IsSRGB(surface.format);
			const auto& values = get_channel_values(is_srgb);
			const auto& top = *mips.GetImage(0, 0, 0);
			for (auto y = 0u; y < surface.height; y++)
			{
				std::memcpy(top.pixels + y * top.rowPitch, surface.pixels + y * surface.rowPitch, surface.width * 4);
			}

			for (auto level = 1u; level < mips.GetMetadata().mipLevels; level++)
			{
				const auto& source = *mips.GetImage(level - 1, 0, 0);
				const auto& target = *mips.GetImage(level, 0, 0);
				for_each_row(target.height, [&](const std::size_t y)
				{
					const auto* first = source.pixels + std::min(y * 2, source.height - 1) * source.rowPitch;
					const auto* second = source.pixels + std::min(y * 2 + 1, source.height - 1) * source.rowPitch;
					auto* output = target.pixels + y * target.rowPitch;
					for (auto x = 0u; x < target.width; x++)
					{
						const auto left = std::min<std::size_t>(x * 2, source.width - 1) * 4;
						const auto right = std::min<std::size_t>(x * 2 + 1, source.width - 1) * 4;
						for (auto c = 0u; c < 3; c++)
						{
							const auto value = (values[first[left + c]] + values[first[right + c]] + values[second[left + c]] + values[second[right + c]]) * 0.25f;
							output[x * 4 + c] = is_srgb ? encode_srgb(value) : encode_unorm(value);
						}

						output[x * 4 + 3] = static_cast<std::uint8_t>((first[left + 3] + first[right + 3] + second[left + 3] + second[right + 3] + 2) / 4);
					}
				});
			}

			return mips;
		}

		using value_table = std::array<std::uint8_t, 256>;

		value_table make_table(const std::function<float(float)>& remap)
		{
			value_table table{};
			for (auto i = 0u; i < table.size(); i++)
			{
				table[i] = encode_unorm(remap(i / 255.0f));
			}

			return table;
		}

		std::string copy_levels(const DirectX::ScratchImage& image, const std::size_t first_level = 0, const std::size_t count = SIZE_MAX)
		{
			std::string pixels;
			const auto end = first_level + std::min(count, image.GetMetadata().mipLevels - first_level);
			for (auto level = first_level; level < end; level++)
			{
				const auto* surface = image.GetImage(level, 0, 0);
				pixels.append(reinterpret_cast<const char*>(surface->pixels), surface->slicePitch);
			}

			return pixels;
		}

		constexpr auto max_whole_size = 2048u; // largest side of a stock effect picture

		bool should_stream(const std::string& name, const DirectX::TexMetadata& metadata)
		{
			if (whole_images.contains(name) && std::max(metadata.width, metadata.height) <= max_whole_size)
			{
				return false;
			}

			const auto is_block_aligned = metadata.width % 32 == 0 && metadata.height % 32 == 0; // the smallest part starts at mip 3, a BC texture needs whole blocks
			return metadata.mipLevels > 4 && metadata.width * metadata.height >= 128 * 128 && is_block_aligned;
		}

		std::size_t get_fallback_level(const DirectX::ScratchImage& image, const bool whole)
		{
			const auto& metadata = image.GetMetadata();
			for (auto level = 0u; level < metadata.mipLevels; level++)
			{
				const auto* surface = image.GetImage(level, 0, 0);
				if (whole && std::max(surface->width, surface->height) <= max_whole_size)
				{
					return level;
				}

				if (std::min(surface->width, surface->height) <= 4 || surface->width % 8 != 0 || surface->height % 8 != 0) // no whole blocks below
				{
					return level;
				}
			}

			return metadata.mipLevels - 1;
		}

		std::size_t count_levels(const DirectX::TexMetadata& metadata) // stock BC7 counts no level below 4x4, the data has them
		{
			const auto is_bc7 = metadata.format == DXGI_FORMAT_BC7_UNORM || metadata.format == DXGI_FORMAT_BC7_UNORM_SRGB;
			auto levels = metadata.mipLevels;
			while (is_bc7 && levels > 1 && std::max(metadata.width, metadata.height) >> (levels - 1) < 4)
			{
				levels--;
			}

			return levels;
		}

		void add_streamed_parts(const std::string& name, const DirectX::ScratchImage& image, zonetool::t7::GfxImage* converted,
			utils::memory::allocator& allocator)
		{
			const auto& metadata = image.GetMetadata();
			const auto part_count = std::size(converted->streamedParts);
			const auto level_count = count_levels(metadata);
			for (auto part = 0u; part < part_count; part++)
			{
				const auto first_level = part_count - 1 - part;
				const auto* top = image.GetImage(first_level, 0, 0);
				const auto pixels = copy_levels(image, first_level);
				const auto streamed_levels = part ? 1 : metadata.mipLevels - first_level; // a larger part holds its top level only

				auto& info = converted->streamedParts[part];
				info.levelCountAndSize.levelCount = static_cast<std::uint32_t>(level_count - first_level);
				info.levelCountAndSize.pixelSize = static_cast<std::uint32_t>(pixels.size());
				info.width = static_cast<std::uint16_t>(top->width);
				info.height = static_cast<std::uint16_t>(top->height);
				info.xpakEntry.key = zonetool::t7::xpak::make_key(std::format("{}#{}", name, part));
				write_stream(info.xpakEntry.key, copy_levels(image, first_level, streamed_levels));
			}

			const auto fallback_level = get_fallback_level(image, whole_images.contains(name));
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

		if (DirectX::IsCompressed(metadata.format) && (metadata.width % 4 || metadata.height % 4)) // D3D11 refuses it
		{
			const auto format = metadata.format == DXGI_FORMAT_BC6H_UF16 || metadata.format == DXGI_FORMAT_BC6H_SF16 ? DXGI_FORMAT_R16G16B16A16_FLOAT
				: DirectX::IsSRGB(metadata.format) ? DXGI_FORMAT_R8G8B8A8_UNORM_SRGB : DXGI_FORMAT_R8G8B8A8_UNORM;
			DirectX::ScratchImage texels;
			if (FAILED(DirectX::Decompress(image->GetImages(), image->GetImageCount(), metadata, format, texels)))
			{
				ZONETOOL_WARNING("Image \"%s\" of %zux%zu cannot be decompressed", name.data(), metadata.width, metadata.height);
				return nullptr;
			}

			return convert(name, &texels, semantic, allocator);
		}

		const auto stream = should_stream(name, metadata);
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
		converted->levelCount = converted->levelCount1 = static_cast<std::uint8_t>(count_levels(metadata));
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
		const auto image = load_limited_image(asset);
		return image ? convert(xhash_name(asset->name), &*image, semantic, allocator) : nullptr;
	}

	static std::optional<std::string> write_baked(const std::string& name, const DirectX::ScratchImage& baked, const zonetool::t7::GfxImageSemantic semantic, bool& converted,
		const GfxImage* opacity = nullptr, const float opacity_scale = 1.0f)
	{
		report_undefined_texels(name);
		DirectX::ScratchImage light;
		if (opacity && FAILED(DirectX::Convert(*baked.GetImage(0, 0, 0), DXGI_FORMAT_R32G32B32A32_FLOAT, DirectX::TEX_FILTER_FORCE_NON_WIC, DirectX::TEX_THRESHOLD_DEFAULT, light)))
		{
			return {};
		}

		const auto mips = opacity ? generate_cutout_mips(*light.GetImage(0, 0, 0)) : generate_rgba8_mips(*baked.GetImage(0, 0, 0));
		if (mips && opacity)
		{
			copy_opacity_levels(*mips, opacity, 0, opacity_scale);
		}

		const auto format = DirectX::IsSRGB(baked.GetMetadata().format) ? DXGI_FORMAT_BC7_UNORM_SRGB : DXGI_FORMAT_BC7_UNORM;
		const auto compressed = mips ? image_compress::compress(*mips, format, DirectX::TEX_COMPRESS_DEFAULT) : std::nullopt;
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
		cache_asset(zonetool::t7::ASSET_TYPE_IMAGE, name, get_fingerprint(name, semantic));
		converted = true;
		return name;
	}

	std::optional<std::string> dump_with_alpha(const GfxImage* color, const GfxImage* alpha, const zonetool::t7::GfxImageSemantic semantic)
	{
		color = resolve(color);
		alpha = resolve(alpha);
		const auto name = std::format("{}_{}_levels", xhash_name(color->name), xhash_name(alpha->name).substr(5));
		if (const auto known = converted_images.find(name); known != converted_images.end())
		{
			return known->second ? std::optional(name) : std::nullopt;
		}

		auto& converted = converted_images[name];
		if (reuse_asset(zonetool::t7::ASSET_TYPE_IMAGE, name, get_fingerprint(name, semantic)))
		{
			converted = true;
			return name;
		}

		const auto color_image = load_limited_image(color);
		const auto alpha_image = load_limited_image(alpha);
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
			if (FAILED(DirectX::Resize(*alpha_texels.GetImage(0, 0, 0), color_surface.width, color_surface.height, DirectX::TEX_FILTER_LINEAR | DirectX::TEX_FILTER_FORCE_NON_WIC, resized_alpha)))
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

		const auto mips = generate_cutout_mips(*color_texels.GetImage(0, 0, 0));
		if (!mips)
		{
			return {};
		}

		copy_opacity_levels(*mips, alpha, 3, 1.0f);

		const auto compressed = image_compress::compress(*mips, DXGI_FORMAT_BC7_UNORM_SRGB, DirectX::TEX_COMPRESS_DEFAULT);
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
		cache_asset(zonetool::t7::ASSET_TYPE_IMAGE, name, get_fingerprint(name, semantic));
		converted = true;
		return name;
	}

	std::optional<std::string> dump_tinted(const GfxImage* color, const std::array<float, 3>& tint, const GfxImage* mask, const GfxImage* alpha, const zonetool::t7::GfxImageSemantic semantic,
		const float alpha_scale, const bool alpha_mask, const ground_blend* ground, const std::array<float, 2>& alpha_tiling)
	{
		color = resolve(color);
		mask = mask ? resolve(mask) : nullptr;
		alpha = alpha ? resolve(alpha) : nullptr;
		const auto key = std::format("{}{}{}{}{}{}", tint[0], tint[1], tint[2], mask ? xhash_name(mask->name) : std::string(), alpha ? xhash_name(alpha->name) + "levels" : std::string(), alpha_scale) + (alpha_mask ? "m" : "")
			+ (ground ? std::format("g{}{}{}{:08x}", ground->color[0], ground->color[1], ground->color[2],
				hash_name({reinterpret_cast<const char*>(ground->amounts.data()), ground->amounts.size() * sizeof(float)})) : std::string())
			+ (alpha_tiling != std::array{1.0f, 1.0f} ? std::format("x{}{}", alpha_tiling[0], alpha_tiling[1]) : std::string());
		const auto name = std::format("{}_t{:08x}", xhash_name(color->name), hash_name(key));
		if (const auto known = converted_images.find(name); known != converted_images.end())
		{
			return known->second ? std::optional(name) : std::nullopt;
		}

		auto& converted = converted_images[name];
		if (reuse_asset(zonetool::t7::ASSET_TYPE_IMAGE, name, get_fingerprint(name, semantic)))
		{
			converted = true;
			return name;
		}

		const auto* color_texels = decode_rgba8(color);
		if (!color_texels)
		{
			return {};
		}

		DirectX::ScratchImage resized_color;
		if (const auto* alpha_texels = alpha ? decode_rgba8(alpha) : nullptr)
		{
			const auto width = std::min<std::size_t>(static_cast<std::size_t>(static_cast<float>(alpha_texels->GetMetadata().width) * std::max(alpha_tiling[0], 1.0f)), 2048);
			const auto height = std::min<std::size_t>(static_cast<std::size_t>(static_cast<float>(alpha_texels->GetMetadata().height) * std::max(alpha_tiling[1], 1.0f)), 2048);
			if (width > color_texels->GetMetadata().width && height > color_texels->GetMetadata().height
				&& FAILED(DirectX::Resize(*color_texels->GetImage(0, 0, 0), width, height, DirectX::TEX_FILTER_LINEAR | DirectX::TEX_FILTER_FORCE_NON_WIC, resized_color)))
			{
				return {};
			}
		}

		const auto& color_surface = *(resized_color.GetImageCount() ? resized_color : *color_texels).GetImage(0, 0, 0);
		DirectX::ScratchImage resized_mask;
		DirectX::ScratchImage resized_alpha;
		const auto get_values = [&](const GfxImage* asset, DirectX::ScratchImage& resized) -> const std::uint8_t*
		{
			const auto* texels = decode_rgba8(asset);
			if (!texels)
			{
				return nullptr;
			}

			const auto& surface = *texels->GetImage(0, 0, 0);
			if (surface.width == color_surface.width && surface.height == color_surface.height)
			{
				return surface.pixels;
			}

			return SUCCEEDED(DirectX::Resize(surface, color_surface.width, color_surface.height, DirectX::TEX_FILTER_LINEAR | DirectX::TEX_FILTER_FORCE_NON_WIC, resized))
				? resized.GetPixels() : nullptr;
		};
		const auto* mask_values = mask ? get_values(mask, resized_mask) : nullptr;
		const auto* tiled_texels = alpha && alpha_tiling != std::array{1.0f, 1.0f} ? decode_rgba8(alpha) : nullptr;
		if (tiled_texels)
		{
			const auto& surface = *tiled_texels->GetImage(0, 0, 0);
			if (FAILED(resized_alpha.Initialize2D(DXGI_FORMAT_R8G8B8A8_UNORM, color_surface.width, color_surface.height, 1, 1)))
			{
				return {};
			}

			auto* tiled = resized_alpha.GetPixels();
			for_each_row(color_surface.height, [&](const std::size_t y)
			{
				for (auto x = 0u; x < color_surface.width; x++)
				{
					const auto u = (static_cast<float>(x) + 0.5f) / static_cast<float>(color_surface.width) * alpha_tiling[0];
					const auto v = (static_cast<float>(y) + 0.5f) / static_cast<float>(color_surface.height) * alpha_tiling[1];
					std::fill_n(tiled + (y * color_surface.width + x) * 4, 4, encode_unorm(sample_wrap(surface, u, v)[0]));
				}
			});
		}

		const auto* alpha_values = tiled_texels ? resized_alpha.GetPixels() : alpha ? get_values(alpha, resized_alpha) : nullptr;
		if ((mask && !mask_values) || (alpha && !alpha_values))
		{
			return {};
		}

		DirectX::ScratchImage tinted;
		if (FAILED(tinted.Initialize2D(color_surface.format, color_surface.width, color_surface.height, 1, 1)))
		{
			return {};
		}

		const auto is_srgb = DirectX::IsSRGB(color_surface.format);
		const auto* source = color_surface.pixels;
		auto* values = tinted.GetPixels();
		const auto& channel_values = get_channel_values(is_srgb);
		for_each_row(color_surface.height, [&](const std::size_t y)
		{
			for (auto i = y * color_surface.width; i < (y + 1) * color_surface.width; i++)
			{
				const auto amount = mask_values ? mask_values[i * 4] / 255.0f : alpha_mask ? source[i * 4 + 3] / 255.0f : 1.0f; // PS of techset 6d601388023d6321
				const auto picture = ground ? ground->amounts[y * ground->size / color_surface.height * ground->size + i % color_surface.width * ground->size / color_surface.width] : 1.0f;
				for (auto c = 0; c < 3; c++)
				{
					auto value = channel_values[source[i * 4 + c]] * (1.0f + amount * (tint[c] - 1.0f));
					value = ground ? std::lerp(ground->color[c], value, picture) : value; // PS of techset 392de9cf9eab0c22
					values[i * 4 + c] = is_srgb ? encode_srgb(value) : encode_unorm(value);
				}

				values[i * 4 + 3] = alpha_values ? encode_unorm(alpha_values[i * 4] / 255.0f * alpha_scale) : source[i * 4 + 3];
			}
		});

		report_undefined_texels(name);
		DirectX::ScratchImage light;
		if (alpha && FAILED(DirectX::Convert(*tinted.GetImage(0, 0, 0), DXGI_FORMAT_R32G32B32A32_FLOAT, DirectX::TEX_FILTER_FORCE_NON_WIC, DirectX::TEX_THRESHOLD_DEFAULT, light)))
		{
			return {};
		}

		const auto mips = alpha ? generate_cutout_mips(*light.GetImage(0, 0, 0)) : generate_rgba8_mips(*tinted.GetImage(0, 0, 0));
		if (!mips)
		{
			return {};
		}

		if (alpha && !tiled_texels)
		{
			copy_opacity_levels(*mips, alpha, 0, alpha_scale);
		}

		const auto compressed = image_compress::compress(*mips, DirectX::IsSRGB(color_surface.format) ? DXGI_FORMAT_BC7_UNORM_SRGB : DXGI_FORMAT_BC7_UNORM, DirectX::TEX_COMPRESS_DEFAULT);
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
		cache_asset(zonetool::t7::ASSET_TYPE_IMAGE, name, get_fingerprint(name, semantic));
		converted = true;
		return name;
	}

	std::optional<std::string> dump_detailed(const GfxImage* color, const std::array<float, 3>& tint, const GfxImage* mask, const GfxImage* alpha, const detail_color& detail,
		const zonetool::t7::GfxImageSemantic semantic, const float alpha_scale, const bool alpha_mask)
	{
		color = resolve(color);
		alpha = alpha ? resolve(alpha) : nullptr;
		mask = mask ? resolve(mask) : nullptr;
		const auto* map = detail.map ? resolve(detail.map) : nullptr;
		const auto key = std::format("{}{}{}{}{}{}{}{}", tint[0], tint[1], tint[2], mask ? xhash_name(mask->name) : std::string(),
			map ? xhash_name(map->name) : std::format("{}{}{}a", detail.color[0], detail.color[1], detail.color[2]), detail.scale[0], detail.scale[1], detail.softlight) + (detail.color_light ? "c" : "") + (detail.strength != 1.0f ? std::format("over{}", detail.strength) : std::string()) + (detail.lights_map ? "l" : "") + (alpha_mask ? "m" : "")
			+ (alpha ? std::format("{}levels{}", xhash_name(alpha->name), alpha_scale) : std::string());
		const auto name = std::format("{}_d{:08x}", xhash_name(color->name), hash_name(key));
		if (const auto known = converted_images.find(name); known != converted_images.end())
		{
			return known->second ? std::optional(name) : std::nullopt;
		}

		auto& converted = converted_images[name];
		if (reuse_asset(zonetool::t7::ASSET_TYPE_IMAGE, name, get_fingerprint(name, semantic)))
		{
			converted = true;
			return name;
		}

		const auto* color_texels = decode_rgba8(color);
		const auto* detail_texels = map ? decode_rgba8(map) : nullptr;
		const auto* mask_texels = mask ? decode_rgba8(mask) : nullptr;
		const auto* alpha_texels = alpha ? decode_rgba8(alpha) : nullptr;
		if (!color_texels || (map && !detail_texels) || (mask && !mask_texels) || (alpha && !alpha_texels))
		{
			return {};
		}

		const auto get_size = [](const std::size_t color_size, const std::size_t detail_size, const float scale)
		{
			const auto repeated = static_cast<std::size_t>(static_cast<float>(detail_size) * std::max(scale, 1.0f));
			return std::min<std::size_t>(std::bit_ceil(std::max(color_size, repeated)), 2048);
		};
		const auto& color_surface = *color_texels->GetImage(0, 0, 0);
		const auto* detail_surface = detail_texels ? detail_texels->GetImage(0, 0, 0) : nullptr;
		const auto width = get_size(color_surface.width, detail_surface ? detail_surface->width : 0, detail.scale[0]);
		const auto height = get_size(color_surface.height, detail_surface ? detail_surface->height : 0, detail.scale[1]);
		DirectX::ScratchImage baked;
		if (FAILED(baked.Initialize2D(DXGI_FORMAT_R8G8B8A8_UNORM_SRGB, width, height, 1, 1)))
		{
			return {};
		}

		auto* values = baked.GetPixels();
		for_each_row(height, [&](const std::size_t y)
		{
			for (auto x = 0u; x < width; x++)
			{
				const auto u = (static_cast<float>(x) + 0.5f) / static_cast<float>(width);
				const auto v = (static_cast<float>(y) + 0.5f) / static_cast<float>(height);
				const auto base = sample_wrap(color_surface, u, v);
				const auto layer = detail_surface ? sample_wrap(*detail_surface, u * detail.scale[0], v * detail.scale[1]) : std::array{detail.color[0], detail.color[1], detail.color[2], 1.0f};
				const auto amount = mask_texels ? sample_wrap(*mask_texels->GetImage(0, 0, 0), u, v)[0] : alpha_mask ? base[3] : 1.0f;
				const auto bright = (layer[0] + layer[1] + layer[2]) / 3.0f > 0.5f;
				auto* texel = values + (y * width + x) * 4;
				const auto get_tinted = [&](const int c) { return std::lerp(1.0f, base[c], detail.strength) * (1.0f + amount * (tint[c] - 1.0f)); };
				const auto is_light = get_tinted(0) + get_tinted(1) + get_tinted(2) > 1.5f;
				for (auto c = 0; c < 3; c++)
				{
					auto value = get_tinted(c);
					if (detail.color_light) // PS of techset 1d5cd87ad569dfff
					{
						const auto twice = 2.0f * base[c];
						const auto blended = base[0] + base[1] + base[2] > 1.5f ? std::sqrt(layer[c]) * std::max(twice - 1.0f, 0.0f) + 2.0f * layer[c] * (1.0f - base[c])
							: (layer[c] * (1.0f - twice) + twice) * layer[c];
						value = std::lerp(base[c], blended, base[3]) * tint[c];
					}
					else if (detail.lights_map) // PS of techset 539b26694659eaa8
					{
						const auto twice = 2.0f * value;
						value = is_light ? std::sqrt(layer[c]) * std::max(twice - 1.0f, 0.0f) + 2.0f * layer[c] * (1.0f - value) : (layer[c] * (1.0f - twice) + twice) * layer[c];
					}
					else if (!detail.softlight)
					{
						value *= layer[c];
					}
					else
					{
						value = std::clamp(value, 0.0f, 1.0f);
						const auto twice = 2.0f * layer[c];
						const auto blended = bright ? std::sqrt(value) * std::max(twice - 1.0f, 0.0f) + 2.0f * value * (1.0f - layer[c]) : (value * (1.0f - twice) + twice) * value; // t9_iw8 dump_layered_color
						value = std::lerp(value, blended, detail_surface ? 1.0f : base[3]);
					}

					texel[c] = encode_srgb(value);
				}

				texel[3] = encode_unorm(alpha_texels ? sample_wrap(*alpha_texels->GetImage(0, 0, 0), u, v)[0] * alpha_scale : base[3]);
			}
		});

		return write_baked(name, baked, semantic, converted, alpha, alpha_scale);
	}

	std::optional<std::string> dump_normal(const GfxImage* asset, const float roughening, const zonetool::t7::GfxImageSemantic semantic, const GfxImage* mask)
	{
		asset = resolve(asset);
		mask = mask ? resolve(mask) : nullptr;
		const auto name = std::format("{}_r{:02x}", xhash_name(asset->name), encode_unorm(roughening)) + (mask ? std::format("_m{:08x}", hash_name(xhash_name(mask->name))) : std::string());
		if (const auto known = converted_images.find(name); known != converted_images.end())
		{
			return known->second ? std::optional(name) : std::nullopt;
		}

		auto& converted = converted_images[name];
		if (reuse_asset(zonetool::t7::ASSET_TYPE_IMAGE, name, get_fingerprint(name, semantic)))
		{
			converted = true;
			return name;
		}

		const auto* texels = decode_rgba8(asset);
		if (!texels)
		{
			return {};
		}

		const auto& surface = *texels->GetImage(0, 0, 0);
		DirectX::ScratchImage baked;
		if (FAILED(baked.InitializeFromImage(surface)))
		{
			return {};
		}

		auto* values = baked.GetPixels();
		for (auto i = 2ull; i < surface.width * surface.height * 4; i += 4)
		{
			values[i] = encode_unorm(values[i] / 255.0f * roughening);
		}

		const auto* mask_texels = mask ? decode_rgba8(mask) : nullptr;
		for (auto i = std::size_t{}; mask_texels && i < surface.width * surface.height; i++) // PS of techset 51c3f034b2e9c493
		{
			const auto u = (static_cast<float>(i % surface.width) + 0.5f) / static_cast<float>(surface.width);
			const auto v = (static_cast<float>(i / surface.width) + 0.5f) / static_cast<float>(surface.height);
			const auto amount = sample_wrap(*mask_texels->GetImage(0, 0, 0), u, v)[0];
			auto* texel = values + i * 4;
			texel[0] = encode_unorm(std::lerp(0.502f, texel[0] / 255.0f, amount));
			texel[1] = encode_unorm(std::lerp(0.502f, texel[1] / 255.0f, amount));
			texel[2] = encode_unorm(texel[2] / 255.0f * std::sqrt(amount));
		}

		return write_baked(name, baked, semantic, converted);
	}

	std::optional<std::string> dump_reflection(const GfxImage* mask, const std::optional<std::array<float, 3>>& tint)
	{
		mask = resolve(mask);
		const auto name = std::format("{}_f{:08x}", xhash_name(mask->name), tint ? hash_name(std::format("{} {} {}", (*tint)[0], (*tint)[1], (*tint)[2])) : 0u);
		if (const auto known = converted_images.find(name); known != converted_images.end())
		{
			return known->second ? std::optional(name) : std::nullopt;
		}

		auto& converted = converted_images[name];
		const auto* texels = decode_rgba8(mask);
		if (!texels)
		{
			return {};
		}

		const auto& surface = *texels->GetImage(0, 0, 0);
		DirectX::ScratchImage baked;
		if (FAILED(baked.Initialize2D(DXGI_FORMAT_R8G8B8A8_UNORM_SRGB, surface.width, surface.height, 1, 1)))
		{
			return {};
		}

		auto* values = baked.GetPixels();
		for (auto i = std::size_t{}; i < surface.width * surface.height; i++)
		{
			const auto u = (static_cast<float>(i % surface.width) + 0.5f) / static_cast<float>(surface.width);
			const auto v = (static_cast<float>(i / surface.width) + 0.5f) / static_cast<float>(surface.height);
			const auto value = sample_wrap(surface, u, v);
			for (auto c = 0; c < 3; c++)
			{
				values[i * 4 + c] = encode_srgb(tint ? std::lerp(0.04f, (*tint)[c], value[0]) : value[c]);
			}

			values[i * 4 + 3] = encode_unorm(tint ? 1.0f - value[0] : 1.0f);
		}

		return write_baked(name, baked, zonetool::t7::IMG_SEMANTIC_DIFFUSE_MAP, converted);
	}

	std::optional<std::string> dump_wave_normal(const GfxImage* asset, const unsigned int repeat, const zonetool::t7::GfxImageSemantic semantic)
	{
		asset = resolve(asset);
		const auto name = std::format("{}_w{}", xhash_name(asset->name), repeat);
		if (const auto known = converted_images.find(name); known != converted_images.end())
		{
			return known->second ? std::optional(name) : std::nullopt;
		}

		auto& converted = converted_images[name];
		const auto* texels = decode_rgba8(asset);
		if (!texels)
		{
			return {};
		}

		const auto& surface = *texels->GetImage(0, 0, 0);
		const auto size = std::min<std::size_t>(std::bit_ceil(surface.width * repeat), 2048);
		DirectX::ScratchImage baked;
		if (FAILED(baked.Initialize2D(DXGI_FORMAT_R8G8B8A8_UNORM, size, size, 1, 1)))
		{
			return {};
		}

		auto* values = baked.GetPixels();
		for (auto i = std::size_t{}; i < size * size; i++)
		{
			const auto u = (static_cast<float>(i % size) + 0.5f) / static_cast<float>(size);
			const auto v = (static_cast<float>(i / size) + 0.5f) / static_cast<float>(size);
			const auto coarse = sample_wrap(surface, u, v);
			const auto fine = sample_wrap(surface, u * static_cast<float>(repeat), v * static_cast<float>(repeat));
			for (auto c = 0; c < 4; c++)
			{
				values[i * 4 + c] = encode_unorm((coarse[c] + fine[c]) * 0.5f);
			}
		}

		return write_baked(name, baked, semantic, converted);
	}

	std::optional<std::string> dump_turned(const GfxImage* asset, const unsigned int quarters, const zonetool::t7::GfxImageSemantic semantic)
	{
		asset = resolve(asset);
		const auto name = std::format("{}_q{}", xhash_name(asset->name), quarters);
		if (const auto known = converted_images.find(name); known != converted_images.end())
		{
			return known->second ? std::optional(name) : std::nullopt;
		}

		auto& converted = converted_images[name];
		const auto* texels = decode_rgba8(asset);
		if (!texels)
		{
			return {};
		}

		const auto& surface = *texels->GetImage(0, 0, 0);
		const auto width = quarters % 2 ? surface.height : surface.width;
		const auto height = quarters % 2 ? surface.width : surface.height;
		DirectX::ScratchImage baked;
		if (FAILED(baked.Initialize2D(DXGI_FORMAT_R8G8B8A8_UNORM, width, height, 1, 1)))
		{
			return {};
		}

		auto* values = baked.GetPixels();
		for (auto i = std::size_t{}; i < width * height; i++)
		{
			auto u = (static_cast<float>(i % width) + 0.5f) / static_cast<float>(width);
			auto v = (static_cast<float>(i / width) + 0.5f) / static_cast<float>(height);
			for (auto turn = 0u; turn < quarters; turn++)
			{
				u = std::exchange(v, 1.0f - u);
			}

			const auto texel = sample_wrap(surface, u, v);
			for (auto c = 0; c < 4; c++)
			{
				values[i * 4 + c] = encode_unorm(texel[c]);
			}
		}

		return write_baked(name, baked, semantic, converted);
	}

	std::optional<std::string> dump_inverted(const GfxImage* asset, const zonetool::t7::GfxImageSemantic semantic)
	{
		asset = resolve(asset);
		const auto name = xhash_name(asset->name) + "_inv";
		if (const auto known = converted_images.find(name); known != converted_images.end())
		{
			return known->second ? std::optional(name) : std::nullopt;
		}

		auto& converted = converted_images[name];
		if (reuse_asset(zonetool::t7::ASSET_TYPE_IMAGE, name, get_fingerprint(name, semantic)))
		{
			converted = true;
			return name;
		}

		const auto* texels = decode_rgba8(asset);
		if (!texels)
		{
			return {};
		}

		const auto& surface = *texels->GetImage(0, 0, 0);
		DirectX::ScratchImage baked;
		if (FAILED(baked.Initialize2D(surface.format, surface.width, surface.height, 1, 1)))
		{
			return {};
		}

		std::transform(surface.pixels, surface.pixels + surface.slicePitch, baked.GetPixels(), [](const std::uint8_t value) { return static_cast<std::uint8_t>(0xFF - value); });
		return write_baked(name, baked, semantic, converted);
	}

	std::optional<std::string> dump_frosted(const frosted_glass& glass, const zonetool::t7::GfxImageSemantic semantic) // PS of techsets 0d4ae9bf27858773, 2d94c3371559c1bc; BO3 cannot blur or colour what stands behind
	{
		const auto* thickness = resolve(glass.thickness);
		const auto* color = glass.color ? resolve(glass.color) : nullptr;
		const auto get_name = [](const GfxImage* asset) { return asset ? xhash_name(resolve(asset)->name) : std::string(); };
		const auto key = std::format("{}{}{}{}{}{}{}{}{}{}{}{}", get_name(color), get_name(glass.tint_mask), get_name(glass.alpha), glass.tint[0], glass.tint[1], glass.tint[2],
			glass.absorption[0], glass.absorption[1], glass.absorption[2], glass.transmittance, glass.alpha_scale, static_cast<unsigned int>(semantic));
		const auto name = std::format("{}_o{:08x}", xhash_name(thickness->name), hash_name(key));
		if (const auto known = converted_images.find(name); known != converted_images.end())
		{
			return known->second ? std::optional(name) : std::nullopt;
		}

		auto& converted = converted_images[name];
		if (reuse_asset(zonetool::t7::ASSET_TYPE_IMAGE, name, get_fingerprint(name, semantic)))
		{
			converted = true;
			return name;
		}

		const auto* thickness_texels = decode_rgba8(thickness);
		const auto* color_texels = color ? decode_rgba8(color) : nullptr;
		const auto* mask_texels = glass.tint_mask ? decode_rgba8(glass.tint_mask) : nullptr;
		const auto* alpha_texels = glass.alpha ? decode_rgba8(glass.alpha) : nullptr;
		if (!thickness_texels || (color && !color_texels) || (glass.tint_mask && !mask_texels) || (glass.alpha && !alpha_texels))
		{
			return {};
		}

		const auto& depths = *thickness_texels->GetImage(0, 0, 0);
		const auto& size = color_texels ? *color_texels->GetImage(0, 0, 0) : depths;
		const auto width = std::max(size.width, depths.width);
		const auto height = std::max(size.height, depths.height);
		DirectX::ScratchImage baked;
		if (FAILED(baked.Initialize2D(DXGI_FORMAT_R8G8B8A8_UNORM_SRGB, width, height, 1, 1)))
		{
			return {};
		}

		auto* values = baked.GetPixels();
		for_each_row(height, [&](const std::size_t y)
		{
			for (auto x = std::size_t{}; x < width; x++)
			{
				const auto u = (static_cast<float>(x) + 0.5f) / static_cast<float>(width);
				const auto v = (static_cast<float>(y) + 0.5f) / static_cast<float>(height);
				const auto texel = color_texels ? sample_wrap(size, u, v) : std::array{1.0f, 1.0f, 1.0f, 1.0f};
				const auto amount = mask_texels ? sample_wrap(*mask_texels->GetImage(0, 0, 0), u, v)[0] : 1.0f;
				const auto opacity = std::clamp((alpha_texels ? sample_wrap(*alpha_texels->GetImage(0, 0, 0), u, v)[0] : texel[3]) * glass.alpha_scale, 0.0f, 1.0f);
				const auto depth = sample_wrap(depths, u, v)[0];
				constexpr std::array weights{0.2126f, 0.7152f, 0.0722f};
				std::array<float, 3> albedo{};
				auto behind = 0.0f;
				for (auto c = 0u; c < 3u; c++)
				{
					albedo[c] = texel[c] * (1.0f + amount * (glass.tint[c] - 1.0f));
					const auto transmission = glass.transmittance * std::exp(-2.0f * glass.absorption[c] * depth);
					behind += weights[c] * albedo[c] * (1.0f - opacity) * (1.0f + opacity * (transmission - 1.0f));
				}

				const auto covered = std::clamp(1.0f - behind, 1.0f / 255.0f, 1.0f);
				auto* target = values + (y * width + x) * 4;
				for (auto c = 0u; c < 3u; c++)
				{
					target[c] = encode_srgb(std::min(albedo[c] * opacity / covered, 1.0f));
				}

				target[3] = encode_unorm(covered);
			}
		});

		return write_baked(name, baked, semantic, converted);
	}

	std::optional<std::string> dump_cut_thickness(const GfxImage* thickness, const GfxImage* opacity, const std::uint32_t channel, const zonetool::t7::GfxImageSemantic semantic) // depth PS of techset 2048e3fc89aaff8c
	{
		thickness = resolve(thickness);
		opacity = resolve(opacity);
		const auto name = std::format("{}_c{:08x}", xhash_name(thickness->name), hash_name(std::format("{}{}levels", xhash_name(opacity->name), channel)));
		if (const auto known = converted_images.find(name); known != converted_images.end())
		{
			return known->second ? std::optional(name) : std::nullopt;
		}

		auto& converted = converted_images[name];
		if (reuse_asset(zonetool::t7::ASSET_TYPE_IMAGE, name, get_fingerprint(name, semantic)))
		{
			converted = true;
			return name;
		}

		const auto thickness_levels = decode_levels(thickness);
		const auto opacity_levels = decode_levels(opacity);
		DirectX::ScratchImage baked;
		if (!thickness_levels || !opacity_levels)
		{
			return {};
		}

		const auto width = std::max(thickness_levels->GetMetadata().width, opacity_levels->GetMetadata().width);
		const auto height = std::max(thickness_levels->GetMetadata().height, opacity_levels->GetMetadata().height);
		if (FAILED(baked.Initialize2D(DXGI_FORMAT_R8G8B8A8_UNORM, width, height, 1, 0)))
		{
			return {};
		}

		const auto find_level = [](const DirectX::ScratchImage& levels, const std::size_t size) -> const DirectX::Image&
		{
			auto level = std::size_t{};
			while (level + 1 < levels.GetMetadata().mipLevels && levels.GetImage(level, 0, 0)->width > size)
			{
				level++;
			}

			return *levels.GetImage(level, 0, 0);
		};
		for (auto level = std::size_t{}; level < baked.GetMetadata().mipLevels; level++) // T9 cuts each level of its pictures
		{
			const auto& target = *baked.GetImage(level, 0, 0);
			const auto& source = find_level(*thickness_levels, target.width);
			const auto& mask = find_level(*opacity_levels, target.width);
			for_each_row(target.height, [&](const std::size_t y)
			{
				for (auto x = std::size_t{}; x < target.width; x++)
				{
					const auto u = (static_cast<float>(x) + 0.5f) / static_cast<float>(target.width);
					const auto v = (static_cast<float>(y) + 0.5f) / static_cast<float>(target.height);
					const auto depth = sample_wrap(source, u, v)[0];
					auto* texel = target.pixels + y * target.rowPitch + x * 4;
					std::fill_n(texel, 3, encode_unorm(depth * sample_wrap(mask, u, v)[channel] < 0.5f ? 0.0f : depth));
					texel[3] = 0xFF;
				}
			});
		}

		const auto compressed = image_compress::compress(baked, DXGI_FORMAT_BC4_UNORM, DirectX::TEX_COMPRESS_DEFAULT); // keeps the exact 0 and the values near the cut
		utils::memory::allocator allocator;
		auto* image = compressed ? convert(name, &*compressed, semantic, allocator) : nullptr;
		if (!image)
		{
			return {};
		}

		write_asset(zonetool::t7::ASSET_TYPE_IMAGE, image, name);
		cache_asset(zonetool::t7::ASSET_TYPE_IMAGE, name, get_fingerprint(name, semantic));
		converted = true;
		return name;
	}

	std::optional<std::string> dump_flare(const GfxImage* asset, const float desaturation, const std::array<float, 2>& pivot, const bool is_mask)
	{
		asset = resolve(asset);
		const auto name = std::format("{}_f{:08x}", xhash_name(asset->name), hash_name(std::format("{} {} {} {}", desaturation, pivot[0], pivot[1], is_mask)));
		if (const auto known = converted_images.find(name); known != converted_images.end())
		{
			return known->second ? std::optional(name) : std::nullopt;
		}

		auto& converted = converted_images[name];
		const auto semantic = zonetool::t7::IMG_SEMANTIC_EFFECT_MAP;
		if (reuse_asset(zonetool::t7::ASSET_TYPE_IMAGE, name, get_fingerprint(name, semantic)))
		{
			converted = true;
			return name;
		}

		const auto* texels = decode_rgba8(asset);
		if (!texels)
		{
			return {};
		}

		const auto& source = *texels->GetImage(0, 0, 0);
		const auto get_size = [](const std::size_t size, const float shift) { return (static_cast<std::size_t>(size * (1.0f + std::abs(shift)) + 0.5f) + 3) & ~std::size_t{3}; };
		DirectX::ScratchImage baked;
		if (FAILED(baked.Initialize2D(DXGI_FORMAT_R8G8B8A8_UNORM_SRGB, get_size(source.width, pivot[0]), get_size(source.height, pivot[1]), 1, 1)))
		{
			return {};
		}

		const auto& target = *baked.GetImage(0, 0, 0);
		std::memset(target.pixels, 0, target.slicePitch);
		const auto left = pivot[0] > 0.0f ? target.width - source.width : 0; // the rest of the wider quad is empty
		const auto top = pivot[1] < 0.0f ? target.height - source.height : 0;
		const auto& values = get_channel_values(DirectX::IsSRGB(source.format));
		for (auto y = 0u; y < source.height; y++)
		{
			for (auto x = 0u; x < source.width; x++)
			{
				const auto* texel = source.pixels + y * source.rowPitch + x * 4;
				std::array<float, 3> color{};
				for (auto c = 0; c < 3; c++)
				{
					color[c] = std::pow(values[texel[c]], 2.2f); // the T9 flare program linearizes the picture
				}

				const auto luminance = color[0] * 0.2126f + color[1] * 0.7152f + color[2] * 0.0722f;
				const auto mask = is_mask && luminance > 0.0f ? std::sqrt(texel[3] / 255.0f / luminance) : 1.0f; // T9 multiplies the opacity, T7 the luminance again
				auto* result = target.pixels + (y + top) * target.rowPitch + (x + left) * 4;
				for (auto c = 0; c < 3; c++)
				{
					result[c] = encode_srgb(std::pow(std::min(std::lerp(color[c], luminance, desaturation) * mask, 1.0f), 2.2f)); // the T7 one takes the root of the texel
				}

				result[3] = texel[3];
			}
		}

		return write_baked(name, baked, semantic, converted);
	}

	bool is_hdr(const GfxImage* asset)
	{
		const auto format = static_cast<DXGI_FORMAT>(resolve(asset)->format);
		return DirectX::FormatDataType(format) == DirectX::FORMAT_TYPE_FLOAT;
	}

	void keep_whole(const std::string& name) // a flash is gone before its picture is streamed in, no stock effect picture is streamed
	{
		whole_images.insert(name);
	}

	float get_peak(const GfxImage* asset)
	{
		asset = resolve(asset);
		const auto [entry, added] = peaks.try_emplace(xhash_name(asset->name), 1.0f);
		if (const auto texels = added ? decode_light(asset) : std::nullopt)
		{
			const auto* values = reinterpret_cast<const float*>(texels->GetPixels());
			for (auto i = 0ull; i < texels->GetPixelsSize() / sizeof(float); i++)
			{
				entry->second = i % 4 < 3 ? std::max(entry->second, values[i]) : entry->second;
			}
		}

		return entry->second;
	}

	std::optional<std::string> dump_packed_glow(const GfxImage* glow, const GfxImage* opacity, const float peak, const zonetool::t7::GfxImageSemantic semantic, const bool whole) // PS of techset 7ba89833f6fb0c97
	{
		glow = resolve(glow);
		opacity = resolve(opacity);
		const auto name = std::format("{}_e{:08x}", xhash_name(glow->name), hash_name(std::format("{}{}", xhash_name(opacity->name), peak)));
		if (whole)
		{
			keep_whole(name);
		}

		if (const auto known = converted_images.find(name); known != converted_images.end())
		{
			return known->second ? std::optional(name) : std::nullopt;
		}

		auto& converted = converted_images[name];
		if (reuse_asset(zonetool::t7::ASSET_TYPE_IMAGE, name, get_fingerprint(name, semantic)))
		{
			converted = true;
			return name;
		}

		const auto glow_texels = decode_light(glow);
		const auto* opacity_texels = decode_rgba8(opacity);
		if (!glow_texels || !opacity_texels)
		{
			return {};
		}

		const auto& glow_surface = *glow_texels->GetImage(0, 0, 0);
		const auto& opacity_surface = *opacity_texels->GetImage(0, 0, 0);
		DirectX::ScratchImage baked;
		if (FAILED(baked.Initialize2D(DXGI_FORMAT_R8G8B8A8_UNORM_SRGB, glow_surface.width, glow_surface.height, 1, 1)))
		{
			return {};
		}

		const auto* glows = reinterpret_cast<const float*>(glow_surface.pixels);
		auto* values = baked.GetPixels();
		for_each_row(glow_surface.height, [&](const std::size_t y)
		{
			for (auto x = 0u; x < glow_surface.width; x++)
			{
				const auto* source = glows + (y * glow_surface.width + x) * 4;
				auto* target = values + (y * glow_surface.width + x) * 4;
				const auto scale = 1.0f / std::max({peak, source[0], source[1], source[2]});
				for (auto c = 0; c < 3; c++)
				{
					target[c] = encode_srgb(source[c] * scale);
				}

				const auto u = (static_cast<float>(x) + 0.5f) / static_cast<float>(glow_surface.width);
				const auto v = (static_cast<float>(y) + 0.5f) / static_cast<float>(glow_surface.height);
				target[3] = encode_unorm(sample_wrap(opacity_surface, u, v)[0]);
			}
		});

		return write_baked(name, baked, semantic, converted);
	}

	std::optional<std::string> dump_ramp(const GfxImage* map, const GfxImage* albedo, const GfxImage* emissive, const std::array<float, 3>& color, const float alpha_scale,
		const float peak, const zonetool::t7::GfxImageSemantic semantic, const bool whole, const std::uint32_t rows) // TODO: light on a bright albedo ramp
	{
		map = resolve(map);
		albedo = resolve(albedo);
		emissive = resolve(emissive);
		const auto key = std::format("{}{}{}{}{}{}{}{}", xhash_name(albedo->name), xhash_name(emissive->name), color[0], color[1], color[2], alpha_scale, peak, rows > 1 ? "first row" : "");
		const auto name = std::format("{}_r{:08x}", xhash_name(map->name), hash_name(key));
		if (whole)
		{
			keep_whole(name);
		}

		if (const auto known = converted_images.find(name); known != converted_images.end())
		{
			return known->second ? std::optional(name) : std::nullopt;
		}

		auto& converted = converted_images[name];
		if (reuse_asset(zonetool::t7::ASSET_TYPE_IMAGE, name, get_fingerprint(name, semantic)))
		{
			converted = true;
			return name;
		}

		const auto* map_texels = decode_rgba8(map);
		const auto* albedo_texels = decode_rgba8(albedo);
		const auto emissive_texels = decode_light(emissive);
		if (!map_texels || !albedo_texels || !emissive_texels)
		{
			return {};
		}

		const auto get_row = [](const DirectX::Image& ramp, const float value)
		{
			const auto row = static_cast<std::size_t>((1.0f - std::clamp(value, 0.0f, 1.0f)) * ramp.height);
			return ramp.pixels + std::min(row, ramp.height - 1) * ramp.rowPitch;
		};
		const auto get_texel = [](const DirectX::Image& ramp, const auto* row, const float value)
		{
			return row + std::min(static_cast<std::size_t>(value * ramp.width), ramp.width - 1) * 4;
		};
		const auto& map_surface = *map_texels->GetImage(0, 0, 0);
		const auto& albedo_surface = *albedo_texels->GetImage(0, 0, 0);
		const auto& emissive_surface = *emissive_texels->GetImage(0, 0, 0);
		const auto* albedo_row = get_row(albedo_surface, color[0]);
		const auto* emissive_row = reinterpret_cast<const float*>(get_row(emissive_surface, color[1]));
		const auto erosion_start = std::max(0.5f - color[2], 0.0f);
		const auto erosion_end = 1.5f - color[2];

		const auto height = std::max<std::size_t>(map_surface.height / rows, 1);
		DirectX::ScratchImage baked;
		if (FAILED(baked.Initialize2D(DXGI_FORMAT_R8G8B8A8_UNORM_SRGB, map_surface.width, height, 1, 1)))
		{
			return {};
		}

		const auto& map_values = get_channel_values(DirectX::IsSRGB(map_surface.format));
		auto* values = baked.GetPixels();
		for_each_row(height, [&](const std::size_t y)
		{
			for (auto x = 0u; x < map_surface.width; x++)
			{
				const auto* source = map_surface.pixels + y * map_surface.rowPitch + x * 4;
				auto* target = values + (y * map_surface.width + x) * 4;
				const auto erosion = std::clamp((map_values[source[2]] - erosion_start) / (erosion_end - erosion_start), 0.0f, 1.0f);
				const auto opacity = std::clamp(erosion * erosion * (3.0f - 2.0f * erosion) * alpha_scale, 0.0f, 1.0f);
				const auto* glow = get_texel(emissive_surface, emissive_row, map_values[source[1]]);
				const auto scale = opacity / std::max({peak, glow[0], glow[1], glow[2]});
				for (auto c = 0; c < 3; c++)
				{
					target[c] = encode_srgb(glow[c] * scale);
				}

				target[3] = encode_unorm(get_texel(albedo_surface, albedo_row, map_values[source[0]])[3] / 255.0f * opacity);
			}
		});

		return write_baked(name, baked, semantic, converted);
	}

	bool write_picture(const DirectX::Image& picture, const std::filesystem::path& path)
	{
		std::filesystem::create_directories(path.parent_path());
		CoInitializeEx(nullptr, COINIT_MULTITHREADED); // no CoUninitialize, DirectXTex keeps its WIC factory
		return SUCCEEDED(DirectX::SaveToWICFile(picture, DirectX::WIC_FLAGS_FORCE_SRGB, DirectX::GetWICCodec(DirectX::WIC_CODEC_PNG), path.wstring().data()));
	}

	bool write_picture(const GfxImage* asset, const std::filesystem::path& path)
	{
		const auto* texels = asset ? decode_rgba8(asset) : nullptr;
		if (!texels)
		{
			return false;
		}

		DirectX::ScratchImage picture;
		if (FAILED(picture.InitializeFromImage(*texels->GetImage(0, 0, 0))))
		{
			return false;
		}

		for (auto i = 3ull; i < picture.GetPixelsSize(); i += 4)
		{
			picture.GetPixels()[i] = 255;
		}

		return write_picture(*picture.GetImage(0, 0, 0), path);
	}

	float roughness_to_gloss(const float roughness) // perceptual roughness = (2 / (2 + 2^gloss))^0.25
	{
		const auto power = std::pow(std::max(roughness, 0.0001f), 4.0f);
		return std::clamp(std::log2(std::max(2.0f / power - 2.0f, 1.0f)), 0.0f, 17.0f);
	}

	std::optional<std::array<float, 4>> read_color(const GfxImage* asset, const float u, const float v)
	{
		const auto* texels = decode_rgba8(resolve(asset));
		return texels ? std::optional(sample_wrap(*texels->GetImage(0, 0, 0), u, v)) : std::nullopt;
	}

	bool is_empty(const GfxImage* asset)
	{
		const auto* loaded = static_cast<const GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, xhash_name(asset->name)));
		return loaded && !loaded->width;
	}

	std::optional<float> get_average_value(const GfxImage* asset)
	{
		const auto* texels = decode_rgba8(resolve(asset));
		if (!texels)
		{
			return {};
		}

		const auto& surface = *texels->GetImage(0, 0, 0);
		const auto count = surface.width * surface.height;
		auto sum = 0.0;
		for (auto i = 0u; i < count; i++)
		{
			sum += surface.pixels[i * 4];
		}

		return static_cast<float>(sum / count / 255.0);
	}

	std::optional<std::array<float, 2>> get_average_flow(const GfxImage* asset) // T9: (1 - 2 x red, 2 x green - 1)
	{
		const auto* texels = decode_rgba8(resolve(asset));
		if (!texels)
		{
			return {};
		}

		const auto& surface = *texels->GetImage(0, 0, 0);
		const auto count = surface.width * surface.height;
		std::array<double, 2> sum{};
		for (auto i = 0ull; i < count; i++)
		{
			sum[0] += surface.pixels[i * 4];
			sum[1] += surface.pixels[i * 4 + 1];
		}

		const auto scale = 2.0 / (static_cast<double>(count) * 255.0);
		return std::array{static_cast<float>(1.0 - sum[0] * scale), static_cast<float>(sum[1] * scale - 1.0)};
	}

	float get_normal_variance(const GfxImage* asset) // mean of blue x blue / 3
	{
		static std::unordered_map<std::string, float> known;
		asset = resolve(asset);
		const auto [entry, added] = known.try_emplace(xhash_name(asset->name), 0.0f);
		const auto* texels = added ? decode_rgba8(asset) : nullptr;
		if (texels)
		{
			const auto& surface = *texels->GetImage(0, 0, 0);
			const auto count = surface.width * surface.height;
			auto sum = 0.0;
			for (auto i = 0ull; i < count; i++)
			{
				const auto blue = surface.pixels[i * 4 + 2] / 255.0;
				sum += blue * blue;
			}

			entry->second = static_cast<float>(sum / static_cast<double>(count) / 3.0);
		}

		return entry->second;
	}

	bool opacity_mask::is_opaque(const float u, const float v) const
	{
		const auto x = std::min(static_cast<std::size_t>((u - std::floor(u)) * static_cast<float>(this->width)), this->width - 1);
		const auto y = std::min(static_cast<std::size_t>((v - std::floor(v)) * static_cast<float>(this->height)), this->height - 1);
		return this->texels[y * this->width + x];
	}

	std::optional<opacity_mask> read_opacity(const GfxImage* asset, const std::size_t channel, const float scale)
	{
		const auto* texels = decode_rgba8(resolve(asset));
		if (!texels)
		{
			return {};
		}

		const auto& surface = *texels->GetImage(0, 0, 0);
		opacity_mask mask{surface.width, surface.height, std::vector<bool>(surface.width * surface.height)};
		for (auto i = 0u; i < mask.texels.size(); i++)
		{
			mask.texels[i] = surface.pixels[i * 4 + channel] / 255.0f * scale >= 0.5f; // alpha test of both games
		}

		return mask;
	}

	namespace
	{
		bool dump_mask(const std::string& name, const DirectX::Image& surface, const zonetool::t7::GfxImageSemantic semantic)
		{
			if (reuse_asset(zonetool::t7::ASSET_TYPE_IMAGE, name, get_fingerprint(name, semantic)))
			{
				return true;
			}

			const auto mips = generate_rgba8_mips(surface);
			const auto compressed = mips ? image_compress::compress(*mips, DXGI_FORMAT_BC4_UNORM, DirectX::TEX_COMPRESS_DEFAULT) : std::nullopt;
			utils::memory::allocator allocator;
			auto* image = compressed ? convert(name, &*compressed, semantic, allocator) : nullptr;
			if (!image)
			{
				return false;
			}

			write_asset(zonetool::t7::ASSET_TYPE_IMAGE, image, name);
			cache_asset(zonetool::t7::ASSET_TYPE_IMAGE, name, get_fingerprint(name, semantic));
			return true;
		}
	}

	std::optional<leaf_scatter> convert_leaf_scatter(const GfxImage* color, const std::array<float, 3>& tint, const GfxImage* mask, const GfxImage* alpha, const bool alpha_mask,
		const GfxImage* thickness)
	{
		thickness = thickness ? resolve(thickness) : nullptr;
		const auto key = std::format("{}{}{}{}{}{}{}", xhash_name(resolve(color)->name), tint[0], tint[1], tint[2], mask ? xhash_name(resolve(mask)->name) : std::string(),
			alpha ? xhash_name(resolve(alpha)->name) : std::string(), alpha_mask);
		const auto name = std::format("{}_s{:08x}", thickness ? xhash_name(thickness->name) : std::string(), hash_name(key));
		if (const auto known = leaf_scatters.find(name); known != leaf_scatters.end())
		{
			return known->second;
		}

		auto& converted = leaf_scatters[name];
		const auto* color_texels = decode_rgba8(resolve(color));
		const auto* mask_texels = mask ? decode_rgba8(resolve(mask)) : nullptr;
		const auto* alpha_texels = alpha ? decode_rgba8(resolve(alpha)) : nullptr;
		const auto* thickness_texels = thickness ? decode_rgba8(thickness) : nullptr;
		if (!color_texels || (mask && !mask_texels) || (alpha && !alpha_texels))
		{
			return {};
		}

		const auto& surface = *color_texels->GetImage(0, 0, 0);
		const auto read_value = [](const DirectX::ScratchImage& texels, const float x, const float y)
		{
			const auto& source = *texels.GetImage(0, 0, 0);
			return source.pixels[static_cast<std::size_t>(y * source.height) * source.rowPitch + static_cast<std::size_t>(x * source.width) * 4] / 255.0f;
		};

		const auto& channel_values = get_channel_values(DirectX::IsSRGB(surface.format));
		const auto read_albedo = [&](const float x, const float y)
		{
			const auto* texel = surface.pixels + static_cast<std::size_t>(y * surface.height) * surface.rowPitch + static_cast<std::size_t>(x * surface.width) * 4;
			const auto amount = mask_texels ? read_value(*mask_texels, x, y) : alpha_mask ? texel[3] / 255.0f : 1.0f;
			std::array<float, 3> albedo{};
			for (auto c = 0; c < 3; c++)
			{
				albedo[c] = std::max(channel_values[texel[c]] * (1.0f + amount * (tint[c] - 1.0f)), 0.0f);
			}

			return albedo;
		};

		const auto get_luminance = [](const std::array<float, 3>& value)
		{
			return value[0] * 0.2126f + value[1] * 0.7152f + value[2] * 0.0722f;
		};

		std::vector<std::array<float, 3>> leaves;
		for (std::size_t y = 0; y < surface.height; y++)
		{
			for (std::size_t x = 0; x < surface.width; x++)
			{
				const auto u = (static_cast<float>(x) + 0.5f) / static_cast<float>(surface.width);
				const auto v = (static_cast<float>(y) + 0.5f) / static_cast<float>(surface.height);
				if (!alpha_texels || read_value(*alpha_texels, u, v) >= 0.5f)
				{
					leaves.push_back(read_albedo(u, v));
				}
			}
		}

		if (leaves.empty())
		{
			return {};
		}

		auto darkest = 0.0f;
		if (thickness_texels)
		{
			const auto dark = leaves.begin() + static_cast<std::ptrdiff_t>(leaves.size() / 20);
			std::ranges::nth_element(leaves, dark, {}, get_luminance);
			darkest = std::max(get_luminance(*dark), 0.001f);
		}

		const auto get_weight = [&](const std::array<float, 3>& albedo) // sqrt(albedo) / albedo
		{
			return darkest > 0.0f ? std::sqrt(darkest / std::max(get_luminance(albedo), darkest)) : 1.0f;
		};

		std::array<double, 3> source{};
		std::array<double, 3> target{};
		for (const auto& albedo : leaves)
		{
			const auto weight = get_weight(albedo);
			for (auto c = 0; c < 3; c++)
			{
				source[c] += std::sqrt(albedo[c]);
				target[c] += albedo[c] * weight;
			}
		}

		leaf_scatter result{{1.0f, 1.0f, 1.0f}, {}};
		for (auto c = 0; c < 3; c++)
		{
			if (target[c] > 0.0)
			{
				result.scale[c] = static_cast<float>(source[c] / target[c]);
			}
		}

		if (thickness_texels)
		{
			const auto& thickness_surface = *thickness_texels->GetImage(0, 0, 0);
			const auto& thickness_values = get_channel_values(DirectX::IsSRGB(thickness_surface.format));
			const auto width = std::max(surface.width, thickness_surface.width);
			const auto height = std::max(surface.height, thickness_surface.height);
			DirectX::ScratchImage baked;
			if (FAILED(baked.Initialize2D(DXGI_FORMAT_R8G8B8A8_UNORM, width, height, 1, 1)))
			{
				return {};
			}

			const auto& output = *baked.GetImage(0, 0, 0);
			for (std::size_t y = 0; y < height; y++)
			{
				for (std::size_t x = 0; x < width; x++)
				{
					const auto u = (static_cast<float>(x) + 0.5f) / static_cast<float>(width);
					const auto v = (static_cast<float>(y) + 0.5f) / static_cast<float>(height);
					const auto depth = thickness_values[static_cast<std::size_t>(read_value(*thickness_texels, u, v) * 255.0f + 0.5f)];
					const auto value = encode_unorm(1.0f - (1.0f - depth) * get_weight(read_albedo(u, v)));
					auto* texel = output.pixels + y * output.rowPitch + x * 4;
					std::fill_n(texel, 3, value);
					texel[3] = 255;
				}
			}

			if (!dump_mask(name, output, zonetool::t7::IMG_SEMANTIC_UNKNOWN))
			{
				ZONETOOL_WARNING("image \"%s\": the leaf scatter map is not converted", name.data());
				return {};
			}

			result.thickness = name;
		}

		converted = result;
		return converted;
	}

	namespace
	{
		std::optional<std::string> dump_remapped(const std::string& name, const GfxImage* red, const value_table& red_table, const GfxImage* green, const value_table& green_table,
			const zonetool::t7::GfxImageSemantic semantic, const std::size_t green_source = 0, const std::size_t red_source = 0)
		{
			if (const auto known = converted_images.find(name); known != converted_images.end())
			{
				return known->second ? std::optional(name) : std::nullopt;
			}

			auto& converted = converted_images[name];
			if (reuse_asset(zonetool::t7::ASSET_TYPE_IMAGE, name, get_fingerprint(name, semantic)))
			{
				converted = true;
				return name;
			}

			const auto* red_texels = decode_rgba8(red);
			const auto* green_texels = green ? decode_rgba8(green) : nullptr;
			if (!red_texels || (green && !green_texels))
			{
				return {};
			}

			const auto& red_surface = *red_texels->GetImage(0, 0, 0);
			const auto width = std::max(red_surface.width, green ? green_texels->GetMetadata().width : 0);
			const auto height = std::max(red_surface.height, green ? green_texels->GetMetadata().height : 0);
			DirectX::ScratchImage remapped;
			if (FAILED(remapped.Initialize2D(DXGI_FORMAT_R8G8B8A8_UNORM, width, height, 1, 1)))
			{
				return {};
			}

			auto* values = remapped.GetPixels();
			std::memset(values, 0, remapped.GetPixelsSize());
			const auto write_channel = [&](const DirectX::Image& source, const value_table& table, const std::size_t channel, const std::size_t source_channel)
			{
				DirectX::ScratchImage resized;
				const auto* pixels = source.pixels;
				if (source.width != width || source.height != height)
				{
					if (FAILED(DirectX::Resize(source, width, height, DirectX::TEX_FILTER_LINEAR | DirectX::TEX_FILTER_FORCE_NON_WIC, resized)))
					{
						return false;
					}

					pixels = resized.GetPixels();
				}

				for (auto i = 0u; i < width * height; i++)
				{
					values[i * 4 + channel] = table[pixels[i * 4 + source_channel]];
					values[i * 4 + 3] = 255;
				}

				return true;
			};

			if (!write_channel(red_surface, red_table, 0, 0) || (green && !write_channel(*green_texels->GetImage(0, 0, 0), green_table, 1, green_source)))
			{
				return {};
			}

			const auto mips = generate_rgba8_mips(*remapped.GetImage(0, 0, 0));
			if (!mips)
			{
				return {};
			}

			const auto compressed = image_compress::compress(*mips, green ? DXGI_FORMAT_BC7_UNORM : DXGI_FORMAT_BC4_UNORM, DirectX::TEX_COMPRESS_DEFAULT);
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
			cache_asset(zonetool::t7::ASSET_TYPE_IMAGE, name, get_fingerprint(name, semantic));
			converted = true;
			return name;
		}
	}

	std::optional<std::string> dump_gloss(const GfxImage* roughness, const std::array<float, 2>& range)
	{
		roughness = resolve(roughness);
		const auto low = roughness_to_gloss(range[1]);
		const auto high = roughness_to_gloss(range[0]);
		const auto table = make_table([&](const float value)
		{
			const auto gloss = roughness_to_gloss(range[0] + value * (range[1] - range[0]));
			return high != low ? (gloss - low) / (high - low) : 0.0f;
		});

		const auto name = std::format("{}_g{:08x}", xhash_name(roughness->name), hash_name(std::format("{}{}{}", range[0], range[1], range[0] > range[1] ? "r" : "")));
		return dump_remapped(name, roughness, table, nullptr, {}, zonetool::t7::IMG_SEMANTIC_GLOSS_MAP);
	}

	std::optional<std::string> dump_alpha(const GfxImage* color)
	{
		color = resolve(color);
		const auto same = make_table([](const float value) { return value; });
		return dump_remapped(xhash_name(color->name) + "_alpha", color, same, nullptr, {}, zonetool::t7::IMG_SEMANTIC_REVEAL_MAP, 0, 3);
	}

	std::optional<std::string> dump_double_mix(const GfxImage* mix)
	{
		mix = resolve(mix);
		const auto same = make_table([](const float value) { return value; });
		return dump_remapped(xhash_name(mix->name) + "_mrg", mix, same, mix, same, zonetool::t7::IMG_SEMANTIC_MULTIPLE_MASK, 1);
	}

	std::optional<std::string> dump_mix(const GfxImage* mix, const mix_levels& levels, const GfxImage* mix1, const mix_levels& levels1)
	{
		mix = resolve(mix);
		mix1 = mix1 ? resolve(mix1) : nullptr;
		const auto get_table = [](const mix_levels& values)
		{
			return make_table([&](const float value)
			{
				const auto amount = values[1] > values[0] ? std::clamp((value - values[0]) / (values[1] - values[0]), 0.0f, 1.0f) : (value > values[0] ? 1.0f : 0.0f);
				return values[2] + amount * (values[3] - values[2]);
			});
		};

		if (!mix->width && !mix1)
		{
			const auto amount = static_cast<float>(get_table(levels)[0]) / 255.0f;
			return dump_flat_color({amount, amount, amount}, 1.0f);
		}

		const auto key = std::format("{}{}{}{}{}{}{}{}{}", levels[0], levels[1], levels[2], levels[3], levels1[0], levels1[1], levels1[2], levels1[3],
			mix1 ? xhash_name(mix1->name) : std::string());
		const auto name = std::format("{}_m{:08x}", xhash_name(mix->name), hash_name(key));
		return dump_remapped(name, mix, get_table(levels), mix1, get_table(levels1), mix1 ? zonetool::t7::IMG_SEMANTIC_MULTIPLE_MASK : zonetool::t7::IMG_SEMANTIC_REVEAL_MAP);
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

	std::string dump_texels(const std::string& name, const unsigned int width, const unsigned int height, const std::vector<std::uint8_t>& texels, const DXGI_FORMAT format,
		const zonetool::t7::GfxImageSemantic semantic)
	{
		if (const auto [known, added] = converted_images.emplace(name, true); !added)
		{
			return name;
		}

		const DirectX::Image surface{width, height, DXGI_FORMAT_R8G8B8A8_UNORM, width * 4, texels.size(), const_cast<std::uint8_t*>(texels.data())};
		auto image = generate_rgba8_mips(surface);
		if (image && format != DXGI_FORMAT_R8G8B8A8_UNORM)
		{
			image = image_compress::compress(*image, format, DirectX::TEX_COMPRESS_DEFAULT);
		}

		utils::memory::allocator allocator;
		auto* converted = image ? convert(name, &*image, semantic, allocator) : nullptr;
		if (!converted)
		{
			ZONETOOL_ERROR("Image \"%s\" cannot be made", name.data());
			return name;
		}

		write_asset(zonetool::t7::ASSET_TYPE_IMAGE, converted, name);
		return name;
	}

	std::string dump_layers(const std::string& name, const unsigned int size, const std::vector<std::vector<std::uint8_t>>& layers, const DXGI_FORMAT format)
	{
		if (const auto [known, added] = converted_images.emplace(name, true); !added)
		{
			return name;
		}

		std::vector<DirectX::ScratchImage> images;
		for (const auto& texels : layers)
		{
			const DirectX::Image surface{size, size, DXGI_FORMAT_R8G8B8A8_UNORM, size * 4, texels.size(), const_cast<std::uint8_t*>(texels.data())};
			auto image = generate_rgba8_mips(surface);
			image = image ? image_compress::compress(*image, format, DirectX::TEX_COMPRESS_DEFAULT) : std::nullopt;
			if (!image)
			{
				ZONETOOL_ERROR("Image \"%s\" cannot be made", name.data());
				return name;
			}

			images.push_back(std::move(*image));
		}

		const auto levels = images.front().GetMetadata().mipLevels;
		std::string pixels;
		for (auto level = 0u; level < levels; level++)
		{
			for (const auto& image : images)
			{
				const auto* surface = image.GetImage(level, 0, 0);
				pixels.append(reinterpret_cast<const char*>(surface->pixels), surface->slicePitch);
			}
		}

		utils::memory::allocator allocator;
		auto* image = allocator.allocate<zonetool::t7::GfxImage>();
		image->name = allocator.duplicate_string(name);
		image->hash = hash_name(name);
		image->semantic = zonetool::t7::IMG_SEMANTIC_NORMAL_MAP;
		image->mapType = zonetool::t7::MAPTYPE_2D_ARRAY;
		image->category = zonetool::t7::IMG_CATEGORY_LOAD_FROM_FILE;
		image->width = image->width1 = static_cast<std::uint16_t>(size);
		image->height = image->height1 = static_cast<std::uint16_t>(size);
		image->depth = static_cast<std::uint16_t>(images.size());
		image->levelCount = image->levelCount1 = static_cast<std::uint8_t>(levels);
		image->alignment = 16;
		image->format = static_cast<std::uint32_t>(format);
		image->totalSize = static_cast<std::uint32_t>(pixels.size());
		image->pixels = allocator.allocate_array<std::uint8_t>(pixels.size());
		std::memcpy(image->pixels, pixels.data(), pixels.size());
		write_asset(zonetool::t7::ASSET_TYPE_IMAGE, image, name);
		return name;
	}

	std::optional<std::array<float, 3>> sample_color(const GfxImage* asset, const std::size_t width, const std::size_t height, const float u, const float v)
	{
		const auto loaded = load_image(resolve(asset));
		if (!loaded || loaded->GetMetadata().width != width || loaded->GetMetadata().height != height)
		{
			return {};
		}

		const auto& surface = *loaded->GetImage(0, 0, 0);
		const auto format = DXGI_FORMAT_R32G32B32A32_FLOAT;
		DirectX::ScratchImage converted;
		if (surface.format != format && (DirectX::IsCompressed(surface.format) ? FAILED(DirectX::Decompress(surface, format, converted))
			: FAILED(DirectX::Convert(surface, format, DirectX::TEX_FILTER_FORCE_NON_WIC, DirectX::TEX_THRESHOLD_DEFAULT, converted))))
		{
			return {};
		}

		const auto& texels = surface.format == format ? surface : *converted.GetImage(0, 0, 0);
		const auto x = std::clamp(u, 0.0f, 1.0f) * static_cast<float>(width - 1);
		const auto y = std::clamp(v, 0.0f, 1.0f) * static_cast<float>(height - 1);
		const auto left = std::min(static_cast<std::size_t>(x), width - 2);
		const auto upper = std::min(static_cast<std::size_t>(y), height - 2);
		const auto right_share = x - static_cast<float>(left);
		const auto lower_share = y - static_cast<float>(upper);
		std::array<float, 3> color{};
		for (auto corner = 0u; corner < 4; corner++)
		{
			const auto weight = (corner & 1 ? right_share : 1.0f - right_share) * (corner & 2 ? lower_share : 1.0f - lower_share);
			const auto* texel = reinterpret_cast<const float*>(texels.pixels + (upper + (corner >> 1)) * texels.rowPitch) + (left + (corner & 1)) * 4;
			for (auto c = 0; c < 3; c++)
			{
				color[c] += texel[c] * weight;
			}
		}

		return color;
	}

	std::string dump_channels(const std::string& name, const unsigned int size, const std::array<const GfxImage*, 4>& sources)
	{
		std::vector<std::uint8_t> texels(static_cast<std::size_t>(size) * size * 4, 0xFF);
		for (auto channel = 0u; channel < sources.size(); channel++)
		{
			const auto image = sources[channel] ? load_image(sources[channel]) : std::nullopt;
			if (!image)
			{
				continue;
			}

			const auto& surface = *image->GetImage(0, 0, 0);
			const auto format = DXGI_FORMAT_R8_UNORM;
			DirectX::ScratchImage red, resized;
			if (surface.format != format && (DirectX::IsCompressed(surface.format) ? FAILED(DirectX::Decompress(surface, format, red))
				: FAILED(DirectX::Convert(surface, format, DirectX::TEX_FILTER_FORCE_NON_WIC, DirectX::TEX_THRESHOLD_DEFAULT, red))))
			{
				continue;
			}

			const auto& source = surface.format == format ? surface : *red.GetImage(0, 0, 0);
			if (FAILED(DirectX::Resize(source, size, size, DirectX::TEX_FILTER_FORCE_NON_WIC | DirectX::TEX_FILTER_WRAP, resized)))
			{
				continue;
			}

			const auto& picture = *resized.GetImage(0, 0, 0);
			for (auto i = 0u; i < size * size; i++)
			{
				texels[i * 4 + channel] = picture.pixels[i / size * picture.rowPitch + i % size];
			}
		}

		return dump_texels(name, size, size, texels, DXGI_FORMAT_BC7_UNORM, zonetool::t7::IMG_SEMANTIC_UNKNOWN);
	}

	std::string dump_flat_color(const std::array<float, 3>& color, const float alpha)
	{
		const auto size = 4u;
		const std::array<std::uint8_t, 4> texel{encode_srgb(color[0]), encode_srgb(color[1]), encode_srgb(color[2]), encode_unorm(alpha)};
		const auto name = std::format("flat_{:02x}{:02x}{:02x}{:02x}", texel[0], texel[1], texel[2], texel[3]);
		if (const auto [known, added] = converted_images.emplace(name, true); !added)
		{
			return name;
		}

		utils::memory::allocator allocator;
		auto* image = allocator.allocate<zonetool::t7::GfxImage>();
		image->name = allocator.duplicate_string(name);
		image->hash = hash_name(name);
		image->semantic = zonetool::t7::IMG_SEMANTIC_DIFFUSE_MAP;
		image->mapType = zonetool::t7::MAPTYPE_2D;
		image->category = zonetool::t7::IMG_CATEGORY_LOAD_FROM_FILE;
		image->width = image->width1 = size;
		image->height = image->height1 = size;
		image->depth = 1;
		image->levelCount = image->levelCount1 = 1;
		image->alignment = 16;
		image->format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
		image->totalSize = size * size * 4;
		image->pixels = allocator.allocate_array<zonetool::t7::byte>(image->totalSize);
		for (auto i = 0u; i < size * size; i++)
		{
			std::copy_n(texel.data(), texel.size(), image->pixels + i * texel.size());
		}

		write_asset(zonetool::t7::ASSET_TYPE_IMAGE, image, name);
		return name;
	}

	namespace
	{
		const auto cookie_size = 512u;
		const auto cookie_levels = 10u;

		std::vector<std::pair<std::string, DirectX::ScratchImage>> cookies;
		bool cookies_written;

		std::optional<DirectX::ScratchImage> load_cookie(const GfxImage* asset)
		{
			const auto image = load_image(asset);
			if (!image)
			{
				return {};
			}

			const auto& surface = *image->GetImage(0, 0, 0);
			const auto format = DXGI_FORMAT_R32G32B32A32_FLOAT;
			DirectX::ScratchImage texels;
			if (DirectX::IsCompressed(surface.format) ? FAILED(DirectX::Decompress(surface, format, texels))
				: FAILED(DirectX::Convert(surface, format, DirectX::TEX_FILTER_FORCE_NON_WIC, DirectX::TEX_THRESHOLD_DEFAULT, texels)))
			{
				return {};
			}

			if (surface.format == DXGI_FORMAT_BC4_UNORM || surface.format == DXGI_FORMAT_R8_UNORM || surface.format == DXGI_FORMAT_R16_UNORM || surface.format == DXGI_FORMAT_R16_FLOAT)
			{
				auto* values = reinterpret_cast<float*>(texels.GetPixels());
				for (auto i = 0u; i < texels.GetPixelsSize() / sizeof(float); i += 4)
				{
					values[i + 1] = values[i + 2] = values[i];
				}
			}

			const auto filter = DirectX::TEX_FILTER_FORCE_NON_WIC | DirectX::TEX_FILTER_WRAP;
			DirectX::ScratchImage resized;
			DirectX::ScratchImage levels;
			if (FAILED(DirectX::Resize(*texels.GetImage(0, 0, 0), cookie_size, cookie_size, filter, resized))
				|| FAILED(DirectX::GenerateMipMaps(*resized.GetImage(0, 0, 0), filter, cookie_levels, levels)))
			{
				return {};
			}

			return levels;
		}
	}

	unsigned int add_cookie(const std::string& name)
	{
		if (const auto known = std::ranges::find(cookies, name, &decltype(cookies)::value_type::first); known != cookies.end())
		{
			return static_cast<unsigned int>(known - cookies.begin()) + 1;
		}

		const auto* asset = cookies_written ? nullptr : static_cast<const GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, xhash_name(xhash(name))));
		auto levels = asset ? load_cookie(asset) : std::nullopt;
		if (!levels)
		{
			ZONETOOL_WARNING("Light cookie \"%s\" is not converted", name.data());
			return 0;
		}

		cookies.emplace_back(name, std::move(*levels));
		return static_cast<unsigned int>(cookies.size());
	}

	std::array<float, 3> get_cookie_average(const std::string& name)
	{
		const auto* asset = static_cast<const GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, xhash_name(xhash(name))));
		const auto levels = asset ? load_cookie(asset) : std::nullopt;
		if (!levels)
		{
			ZONETOOL_WARNING("Light cookie \"%s\" is not converted", name.data());
			return {1.0f, 1.0f, 1.0f};
		}

		const auto* average = reinterpret_cast<const float*>(levels->GetImage(cookie_levels - 1, 0, 0)->pixels);
		return {average[0], average[1], average[2]};
	}

	zonetool::t7::GfxImage* dump_cookie_array(utils::memory::allocator& allocator)
	{
		const std::string name = "*cookie_array"; // stock name, bound without a null check
		const auto layers = std::max<std::size_t>(cookies.size(), 1);
		auto* image = allocator.allocate<zonetool::t7::GfxImage>();
		image->name = allocator.duplicate_string(name);
		image->hash = hash_name(name);
		image->mapType = zonetool::t7::MAPTYPE_2D_ARRAY;
		image->category = zonetool::t7::IMG_CATEGORY_LIGHTMAP;
		image->width = image->width1 = cookie_size;
		image->height = image->height1 = cookie_size;
		image->depth = static_cast<std::uint16_t>(layers);
		image->levelCount = image->levelCount1 = cookie_levels;
		image->alignment = 16;
		image->format = DXGI_FORMAT_R8G8B8A8_UNORM;

		auto texels = 0u;
		for (auto level = 0u; level < cookie_levels; level++)
		{
			texels += (cookie_size >> level) * (cookie_size >> level);
		}

		image->totalSize = static_cast<std::uint32_t>(texels * layers * 4);
		image->pixels = allocator.allocate_array<zonetool::t7::byte>(image->totalSize);
		std::memset(image->pixels, 0xFF, image->totalSize);

		auto* pixels = image->pixels;
		for (auto level = 0u; level < cookie_levels; level++)
		{
			for (const auto& levels : cookies | std::views::values)
			{
				const auto& surface = *levels.GetImage(level, 0, 0);
				const auto* values = reinterpret_cast<const float*>(surface.pixels);
				for (auto i = 0u; i < surface.width * surface.height * 4; i++)
				{
					pixels[i] = i % 4 == 3 ? 0xFF : encode_unorm(values[i]);
				}

				pixels += surface.width * surface.height * 4;
			}
		}

		cookies_written = true;
		write_asset(zonetool::t7::ASSET_TYPE_IMAGE, image, name);
		ZONETOOL_INFO("Light cookies: %zu pictures", cookies.size());
		return image;
	}

	namespace
	{
		const auto lut_size = 32u;

		float encode_pq(const float value) // SMPTE ST 2084, 1 = 10000 nits
		{
			const auto power = std::pow(std::max(value, 0.0f), 0.1593017578125f);
			return std::pow((0.8359375f + 18.8515625f * power) / (1.0f + 18.6875f * power), 78.84375f);
		}

		float decode_pq(const float signal)
		{
			const auto power = std::pow(std::max(signal, 0.0f), 1.0f / 78.84375f);
			return std::pow(std::max(power - 0.8359375f, 0.0f) / (18.8515625f - 18.6875f * power), 1.0f / 0.1593017578125f);
		}

		float get_tone_signal(const float exposed) // BO3 bloom_apply_lut, the LUT coordinate of an exposed channel
		{
			const auto t = std::clamp(std::log2(exposed + 0.00873f) * 0.072703f + 0.598206f, 0.0f, 1.0f);
			const auto curve = ((((7.712947f * t - 19.311527f) * t + 14.275167f) * t - 2.490045f) * t + 0.878083f) * t - 0.06691f;
			return std::clamp(curve, 0.0f, 1.0f);
		}

		float get_exposed_value(const float signal)
		{
			auto low = 0.0f;
			auto high = 64.0f;
			for (auto i = 0; i < 48; i++)
			{
				const auto middle = (low + high) * 0.5f;
				(get_tone_signal(middle) < signal ? low : high) = middle;
			}

			return high;
		}

		rgb sample_grade(const DirectX::Image& picture, const unsigned int table, const rgb& coordinate)
		{
			unsigned int base[3]{};
			float fraction[3]{};
			for (auto c = 0; c < 3; c++)
			{
				const auto position = std::clamp(coordinate[c], 0.0f, 1.0f) * (lut_size - 1);
				base[c] = std::min(static_cast<unsigned int>(position), lut_size - 2);
				fraction[c] = position - base[c];
			}

			rgb result{};
			for (auto corner = 0u; corner < 8; corner++)
			{
				const auto red = base[0] + (corner & 1);
				const auto green = base[1] + ((corner >> 1) & 1);
				const auto blue = base[2] + (corner >> 2);
				const auto weight = (corner & 1 ? fraction[0] : 1.0f - fraction[0]) * (corner & 2 ? fraction[1] : 1.0f - fraction[1])
					* (corner & 4 ? fraction[2] : 1.0f - fraction[2]);
				const auto texel = reinterpret_cast<const std::uint32_t*>(picture.pixels + (table * lut_size + green) * picture.rowPitch)[blue * lut_size + red];
				for (auto c = 0; c < 3; c++)
				{
					result[c] += weight * static_cast<float>((texel >> (c * 10)) & 0x3FF) / 1023.0f;
				}
			}

			return result;
		}

		using trim_rows = float[253][4];

		float dot_row(const float (&row)[4], const rgb& value)
		{
			return row[0] * value[0] + row[1] * value[1] + row[2] * value[2];
		}

		std::array<std::vector<rgb>, 2> make_trim_curves(const trim_rows& rows) // core_bootstrap 0576: clamped ramps in ICtCp
		{
			std::array<std::vector<rgb>, 2> curves;
			for (auto curve = 0u; curve < curves.size(); curve++)
			{
				const auto base = curve * 58 + 1;
				for (auto i = 0; i < 256; i++)
				{
					const auto t = i / 256.0f;
					rgb color{rows[base][0], rows[base][1], rows[base][2]};
					auto weight = rows[base][3];
					for (auto k = 1u; k <= 28; k++)
					{
						const auto& ramp = rows[base + 2 * k - 1];
						const auto& scale = rows[base + 2 * k];
						const auto amount = std::clamp(ramp[0] * t + ramp[1], 0.0f, 1.0f);
						for (auto c = 0; c < 3; c++)
						{
							color[c] += scale[c] * amount;
						}

						weight += scale[3] * std::clamp(ramp[2] * t + ramp[3], 0.0f, 1.0f);
					}

					const rgb lms{
						decode_pq(color[0] + 0.008609037f * color[1] + 0.111029625f * color[2]) * 100.0f,
						decode_pq(color[0] - 0.008609037f * color[1] - 0.111029625f * color[2]) * 100.0f,
						decode_pq(color[0] + 0.56003135f * color[1] - 0.32062718f * color[2]) * 100.0f};
					const rgb light{
						3.4366066f * lms[0] - 2.506452f * lms[1] + 0.06984542f * lms[2],
						-0.79132956f * lms[0] + 1.9836005f * lms[1] - 0.19227089f * lms[2],
						-0.0259499f * lms[0] - 0.098913714f * lms[1] + 1.1248636f * lms[2]};
					curves[curve].push_back({(light[0] - 1.0f) * weight + 1.0f, (light[1] - 1.0f) * weight + 1.0f, (light[2] - 1.0f) * weight + 1.0f});
				}
			}

			return curves;
		}

		rgb sample_trim_curve(const std::vector<rgb>& curve, const float coordinate)
		{
			const auto position = std::clamp(coordinate * 256.0f - 0.5f, 0.0f, 255.0f);
			const auto first = std::min(static_cast<std::size_t>(position), curve.size() - 2);
			const auto fraction = position - first;
			rgb result{};
			for (auto c = 0; c < 3; c++)
			{
				result[c] = curve[first][c] + (curve[first + 1][c] - curve[first][c]) * fraction;
			}

			return result;
		}

		rgb get_trim_light(const trim_rows& rows, const std::array<std::vector<rgb>, 2>& curves, const rgb& coordinate) // core_bootstrap 0575
		{
			rgb light{};
			for (auto c = 0; c < 3; c++)
			{
				light[c] = decode_pq(std::clamp(std::pow(std::max(coordinate[c] * rows[232][c] + rows[233][c], 0.0f), rows[234][c]), 0.0f, 1.0f));
			}

			rgb mixed{};
			for (auto c = 0; c < 3; c++)
			{
				mixed[c] = std::clamp(rows[235 + c][3] + dot_row(rows[235 + c], light), 0.0f, 1.0f);
			}

			const auto luminance = mixed[0] * rows[232][3] + mixed[1] * rows[233][3] + mixed[2] * rows[234][3];
			const auto curve_position = encode_pq(luminance) * 255.0f / 256.0f + 0.5f / 256.0f;
			const auto color_gain = sample_trim_curve(curves[0], curve_position);
			const auto grey_gain = sample_trim_curve(curves[1], curve_position);
			rgb output{};
			for (auto c = 0; c < 3; c++)
			{
				const auto color = (rows[238][0] * (color_gain[c] * mixed[c] - mixed[c]) + mixed[c]) * rows[238][1];
				const auto grey = (rows[238][2] * (grey_gain[c] * luminance - luminance) + luminance) * rows[238][3];
				output[c] = (color + grey) * 100.0f;
			}

			rgb result{};
			for (auto c = 0; c < 3; c++)
			{
				result[c] = std::clamp(rows[239 + c][3] + dot_row(rows[239 + c], output), 0.0f, 1.0f);
			}

			return result;
		}

		bool is_identity(const GfxWorldColorRecord& record) // the affine rows of core_bootstrap 0583
		{
			for (const auto row : {3, 6, 9, 12, 18, 24, 27, 30, 33, 39})
			{
				for (auto i = 0; i < 9; i++)
				{
					if (std::abs(record.rows[row + i / 3][i % 3] - (i % 4 == 0 ? 1.0f : 0.0f)) > 1e-4f)
					{
						return false;
					}
				}
			}

			return true;
		}

		float get_screen_signal(const float light)
		{
			const auto value = std::clamp(light, 0.0f, 1.0f);
			return value <= 0.0031308f ? value * 12.92f : 1.055f * std::pow(value, 1.0f / 2.4f) - 0.055f;
		}

		float get_lut_signal(const float signal) // create_lut2dv decodes BT.709, the screen encodes sRGB
		{
			const auto light = signal <= 0.04045f ? signal / 12.92f : std::pow((signal + 0.055f) / 1.055f, 2.4f);
			return light < 0.018f ? light * 4.5f : 1.099f * std::pow(light, 0.45f) - 0.099f;
		}

		std::vector<rgb> make_display_table(const DirectX::Image* picture, const display_settings& settings) // the graded PQ light at PQ(exposed light / 100)
		{
			const auto grade_weight = settings.color ? settings.color->rows[42][3] : 1.0f;
			std::vector<rgb> table;
			for (auto i = 0u; i < lut_size * lut_size * lut_size; i++)
			{
				const rgb coordinate{(i % lut_size) / 31.0f, (i / lut_size % lut_size) / 31.0f, (i / (lut_size * lut_size)) / 31.0f};
				auto& entry = table.emplace_back(rgb{});
				const auto graded = picture ? sample_grade(*picture, settings.grade_table, coordinate) : coordinate;
				for (auto c = 0; c < 3; c++)
				{
					entry[c] = encode_pq(decode_pq(graded[c]) * grade_weight);
				}
			}

			return table;
		}

		float ease_highlight(const float light) // PS 0f7911ad5f38918f
		{
			const auto knee = 87.5f;
			return light <= knee ? light : knee + (100.0f - knee) * (1.0f - std::exp2((knee - light) * 0.115415595f));
		}

		rgb sample_table(const std::vector<rgb>& table, const rgb& coordinate)
		{
			std::size_t base[3]{};
			float fraction[3]{};
			for (auto c = 0; c < 3; c++)
			{
				const auto position = std::clamp(coordinate[c], 0.0f, 1.0f) * (lut_size - 1);
				base[c] = std::min(static_cast<std::size_t>(position), std::size_t{lut_size - 2});
				fraction[c] = position - base[c];
			}

			rgb result{};
			for (auto corner = 0u; corner < 8; corner++)
			{
				auto weight = 1.0f;
				auto index = std::size_t{};
				for (auto c = 0u, stride = 1u; c < 3; c++, stride *= lut_size)
				{
					const auto upper = (corner >> c) & 1;
					weight *= upper ? fraction[c] : 1.0f - fraction[c];
					index += (base[c] + upper) * stride;
				}

				for (auto c = 0; c < 3; c++)
				{
					result[c] += table[index][c] * weight;
				}
			}

			return result;
		}

		std::vector<rgb> make_output_table(const GfxImage* output, const std::uint16_t record) // the last pass of T9 (0x7FF6E3F17BF0)
		{
			std::vector<rgb> table;
			const auto picture = output ? load_image(resolve(output)) : std::nullopt;
			const auto metadata = picture ? picture->GetMetadata() : DirectX::TexMetadata{};
			const auto is_volume = metadata.width == lut_size && metadata.height == lut_size && metadata.depth == lut_size;
			const auto is_page = metadata.width == lut_size * lut_size && metadata.height >= (record + 1u) * lut_size && metadata.depth == 1; // 0x7FF6E3F17DB0
			if (metadata.format != DXGI_FORMAT_R10G10B10A2_UNORM || (!is_volume && !is_page))
			{
				ZONETOOL_WARNING("no T9 output table, the picture gets plain sRGB");
				return table;
			}

			for (auto z = 0u; z < lut_size; z++)
			{
				const auto* slice = picture->GetImage(0, 0, is_volume ? z : 0);
				const auto* first = is_volume ? slice->pixels : slice->pixels + record * lut_size * slice->rowPitch + z * lut_size * sizeof(std::uint32_t);
				for (auto i = 0u; i < lut_size * lut_size; i++)
				{
					std::uint32_t texel{};
					std::memcpy(&texel, first + i / lut_size * slice->rowPitch + i % lut_size * sizeof(texel), sizeof(texel));
					table.push_back({(texel & 1023) / 1023.0f, (texel >> 10 & 1023) / 1023.0f, (texel >> 20 & 1023) / 1023.0f});
				}
			}

			return table;
		}

		rgb show_light(const std::vector<rgb>& table, const std::vector<rgb>& output, const rgb& light)
		{
			rgb coordinate{};
			std::ranges::transform(light, coordinate.begin(), [](const float value) { return encode_pq(ease_highlight(value) / 100.0f); });
			auto graded = sample_table(table, coordinate);
			if (!output.empty())
			{
				return sample_table(output, graded);
			}

			std::ranges::transform(graded, graded.begin(), [](const float value) { return decode_pq(value) * 100.0f; });
			graded = scene_to_target(graded);
			std::ranges::transform(graded, graded.begin(), get_screen_signal);
			return graded;
		}
	}

	namespace
	{
		rgb get_bloom_light(const display_settings& settings, const std::array<std::vector<rgb>, 2>& curves, const float light) // the light that T9 adds for a blurred grey light
		{
			auto coordinate = target_to_scene({light, light, light});
			std::ranges::transform(coordinate, coordinate.begin(), [](const float value) { return encode_pq(value / 100.0f); });
			auto added = get_trim_light(settings.trim->rows, curves, coordinate);
			for (auto c = 0; c < 3; c++)
			{
				added[c] *= settings.trim->rows[252][0] / settings.white_balance[c]; // the BO3 LUT holds the white balance
			}

			return scene_to_target(added);
		}

		rgb get_bloom_amount(const rgb& added, const float surface) // the BO3 screen amount that adds the source bloom to the surface
		{
			const auto before = get_tone_signal(surface / get_exposure_ratio());
			rgb result{};
			for (auto c = 0; c < 3; c++)
			{
				const auto after = get_tone_signal((surface + std::max(added[c], 0.0f)) / get_exposure_ratio());
				const auto amount = (after - before) / (1.0f - before);
				result[c] = amount < 0.081f ? amount / 4.5f : std::pow((amount + 0.099f) / 1.099f, 1.0f / 0.45f);
			}

			return result;
		}

		void set_bloom_levels(zonetool::t7::GfxVBLOOMGPU& bloom, const float input_scale, const float exponent)
		{
			const std::array<float, 5> weights{0.061f, 0.099f, 0.160f, 0.259f, 0.420f};
			const std::array<float*, 5> color_rows{bloom.vRGB1, bloom.vRGB2, bloom.vRGB3, bloom.vRGB4, bloom.vRGB5};
			const std::array<float*, 5> radius_rows{bloom.vLIB, bloom.vLIW, bloom.vLIG, bloom.vLOB, bloom.vLOW};
			for (auto i = 0u; i < weights.size(); i++)
			{
				const auto sigma = std::exp2(i + 1.0f) * std::pow(std::numbers::phi_v<float>, static_cast<float>(i));
				std::fill_n(color_rows[i], 3, weights[i]);
				radius_rows[i][3] = sigma * std::numbers::sqrt3_v<float>; // BO3 blurs with a box
			}

			bloom.vRGB1[3] = get_exposure_ratio() * input_scale;
			bloom.vLUM1[3] = 0.2126f;
			bloom.vRGB2[3] = 0.7152f;
			bloom.vLUM2[3] = 0.0722f;
			bloom.vRGB3[3] = exponent;
			bloom.vLUM3[3] = exponent;
			std::fill_n(bloom.vLIW, 3, 1.0f);
			bloom.vMXR[0] = bloom.vMXG[1] = bloom.vMXB[2] = 1.0f;
		}

		void set_bright_bloom(zonetool::t7::GfxVBLOOMGPU& bloom, const std::function<rgb(float)>& get_added)
		{
			const auto threshold = 1.5f; // 101020cc
			const auto exponent = 2.5f;
			const auto knee = 10.0f;
			const auto bright = 5.0f;
			const auto surface = 0.5f;
			set_bloom_levels(bloom, 0.18f / knee, exponent);

			const auto slope = 0.18f * std::pow(bright / knee, exponent) / (bright - threshold);
			const auto get_input = [slope](const float light) { return std::sqrt(slope * light / (1.0f + slope * light)); };
			for (auto c = 0; c < 3; c++)
			{
				auto start = 0.0f;
				for (auto step = 8.0f; step > 0.0001f; step *= 0.5f)
				{
					start += get_added(start + step)[c] <= 0.0001f ? step : 0.0f;
				}

				const auto low_light = std::max(0.5f, start * 1.5f);
				const auto high_light = low_light * 6.0f;
				const auto low = get_bloom_amount(get_added(low_light), surface)[c];
				const auto high = get_bloom_amount(get_added(high_light), surface)[c];
				bloom.vLIG[c] = 1.0f;
				if (low <= 0.0f || high <= low)
				{
					continue;
				}

				const auto black = get_input(start);
				const auto low_input = (get_input(low_light) - black) / (1.0f - black);
				const auto high_input = (get_input(high_light) - black) / (1.0f - black);
				const auto power = 0.5f * std::log(low / high) / std::log(low_input / high_input); // BO3 squares the output
				bloom.vLIB[c] = black;
				bloom.vLIG[c] = power;
				bloom.vLOW[c] = std::sqrt(high) / std::pow(high_input, power);
			}

			ZONETOOL_INFO("bloom: black %g %g %g, power %g %g %g, top %g %g %g", bloom.vLIB[0], bloom.vLIB[1], bloom.vLIB[2],
				bloom.vLIG[0], bloom.vLIG[1], bloom.vLIG[2], bloom.vLOW[0], bloom.vLOW[1], bloom.vLOW[2]);
			for (const auto light : {0.2f, 1.0f, 3.0f, 10.0f})
			{
				const auto added = get_added(light);
				ZONETOOL_INFO("bloom: blurred light %g over %g adds %g %g %g", light, threshold, added[0], added[1], added[2]);
			}
		}

		void set_bloom(zonetool::t7::GfxVBLOOMGPU& bloom, const std::array<float, 3>& lights, const std::array<float, 3>& surfaces, const std::function<rgb(float)>& get_added)
		{
			const auto get_knee = [](const float light, const float input_scale) { return light * input_scale / (1.0f + light * input_scale); };
			const auto low = get_bloom_amount(get_added(lights[0]), surfaces[0]);
			const auto high = get_bloom_amount(get_added(lights[1]), surfaces[1]);
			const auto highest = get_bloom_amount(get_added(lights[2]), surfaces[2]);
			const auto is_rising = [&](const int c) { return low[c] > 0.0f && high[c] > low[c] && highest[c] > high[c]; };
			const auto steepness = is_rising(1) ? std::log(low[1] / highest[1]) / std::log(high[1] / highest[1]) : 1.0f;
			auto input_scale = 0.00001f;
			for (auto step = 1000.0f; step > 0.00001f; step *= 0.5f)
			{
				const auto scale = input_scale + step;
				input_scale = std::log(get_knee(lights[0], scale)) < steepness * std::log(get_knee(lights[1], scale)) ? input_scale : scale;
			}

			set_bloom_levels(bloom, input_scale, 1.0f);
			for (auto c = 0; c < 3; c++)
			{
				bloom.vLIG[c] = is_rising(c) ? std::log(high[c] / highest[c]) / std::log(get_knee(lights[1], input_scale)) : 1.0f;
				bloom.vLOW[c] = is_rising(c) ? std::sqrt(highest[c]) : 0.0f;
			}

			for (const auto light : {0.2f, 1.0f, 3.0f, 10.0f})
			{
				const auto added = get_added(light);
				ZONETOOL_INFO("bloom: scale %g, blurred light %g adds %g %g %g", input_scale, light, added[0], added[1], added[2]);
			}
		}
	}

	float get_exposure_ratio()
	{
		return exposure_ratio;
	}

	void set_exposure_ratio(const float ratio)
	{
		exposure_ratio = ratio;
	}

	std::string dump_grade_lut(const std::string& name, const GfxImage* grade, display_settings settings)
	{
		const auto bands = 32u; // stock LUT pages, band 0 is the default grade
		utils::memory::allocator allocator;
		auto* image = allocator.allocate<zonetool::t7::GfxImage>();
		image->name = allocator.duplicate_string(name);
		image->hash = hash_name(name);
		image->semantic = zonetool::t7::IMG_SEMANTIC_LUT_TPAGE;
		image->mapType = zonetool::t7::MAPTYPE_2D;
		image->category = zonetool::t7::IMG_CATEGORY_LOAD_FROM_FILE;
		image->width = image->width1 = static_cast<std::uint16_t>(lut_size * lut_size);
		image->height = image->height1 = static_cast<std::uint16_t>(lut_size * bands);
		image->depth = 1;
		image->levelCount = image->levelCount1 = 1;
		image->alignment = 16;
		image->format = DXGI_FORMAT_R10G10B10A2_UNORM;

		const auto source = grade ? load_image(resolve(grade)) : std::nullopt;
		DirectX::ScratchImage converted;
		const DirectX::Image* picture = nullptr;
		if (source && source->GetMetadata().format == DXGI_FORMAT_R10G10B10A2_UNORM)
		{
			picture = source->GetImage(0, 0, 0);
		}
		else if (source && SUCCEEDED(DirectX::Convert(*source->GetImage(0, 0, 0), DXGI_FORMAT_R10G10B10A2_UNORM, DirectX::TEX_FILTER_FORCE_NON_WIC, 0.0f, converted)))
		{
			picture = converted.GetImage(0, 0, 0);
		}

		if (picture && !settings.trim && !settings.color && picture->width == image->width && picture->height == image->height) // a BO3 LUT page (T8)
		{
			auto* page = allocator.allocate_array<std::uint32_t>(static_cast<std::size_t>(image->width) * image->height);
			for (auto y = 0u; y < image->height; y++)
			{
				std::memcpy(page + y * image->width, picture->pixels + y * picture->rowPitch, image->width * sizeof(std::uint32_t));
			}

			const auto show = [page, image](const float exposed) // the green of the grey axis
			{
				const auto position = get_tone_signal(exposed) * (lut_size - 1);
				const auto low = std::min(static_cast<unsigned int>(position), lut_size - 2);
				const auto read = [&](const unsigned int i) { return static_cast<float>(page[i * image->width + i * lut_size + i] >> 10 & 1023) / 1023.0f; };
				return std::lerp(read(low), read(low + 1), position - static_cast<float>(low));
			};
			const auto level = std::exp2(-2.5f);
			const auto get_added = [&show, level](const float light)
			{
				const auto shown = show(light * level);
				return rgb{shown * shown, shown * shown, shown * shown};
			};
			set_bloom(*settings.bloom, {0.05f / level, 0.5f / level, 100.0f / level}, {0.15f, 0.15f, 0.15f}, get_added); // TODO: the bloom of the source game
			image->pixels = reinterpret_cast<zonetool::t7::byte*>(page);
			image->totalSize = static_cast<std::uint32_t>(static_cast<std::size_t>(image->width) * image->height * sizeof(std::uint32_t));
			ZONETOOL_INFO("LUT \"%s\": page of \"%s\", exposed 0.05 0.18 0.5 1 show %g %g %g %g", name.data(), xhash_name(grade->name).data(), show(0.05f), show(0.18f), show(0.5f), show(1.0f));
			write_asset(zonetool::t7::ASSET_TYPE_IMAGE, image, name);
			return name;
		}

		if (picture && (picture->width < lut_size * lut_size || picture->height < lut_size * 4))
		{
			ZONETOOL_WARNING("LUT \"%s\": T9 grade picture %zux%zu is smaller than 4 tables of 32^3", name.data(), picture->width, picture->height);
			picture = nullptr;
		}
		else if (grade && !picture)
		{
			ZONETOOL_WARNING("LUT \"%s\": T9 grade picture \"%s\" cannot be read", name.data(), xhash_name(grade->name).data());
		}

		if (settings.grade_table >= 4)
		{
			ZONETOOL_WARNING("LUT \"%s\": T9 grade table %u is not in the picture, table 0 is used", name.data(), settings.grade_table);
			settings.grade_table = 0;
		}

		std::array<float, lut_size> inputs{};
		for (auto i = 0u; i < lut_size; i++)
		{
			inputs[i] = get_exposed_value(static_cast<float>(i) / (lut_size - 1)) * get_exposure_ratio();
		}

		if (settings.color && !is_identity(*settings.color))
		{
			ZONETOOL_WARNING("LUT \"%s\": the T9 color record is not the identity, its color matrices are not applied", name.data());
		}

		const auto table = make_display_table(picture, settings);
		const auto output = make_output_table(settings.output, settings.output_record);
		const auto texel_count = static_cast<std::size_t>(image->width) * image->height;
		auto* texels = allocator.allocate_array<std::uint32_t>(texel_count);
		for (auto y = 0u; y < lut_size; y++)
		{
			for (auto x = 0u; x < image->width; x++)
			{
				const auto& white = settings.white_balance;
				auto light = target_to_scene({inputs[x % lut_size], inputs[y], inputs[x / lut_size]});
				std::ranges::transform(light, white, light.begin(), std::multiplies{});
				const auto shown = show_light(table, output, light);
				auto& texel = texels[y * image->width + x];
				texel = 3u << 30;
				for (auto c = 0; c < 3; c++)
				{
					const auto signal = std::clamp(shown[c], 0.0f, 1.0f);
					texel |= static_cast<std::uint32_t>(get_lut_signal(signal) * 1023.0f + 0.5f) << (c * 10);
				}
			}
		}

		for (auto band = 1u; band < bands; band++)
		{
			std::copy_n(texels, static_cast<std::size_t>(image->width) * lut_size, texels + static_cast<std::size_t>(band) * image->width * lut_size);
		}

		const auto show = [&](const float exposed) { return show_light(table, output, {exposed, exposed, exposed})[1]; };
		ZONETOOL_INFO("LUT \"%s\": T9 trim weight %g, grade table %u of \"%s\" weight %g, exposed 0.05 0.18 0.5 1 show %g %g %g %g", name.data(),
			settings.trim ? settings.trim->rows[252][0] : 0.0f, settings.grade_table, grade ? xhash_name(grade->name).data() : "", settings.color ? settings.color->rows[42][3] : 1.0f,
			show(0.05f), show(0.18f), show(0.5f), show(1.0f));
		if (settings.trim)
		{
			const auto curves = make_trim_curves(settings.trim->rows);
			set_bright_bloom(*settings.bloom, [&](const float light) { return get_bloom_light(settings, curves, light); });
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

		if (reuse_asset(zonetool::t7::ASSET_TYPE_IMAGE, name, get_fingerprint(name, semantic)))
		{
			return converted_images[name] = true;
		}

		utils::memory::allocator allocator;
		auto* converted = convert(asset, semantic, allocator);
		if (converted)
		{
			write_asset(zonetool::t7::ASSET_TYPE_IMAGE, converted, name);
			cache_asset(zonetool::t7::ASSET_TYPE_IMAGE, name, get_fingerprint(name, semantic));
		}

		return converted_images[name] = converted != nullptr;
	}

	void clear()
	{
		converted_images.clear();
		leaf_scatters.clear();
		cookies.clear();
		cookies_written = false;
	}
}
