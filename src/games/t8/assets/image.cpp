#include <std_include.hpp>
#include "image.hpp"
#include "../xpak.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
{
	namespace
	{
		std::uint32_t stream_part_end(const GfxImageStreamPart& part)
		{
			return part.packedEnd >> 4;
		}

		bool is_cube(const GfxImage* asset)
		{
			return asset->mapType == MAPTYPE_CUBE || asset->mapType == MAPTYPE_CUBE_ARRAY;
		}

		std::uint32_t face_count(const GfxImage* asset)
		{
			return is_cube(asset) ? 6 : 1;
		}

		std::optional<std::size_t> level_size(const GfxImage* asset, const std::uint32_t level)
		{
			std::size_t row_pitch{};
			std::size_t slice_pitch{};
			if (FAILED(DirectX::ComputePitch(static_cast<DXGI_FORMAT>(asset->format), std::max(1, asset->width >> level),
				std::max(1, asset->height >> level), row_pitch, slice_pitch)))
			{
				return {};
			}

			const auto depth = asset->mapType == MAPTYPE_3D ? std::max(1, asset->depth >> level) : 1;
			return slice_pitch * depth * face_count(asset);
		}

		std::optional<std::uint32_t> find_level_count(const GfxImage* asset)
		{
			std::size_t total{};
			for (auto level = 0u; level < 16; level++)
			{
				const auto bytes = level_size(asset, level);
				if (!bytes)
				{
					return {};
				}

				total += *bytes;
				if (total == asset->pixelSize)
				{
					return level + 1;
				}
			}

			return {};
		}

		std::optional<std::uint32_t> find_first_level(const GfxImage* asset, const std::uint32_t level_count, const std::size_t size)
		{
			std::size_t total{};
			for (auto level = static_cast<std::int32_t>(level_count) - 1; level >= 0; level--)
			{
				const auto bytes = level_size(asset, level);
				if (!bytes)
				{
					return {};
				}

				total += *bytes;
				if (total == size)
				{
					return level;
				}
			}

			return {};
		}

		std::string clean_name(std::string name)
		{
			std::ranges::replace(name, '*', '_');
			std::ranges::replace(name, ':', '_');
			return name;
		}

		std::optional<DirectX::ScratchImage> make_image(const GfxImage* asset, const std::string& name, const std::uint8_t* pixels,
			const std::uint32_t first_level, const std::uint32_t level_count)
		{
			DirectX::TexMetadata metadata{};
			metadata.width = std::max(1, asset->width >> first_level);
			metadata.height = std::max(1, asset->height >> first_level);
			metadata.depth = asset->mapType == MAPTYPE_3D ? std::max(1, asset->depth >> first_level) : 1;
			metadata.arraySize = face_count(asset);
			metadata.mipLevels = level_count - first_level;
			metadata.format = static_cast<DXGI_FORMAT>(asset->format);
			metadata.dimension = asset->mapType == MAPTYPE_3D ? DirectX::TEX_DIMENSION_TEXTURE3D : DirectX::TEX_DIMENSION_TEXTURE2D;
			if (is_cube(asset))
			{
				metadata.miscFlags |= DirectX::TEX_MISC_TEXTURECUBE;
			}

			DirectX::ScratchImage scratch;
			if (FAILED(scratch.Initialize(metadata)))
			{
				ZONETOOL_WARNING("Cannot create the pixels of image \"%s\"", name.data());
				return {};
			}

			if (!is_cube(asset))
			{
				std::memcpy(scratch.GetPixels(), pixels, scratch.GetPixelsSize());
				return scratch;
			}

			for (auto level = 0u; level < metadata.mipLevels; level++) // cube pixels are level-major
			{
				for (auto face = 0u; face < metadata.arraySize; face++)
				{
					const auto* image = scratch.GetImage(level, face, 0);
					std::memcpy(image->pixels, pixels, image->slicePitch);
					pixels += image->slicePitch;
				}
			}

			return scratch;
		}

		std::uint32_t stream_part_size(const GfxImage* asset, const std::uint32_t part)
		{
			const auto end = stream_part_end(asset->streamParts[part]);
			return part ? end - stream_part_end(asset->streamParts[part - 1]) : end;
		}
	}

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

	std::string read_image_pixels(const GfxImage* asset)
	{
		if (!asset->streaming)
		{
			return asset->pixels ? std::string(reinterpret_cast<const char*>(asset->pixels), asset->pixelSize) : std::string{};
		}

		std::vector<std::string> parts;
		for (auto part = 0u; asset->streamParts && part < asset->streamPartCount; part++)
		{
			const auto size = stream_part_size(asset, part);
			try
			{
				auto data = xpak::read(asset->streamParts[part].key, size);
				if (!data)
				{
					ZONETOOL_WARNING("Image \"%s\" stream part %u: key 0x%llX is not in an xpak", xhash_name(asset->name).data(), part,
						asset->streamParts[part].key);
					break;
				}

				parts.emplace_back(std::move(*data));
			}
			catch (const std::exception& error)
			{
				ZONETOOL_WARNING("Image \"%s\" stream part %u key 0x%llX size 0x%X: %s", xhash_name(asset->name).data(), part,
					asset->streamParts[part].key, size, error.what());
				break;
			}
		}

		if (parts.size() < asset->streamPartCount)
		{
			ZONETOOL_WARNING("Image \"%s\" has %zu of %u stream parts", xhash_name(asset->name).data(), parts.size(), asset->streamPartCount);
		}

		std::string pixels;
		for (auto part = parts.rbegin(); part != parts.rend(); ++part)
		{
			pixels += *part;
		}

		return pixels;
	}

	std::optional<DirectX::ScratchImage> load_image(const GfxImage* asset)
	{
		const auto name = xhash_name(asset->name);
		const auto pixels = read_image_pixels(asset);
		const auto level_count = find_level_count(asset);
		const auto first_level = !pixels.empty() && level_count ? find_first_level(asset, *level_count, pixels.size()) : std::nullopt;
		if (!first_level)
		{
			ZONETOOL_WARNING("Image \"%s\" format %u %ux%u map %u flags 0x%X size 0x%X: no level range", name.data(), asset->format,
				asset->width, asset->height, asset->mapType, asset->flags, asset->pixelSize);
			return {};
		}

		return make_image(asset, name, reinterpret_cast<const std::uint8_t*>(pixels.data()), *first_level, *level_count);
	}

	void image::dump(GfxImage* asset)
	{
		if (!asset->format)
		{
			return;
		}

		const auto image = load_image(asset);
		if (!image)
		{
			return;
		}

		const std::filesystem::path path = filesystem::get_dump_path() + "images\\" + clean_name(xhash_name(asset->name)) + ".dds";
		std::filesystem::create_directories(path.parent_path());
		if (FAILED(DirectX::SaveToDDSFile(image->GetImages(), image->GetImageCount(), image->GetMetadata(), DirectX::DDS_FLAGS_NONE,
			path.wstring().data())))
		{
			ZONETOOL_WARNING("Cannot write \"%s\"", path.string().data());
		}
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
