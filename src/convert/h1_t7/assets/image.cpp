#include <std_include.hpp>
#include "image.hpp"

#include <formats/archives/compression.hpp>
#include <t7/xpak.hpp>

namespace zonetool::h1::converter::t7::image
{
	namespace
	{
		namespace target = zonetool::t7;

		struct picture_data
		{
			std::size_t width;
			std::size_t height;
			std::string levels; // largest first
		};

		std::unordered_map<std::string, bool> written_images;

		DXGI_FORMAT get_format(const GfxImage* asset) // MWR shaders square the colors themselves
		{
			switch (asset->imageFormat)
			{
			case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB: return DXGI_FORMAT_R8G8B8A8_UNORM;
			case DXGI_FORMAT_BC1_UNORM_SRGB: return DXGI_FORMAT_BC1_UNORM;
			case DXGI_FORMAT_BC2_UNORM_SRGB: return DXGI_FORMAT_BC2_UNORM;
			case DXGI_FORMAT_BC3_UNORM_SRGB: return DXGI_FORMAT_BC3_UNORM;
			case DXGI_FORMAT_BC7_UNORM_SRGB: return DXGI_FORMAT_BC7_UNORM;
			default: return asset->imageFormat;
			}
		}

		std::optional<std::string> read_stream(const XStreamFile& stream_file)
		{
			if (!stream_file.offset || stream_file.offsetEnd <= stream_file.offset)
			{
				return {};
			}

			const auto name = stream_file.fileIndex == XStreamFile::zone_pak_file_index ? std::format("{}.pak", filesystem::get_fastfile())
				: std::format("imagefile{}.pak", stream_file.fileIndex);
			std::ifstream file(filesystem::get_zone_path(name) + name, std::ios::binary);
			std::string data(stream_file.offsetEnd - stream_file.offset, '\0');
			file.seekg(stream_file.offset);
			file.read(data.data(), data.size());
			return file ? std::optional(compression::lz4::decompress_lz4_block(data)) : std::nullopt;
		}

		std::optional<picture_data> read_picture(const GfxImage* asset)
		{
			if (!asset->streamed)
			{
				return asset->pixelData && asset->dataLen1 ? std::optional(picture_data{asset->width, asset->height, {reinterpret_cast<const char*>(asset->pixelData), asset->dataLen1}})
					: std::nullopt;
			}

			std::optional<picture_data> result;
			const auto files = get_image_stream_files(asset);
			for (auto i = 0u; i < std::min(files.size(), std::size(asset->streams)) && asset->streams[i].width; i++)
			{
				const auto levels = read_stream(files[i]);
				if (!levels)
				{
					ZONETOOL_WARNING("image \"%s\": stream %u cannot be read", asset->name, i);
					break;
				}

				result = picture_data{asset->streams[i].width, asset->streams[i].height, *levels + (result ? result->levels : std::string())};
			}

			return result;
		}

		bool has_engine_format(const DXGI_FORMAT format) // sub_141CB7D00 gives no size for the others
		{
			constexpr std::pair<int, int> known[]{{2, 3}, {10, 11}, {16, 17}, {19, 20}, {23, 24}, {26, 29}, {31, 31}, {34, 35}, {37, 37}, {39, 42}, {44, 44}, {46, 46}, {49, 49}, {51, 51},
				{53, 57}, {61, 62}, {65, 65}, {67, 67}, {70, 80}, {82, 83}, {85, 85}, {88, 88}, {94, 99}, {115, 115}};
			return std::ranges::any_of(known, [format](const auto& range) { return format >= range.first && format <= range.second; });
		}

		std::uint8_t make_unsigned(const std::int8_t value)
		{
			return static_cast<std::uint8_t>(std::lround((std::max<int>(value, -127) / 127.0f + 1.0f) * 127.5f));
		}

		void make_unsigned(DirectX::ScratchImage& picture) // BC5, the shader takes it back to -1..1
		{
			for (auto offset = std::size_t{0}; offset + 8 <= picture.GetPixelsSize(); offset += 8)
			{
				auto* ends = picture.GetPixels() + offset;
				const auto first = static_cast<std::int8_t>(ends[0]), second = static_cast<std::int8_t>(ends[1]);
				ends[0] = make_unsigned(first);
				ends[1] = make_unsigned(second);
				if (first > second && ends[0] == ends[1]) // keeps the mode of the block
				{
					ends[0]++;
				}
			}

			picture.OverrideFormat(DXGI_FORMAT_BC5_UNORM);
		}

		std::optional<DirectX::ScratchImage> make_picture(const GfxImage* asset)
		{
			const auto data = asset->mapType == MAPTYPE_2D && asset->depth <= 1 && asset->numElements <= 1 ? read_picture(asset) : std::nullopt;
			if (!data)
			{
				return {};
			}

			const auto format = get_format(asset);
			auto level_count = std::size_t{0};
			for (auto size = std::size_t{0}; std::max(data->width, data->height) >> level_count; level_count++)
			{
				std::size_t row_pitch{}, slice_pitch{};
				const auto width = std::max<std::size_t>(data->width >> level_count, 1), height = std::max<std::size_t>(data->height >> level_count, 1);
				if (FAILED(DirectX::ComputePitch(format, width, height, row_pitch, slice_pitch)) || size + slice_pitch > data->levels.size())
				{
					break;
				}

				size += slice_pitch;
			}

			DirectX::ScratchImage picture;
			if (!level_count || FAILED(picture.Initialize2D(format, data->width, data->height, 1, level_count)))
			{
				return {};
			}

			auto offset = std::size_t{0};
			for (auto level = std::size_t{0}; level < level_count; level++)
			{
				const auto* surface = picture.GetImage(level, 0, 0);
				std::memcpy(surface->pixels, data->levels.data() + offset, surface->slicePitch);
				offset += surface->slicePitch;
			}

			if (format == DXGI_FORMAT_BC5_SNORM)
			{
				make_unsigned(picture);
			}
			else if (asset->semantic == TS_NORMAL_MAP)
			{
				ZONETOOL_WARNING("image \"%s\": normal map of the unsigned format %u", asset->name, static_cast<std::uint32_t>(format));
			}

			return picture;
		}

		std::string copy_levels(const DirectX::ScratchImage& picture, const std::size_t first, const std::size_t count)
		{
			std::string pixels;
			for (auto level = first; level < first + count; level++)
			{
				const auto* surface = picture.GetImage(level, 0, 0);
				pixels.append(reinterpret_cast<const char*>(surface->pixels), surface->slicePitch);
			}

			return pixels;
		}

		std::size_t count_levels(const DirectX::TexMetadata& metadata) // stock BC7 counts no level below 4x4
		{
			auto levels = metadata.mipLevels;
			while (metadata.format == DXGI_FORMAT_BC7_UNORM && levels > 1 && std::max(metadata.width, metadata.height) >> (levels - 1) < 4)
			{
				levels--;
			}

			return levels;
		}

		std::size_t get_fallback_level(const DirectX::ScratchImage& picture)
		{
			const auto level_count = picture.GetMetadata().mipLevels;
			for (auto level = std::size_t{0}; level < level_count; level++)
			{
				const auto* surface = picture.GetImage(level, 0, 0);
				if (std::min(surface->width, surface->height) <= 4 || surface->width % 8 || surface->height % 8)
				{
					return level;
				}
			}

			return level_count - 1;
		}

		void add_streamed_parts(const DirectX::ScratchImage& picture, target::GfxImage* image, utils::memory::allocator& allocator)
		{
			const auto level_count = count_levels(picture.GetMetadata());
			const auto mip_count = picture.GetMetadata().mipLevels;
			const auto part_count = std::size(image->streamedParts);
			for (auto part = std::size_t{0}; part < part_count; part++)
			{
				const auto first_level = part_count - 1 - part;
				const auto* top = picture.GetImage(first_level, 0, 0);
				auto& info = image->streamedParts[part];
				info.levelCountAndSize.levelCount = static_cast<std::uint32_t>(level_count - first_level);
				info.levelCountAndSize.pixelSize = static_cast<std::uint32_t>(copy_levels(picture, first_level, mip_count - first_level).size());
				info.width = static_cast<std::uint16_t>(top->width);
				info.height = static_cast<std::uint16_t>(top->height);
				info.xpakEntry.key = target::xpak::make_key(std::format("{}#{}", image->name, part));
				write_stream(info.xpakEntry.key, copy_levels(picture, first_level, part ? 1 : mip_count - first_level)); // a larger part holds its top level only
			}

			const auto fallback_level = get_fallback_level(picture);
			const auto* fallback = picture.GetImage(fallback_level, 0, 0);
			image->streamedPartCount = static_cast<std::uint8_t>(part_count);
			image->streaming = 1;
			image->fallbackLevel = static_cast<std::uint8_t>(fallback_level);
			image->fallbackSize = static_cast<std::uint32_t>(fallback->slicePitch);
			image->fallbackPixels = allocator.allocate_array<std::uint8_t>(fallback->slicePitch);
			std::memcpy(image->fallbackPixels, fallback->pixels, fallback->slicePitch);
			image->totalSize = image->streamedParts[part_count - 1].levelCountAndSize.pixelSize;
			image->pixels = allocator.allocate_array<std::uint8_t>(image->totalSize);
		}

		target::GfxImage* convert_cube(const GfxImage* asset, const std::string& name, utils::memory::allocator& allocator) // one level of each face, MWR stores face after face
		{
			constexpr auto largest_side = std::size_t{256};
			constexpr auto face_count = std::size_t{6};
			const auto data = asset->width == asset->height && !asset->streamed ? read_picture(asset) : std::nullopt;
			if (!data || !has_engine_format(asset->imageFormat))
			{
				return nullptr;
			}

			const auto get_size = [&](const std::size_t side)
			{
				std::size_t row_pitch{}, slice_pitch{};
				return SUCCEEDED(DirectX::ComputePitch(asset->imageFormat, side, side, row_pitch, slice_pitch)) ? slice_pitch : 0;
			};

			auto side = std::size_t{asset->width};
			auto offset = std::size_t{}, face_size = std::size_t{};
			for (auto level = 0u; level < std::max<std::uint32_t>(asset->levelCount, 1); level++)
			{
				const auto level_side = std::max<std::size_t>(std::size_t{asset->width} >> level, 1);
				if (side > largest_side && level_side < side)
				{
					side = level_side;
					offset = face_size;
				}

				face_size += get_size(level_side);
			}

			const auto size = get_size(side);
			if (!size || face_size * face_count > data->levels.size())
			{
				return nullptr;
			}

			auto* image = allocator.allocate<target::GfxImage>();
			image->name = allocator.duplicate_string(name);
			image->hash = hash_name(name);
			image->semantic = target::IMG_SEMANTIC_HDR;
			image->mapType = target::MAPTYPE_CUBE;
			image->category = target::IMG_CATEGORY_LOAD_FROM_FILE;
			image->width = image->width1 = image->height = image->height1 = static_cast<std::uint16_t>(side);
			image->depth = 1;
			image->levelCount = image->levelCount1 = 1;
			image->alignment = 16;
			image->format = static_cast<std::uint32_t>(asset->imageFormat);
			image->totalSize = static_cast<std::uint32_t>(size * face_count);
			image->pixels = allocator.allocate_array<std::uint8_t>(image->totalSize);
			for (auto face = std::size_t{}; face < face_count; face++)
			{
				std::memcpy(image->pixels + face * size, data->levels.data() + face * face_size + offset, size);
			}

			return image;
		}

		target::GfxImageSemantic get_semantic(const GfxImage* asset)
		{
			switch (asset->semantic)
			{
			case TS_COLOR_MAP: return target::IMG_SEMANTIC_DIFFUSE_MAP;
			case TS_NORMAL_MAP: return target::IMG_SEMANTIC_NORMAL_MAP;
			case TS_SPECULAR_MAP: return target::IMG_SEMANTIC_SPECULAR_MAP;
			default: return target::IMG_SEMANTIC_2D;
			}
		}
	}

	std::optional<std::string> read_levels(const GfxImage* asset)
	{
		auto data = read_picture(asset);
		return data ? std::optional(std::move(data->levels)) : std::nullopt;
	}

	std::uint32_t hash_name(const std::string_view name)
	{
		auto hash = 0u;
		for (const auto c : name)
		{
			hash = hash * 33 ^ static_cast<std::uint8_t>(c);
		}

		return hash;
	}

	target::GfxImage* convert(const std::string& name, const DirectX::ScratchImage& picture, const target::GfxImageSemantic semantic, utils::memory::allocator& allocator)
	{
		const auto& metadata = picture.GetMetadata();
		if (DirectX::IsCompressed(metadata.format) && (metadata.width % 4 || metadata.height % 4)) // D3D11 refuses it
		{
			DirectX::ScratchImage texels;
			return SUCCEEDED(DirectX::Decompress(picture.GetImages(), picture.GetImageCount(), metadata, DXGI_FORMAT_R8G8B8A8_UNORM, texels))
				? convert(name, texels, semantic, allocator) : nullptr;
		}

		if (!has_engine_format(metadata.format))
		{
			ZONETOOL_ERROR("image \"%s\": BO3 cannot create the format %u", name.data(), static_cast<std::uint32_t>(metadata.format));
			return nullptr;
		}

		auto* image = allocator.allocate<target::GfxImage>();
		image->name = allocator.duplicate_string(name);
		image->hash = hash_name(name);
		image->semantic = semantic;
		image->mapType = target::MAPTYPE_2D;
		image->category = target::IMG_CATEGORY_LOAD_FROM_FILE;
		image->width = image->width1 = static_cast<std::uint16_t>(metadata.width);
		image->height = image->height1 = static_cast<std::uint16_t>(metadata.height);
		image->depth = 1;
		image->levelCount = image->levelCount1 = static_cast<std::uint8_t>(count_levels(metadata));
		image->alignment = 16;
		image->format = static_cast<std::uint32_t>(metadata.format);

		const auto is_block_aligned = metadata.width % 32 == 0 && metadata.height % 32 == 0; // the smallest part starts at mip 3
		if (metadata.mipLevels > 4 && metadata.width * metadata.height >= 128 * 128 && is_block_aligned)
		{
			add_streamed_parts(picture, image, allocator);
			return image;
		}

		const auto pixels = copy_levels(picture, 0, metadata.mipLevels);
		image->totalSize = static_cast<std::uint32_t>(pixels.size());
		image->pixels = allocator.allocate_array<std::uint8_t>(pixels.size());
		std::memcpy(image->pixels, pixels.data(), pixels.size());
		return image;
	}

	std::string dump(const GfxImage* asset)
	{
		const std::string name = asset && asset->name ? asset->name : "";
		if (const auto known = written_images.find(name); name.empty() || known != written_images.end())
		{
			return !name.empty() && known->second ? name : std::string();
		}

		const auto* loaded = static_cast<const GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, name));
		const auto* source = loaded ? loaded : asset;
		const auto picture = make_picture(source);
		utils::memory::allocator allocator;
		auto* image = source->mapType == MAPTYPE_CUBE ? convert_cube(source, name, allocator) : picture ? convert(name, *picture, get_semantic(source), allocator) : nullptr;
		if (image)
		{
			write_asset(target::ASSET_TYPE_IMAGE, image, name);
		}
		else
		{
			ZONETOOL_WARNING("image \"%s\" is not converted", name.data());
		}

		written_images.emplace(name, image != nullptr);
		return image ? name : std::string();
	}

	std::optional<DirectX::ScratchImage> load(const GfxImage* asset, const DXGI_FORMAT format)
	{
		const auto picture = asset ? make_picture(asset) : std::nullopt;
		if (!picture)
		{
			return {};
		}

		const auto& top = *picture->GetImage(0, 0, 0);
		DirectX::ScratchImage texels;
		const auto result = DirectX::IsCompressed(top.format) ? DirectX::Decompress(top, format, texels)
			: top.format == format ? texels.InitializeFromImage(top)
			: DirectX::Convert(top, format, DirectX::TEX_FILTER_FORCE_NON_WIC, DirectX::TEX_THRESHOLD_DEFAULT, texels);
		return SUCCEEDED(result) ? std::optional(std::move(texels)) : std::nullopt;
	}

	std::optional<float> get_mean_light(const GfxImage* asset)
	{
		constexpr std::array<float, 3> weights{0.2126f, 0.7152f, 0.0722f};
		const auto texels = load(asset, DXGI_FORMAT_R8G8B8A8_UNORM);
		if (!texels)
		{
			return {};
		}

		const auto& top = *texels->GetImage(0, 0, 0);
		auto sum = 0.0;
		for (std::size_t y = 0; y < top.height; y++)
		{
			for (std::size_t x = 0; x < top.width * 4; x++)
			{
				const auto value = static_cast<float>(top.pixels[y * top.rowPitch + x]) / 255.0f;
				sum += x % 4 < 3 ? value * value * weights[x % 4] : 0.0f;
			}
		}

		return static_cast<float>(sum / static_cast<double>(top.width * top.height));
	}
}
