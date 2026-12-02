#include <std_include.hpp>

#include "../include.hpp"
#include "gfximage.hpp"

#include <iw9/xpak.hpp>

#include <formats/xpak.hpp>

#include <DirectXTex.h>

#include <utils/flags.hpp>
#include <utils/io.hpp>

namespace zonetool::iw9::converter::jup::gfximage
{
	namespace
	{
		DXGI_FORMAT get_dxgi_format(const unsigned char format)
		{
			switch (format)
			{
			case GFX_PF_R8: return DXGI_FORMAT_R8_UNORM;
			case GFX_PF_A8: return DXGI_FORMAT_A8_UNORM;
			case GFX_PF_L8: return DXGI_FORMAT_R8_UNORM;
			case GFX_PF_R8G8: return DXGI_FORMAT_R8G8_UNORM;
			case GFX_PF_L8A8: return DXGI_FORMAT_R8G8_UNORM;
			case GFX_PF_R8G8B8A8: return DXGI_FORMAT_R8G8B8A8_UNORM;
			case GFX_PF_R8G8B8A8_SRGB: return DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
			case GFX_PF_R8_SNORM: return DXGI_FORMAT_R8_SNORM;
			case GFX_PF_R8G8_SNORM: return DXGI_FORMAT_R8G8_SNORM;
			case GFX_PF_R16: return DXGI_FORMAT_R16_UNORM;
			case GFX_PF_R16G16: return DXGI_FORMAT_R16G16_UNORM;
			case GFX_PF_R16G16B16A16: return DXGI_FORMAT_R16G16B16A16_UNORM;
			case GFX_PF_R16_SNORM: return DXGI_FORMAT_R16_SNORM;
			case GFX_PF_R16G16_SNORM: return DXGI_FORMAT_R16G16_SNORM;
			case GFX_PF_R16G16B16A16_SNORM: return DXGI_FORMAT_R16G16B16A16_SNORM;
			case GFX_PF_R16F: return DXGI_FORMAT_R16_FLOAT;
			case GFX_PF_R16G16F: return DXGI_FORMAT_R16G16_FLOAT;
			case GFX_PF_R16G16B16A16F: return DXGI_FORMAT_R16G16B16A16_FLOAT;
			case GFX_PF_R32F: return DXGI_FORMAT_R32_FLOAT;
			case GFX_PF_R32G32F: return DXGI_FORMAT_R32G32_FLOAT;
			case GFX_PF_R32G32B32A32F: return DXGI_FORMAT_R32G32B32A32_FLOAT;
			case GFX_PF_D16: return DXGI_FORMAT_D16_UNORM;
			case GFX_PF_D32F: return DXGI_FORMAT_D32_FLOAT;
			case GFX_PF_D32F_S8: return DXGI_FORMAT_D32_FLOAT_S8X24_UINT;
			case GFX_PF_R8_UINT: return DXGI_FORMAT_R8_UINT;
			case GFX_PF_R16_UINT: return DXGI_FORMAT_R16_UINT;
			case GFX_PF_R32_UINT: return DXGI_FORMAT_R32_UINT;
			case GFX_PF_R32G32_UINT: return DXGI_FORMAT_R32G32_UINT;
			case GFX_PF_R32G32B32A32_UINT: return DXGI_FORMAT_R32G32B32A32_UINT;
			case GFX_PF_R10G10B10A2_UINT: return DXGI_FORMAT_R10G10B10A2_UINT;
			case GFX_PF_R5G6B5: return DXGI_FORMAT_B5G6R5_UNORM;
			case GFX_PF_R4G4B4A4: return DXGI_FORMAT_B4G4R4A4_UNORM;
			case GFX_PF_R10G10B10A2: return DXGI_FORMAT_R10G10B10A2_UNORM;
			case GFX_PF_R9G9B9E5_SHAREDEXP: return DXGI_FORMAT_R9G9B9E5_SHAREDEXP;
			case GFX_PF_R11G11B10F: return DXGI_FORMAT_R11G11B10_FLOAT;
			case GFX_PF_BC1: return DXGI_FORMAT_BC1_UNORM;
			case GFX_PF_BC1_SRGB: return DXGI_FORMAT_BC1_UNORM_SRGB;
			case GFX_PF_BC2: return DXGI_FORMAT_BC2_UNORM;
			case GFX_PF_BC2_SRGB: return DXGI_FORMAT_BC2_UNORM_SRGB;
			case GFX_PF_BC3: return DXGI_FORMAT_BC3_UNORM;
			case GFX_PF_BC3_SRGB: return DXGI_FORMAT_BC3_UNORM_SRGB;
			case GFX_PF_BC4: return DXGI_FORMAT_BC4_UNORM;
			case GFX_PF_BC5: return DXGI_FORMAT_BC5_UNORM;
			case GFX_PF_BC5S: return DXGI_FORMAT_BC5_SNORM;
			case GFX_PF_BC6H: return DXGI_FORMAT_BC6H_UF16;
			case GFX_PF_BC6HS: return DXGI_FORMAT_BC6H_SF16;
			case GFX_PF_BC7: return DXGI_FORMAT_BC7_UNORM;
			case GFX_PF_BC7_SRGB: return DXGI_FORMAT_BC7_UNORM_SRGB;
			case GFX_PF_R8G8B8A8_SNORM: return DXGI_FORMAT_R8G8B8A8_SNORM;
			default: return DXGI_FORMAT_UNKNOWN;
			}
		}

		bool is_3d_image(const GfxImage* image)
		{
			return (image->flags & IMG_FLAG_MAPTYPE_MASK) == IMG_FLAG_MAPTYPE_3D;
		}

		std::uint32_t get_item_count(const GfxImage* image)
		{
			return is_3d_image(image) ? 1u : std::max<std::uint32_t>(1, image->numElements);
		}

		std::size_t get_level_size(const GfxImage* image, const DXGI_FORMAT format, const std::uint32_t level)
		{
			std::size_t row_pitch{};
			std::size_t slice_pitch{};
			if (FAILED(DirectX::ComputePitch(format, std::max(1, image->width >> level), std::max(1, image->height >> level), row_pitch, slice_pitch)))
			{
				return 0;
			}

			return slice_pitch * (is_3d_image(image) ? std::max(1, image->depth >> level) : 1);
		}

		std::size_t padded(const std::size_t size)
		{
			return (size + 15) & ~static_cast<std::size_t>(15);
		}

		bool split_levels(const GfxImage* image, const DXGI_FORMAT format, const std::string_view part, const std::uint32_t first_level,
			const std::uint32_t end_level, std::vector<std::vector<std::string_view>>& levels)
		{
			std::size_t offset{};
			for (auto& item : levels)
			{
				for (auto level = first_level; level < end_level; level++)
				{
					const auto size = get_level_size(image, format, level);
					if (!size || offset + size > part.size())
					{
						return false;
					}

					item[level] = part.substr(offset, size);
					offset += padded(size);
				}
			}

			return offset == part.size();
		}

		std::optional<std::uint32_t> find_stream_level(const GfxImage* image, const GfxImageStreamData& stream)
		{
			for (auto level = 0u; level < image->levelCount; level++)
			{
				if (std::max(1, image->width >> level) == static_cast<int>(stream.width)
					&& std::max(1, image->height >> level) == static_cast<int>(stream.height))
				{
					return level;
				}
			}

			return {};
		}

		std::optional<std::string> get_fallback_slice(const GfxImage* image, const DXGI_FORMAT format)
		{
			if (!image->fallback || !image->fallback->data || !image->fallback->data->pixels || get_item_count(image) != 1)
			{
				return {};
			}

			const auto& data = *image->fallback->data;
			const auto slice = image->fallback->sliceIndex;
			if (slice >= data.sliceCount || data.format != image->format)
			{
				return {};
			}

			std::string result;
			std::size_t level_offset{};
			for (auto level = 0u; level < data.levelCount; level++)
			{
				std::size_t row_pitch{};
				std::size_t slice_pitch{};
				if (FAILED(DirectX::ComputePitch(format, std::max(1, data.width >> level), std::max(1, data.height >> level), row_pitch, slice_pitch)))
				{
					return {};
				}

				const auto padded_size = padded(slice_pitch);
				const auto offset = level_offset + slice * padded_size;
				if (offset + padded_size > data.size)
				{
					return {};
				}

				result.append(data.pixels + offset, padded_size);
				level_offset += padded_size * data.sliceCount;
			}

			if (level_offset != data.size)
			{
				return {};
			}

			return result;
		}

		std::uint32_t get_max_size_level(const GfxImage* image)
		{
			const auto max_size = std::stoull(utils::flags::get_flag("max_image_size").value_or("0"));
			if (!max_size)
			{
				return 0;
			}

			auto level = 0u;
			while (level + 1 < image->levelCount && std::max<std::size_t>(image->width >> level, image->height >> level) > max_size)
			{
				level++;
			}

			return level;
		}

		struct resident_pixels
		{
			std::string pixels;
			std::uint32_t top_level;
		};

		std::optional<resident_pixels> get_resident_pixels(const GfxImage* image, const DXGI_FORMAT format, const std::uint32_t max_size_level)
		{
			const auto level_count = std::max<std::uint32_t>(1, image->levelCount);
			std::vector<std::vector<std::string_view>> levels(get_item_count(image), std::vector<std::string_view>(level_count));
			std::vector<std::string> parts(image->streamedPartCount);
			if (!image->streams || parts.empty())
			{
				return {};
			}

			auto end_level = level_count;
			for (auto i = 0u; i < parts.size() && end_level > max_size_level; i++)
			{
				const auto& stream = image->streams[i];
				const auto first_level = find_stream_level(image, stream);
				if (!first_level)
				{
					return {};
				}

				auto part = stream.key ? zonetool::iw9::xpak::read(stream.key) : get_fallback_slice(image, format);
				if (!part)
				{
					if (!i)
					{
						return {};
					}

					break;
				}

				parts[i] = std::move(*part);
				if (!split_levels(image, format, parts[i], *first_level, end_level, levels))
				{
					return {};
				}

				end_level = *first_level;
			}

			resident_pixels result{{}, std::max(end_level, max_size_level)};
			for (const auto& item : levels)
			{
				for (auto level = result.top_level; level < level_count; level++)
				{
					result.pixels.append(item[level]);
					result.pixels.resize(padded(result.pixels.size()));
				}
			}

			return result;
		}

		std::optional<std::string> read_part(const GfxImage* image, const DXGI_FORMAT format, const std::uint32_t index)
		{
			const auto key = image->streams[index].key;
			return key ? zonetool::iw9::xpak::read(key) : get_fallback_slice(image, format);
		}

		void dump_part(const std::uint64_t key, const std::string& data)
		{
			const auto path = filesystem::get_dump_path() + zonetool::xpak::get_entry_name(key);
			if (std::filesystem::exists(path) && std::filesystem::file_size(path) == data.size())
			{
				return;
			}

			if (!utils::io::write_file(path, data))
			{
				ZONETOOL_WARNING("Cannot write \"%s\"", path.data());
			}
		}

		zonetool::jup::GfxImageStreamData* convert_streams(const GfxImage* image, const DXGI_FORMAT format, utils::memory::allocator& allocator)
		{
			if (!image->streams || !image->streamedPartCount)
			{
				return nullptr;
			}

			const auto streams = allocator.allocate_array<zonetool::jup::GfxImageStreamData>(image->streamedPartCount);
			std::vector<std::string> parts(image->streamedPartCount);
			std::uint64_t previous_size{};
			for (auto i = 0u; i < parts.size(); i++)
			{
				const auto& stream = image->streams[i];
				auto part = read_part(image, format, i);
				if (!part || part->size() != stream.pixelSize - previous_size)
				{
					return nullptr;
				}

				previous_size = stream.pixelSize;
				streams[i].key = stream.key ? stream.key : zonetool::xpak::make_key(*part);
				streams[i].width = stream.width;
				streams[i].height = stream.height;
				streams[i].pixelSize = stream.pixelSize;
				streams[i].levelCount = stream.levelCount;
				parts[i] = std::move(*part);
			}

			for (auto i = 0u; i < parts.size(); i++)
			{
				dump_part(streams[i].key, parts[i]);
			}

			return streams;
		}
	}

	zonetool::jup::GfxImage* convert(GfxImage* asset, utils::memory::allocator& allocator)
	{
		const auto name = zonetool::iw9::xhash_name(asset->name);
		const auto converted = allocator.allocate<zonetool::jup::GfxImage>();
		converted->name.value = asset->name.value;
		converted->packedAtlasData = asset->packedAtlasData;
		converted->unknown10 = asset->unknown10;
		converted->flags = static_cast<zonetool::jup::GfxImageFlags>(asset->flags);
		converted->totalSize = asset->totalSize;
		converted->unknown1C = asset->unknown1C;
		converted->width = asset->width;
		converted->height = asset->height;
		converted->depth = asset->depth;
		converted->numElements = asset->numElements;
		converted->packedAtlasDataSize = asset->packedAtlasDataSize;
		converted->format = asset->format;
		converted->unknown2B = asset->unknown2B;
		converted->levelCount = asset->levelCount;
		converted->unknown2D = asset->unknown2D;
		converted->unknown2F = asset->unknown2F;

		if (!(asset->flags & IMG_FLAG_STREAMED))
		{
			converted->pixels.residentData = asset->pixels.residentData;
			return converted;
		}

		const auto format = get_dxgi_format(asset->format);
		const auto max_size_level = get_max_size_level(asset);
		if (!max_size_level && format != DXGI_FORMAT_UNKNOWN)
		{
			converted->streams = convert_streams(asset, format, allocator);
			if (converted->streams)
			{
				converted->streamedPartCount = asset->streamedPartCount;
				return converted;
			}
		}

		converted->flags = static_cast<zonetool::jup::GfxImageFlags>(asset->flags & ~IMG_FLAG_STREAMED);
		const auto pixels = format == DXGI_FORMAT_UNKNOWN ? std::nullopt : get_resident_pixels(asset, format, max_size_level);
		if (!pixels)
		{
			ZONETOOL_WARNING("image \"%s\": the streamed pixels are not found", name.data());
			return nullptr;
		}

		const auto top_level = pixels->top_level;
		if (top_level)
		{
			if (top_level > max_size_level)
			{
				ZONETOOL_WARNING("image \"%s\": the %u largest levels are not found and are dropped", name.data(), top_level);
			}

			converted->width = static_cast<unsigned short>(std::max(1, asset->width >> top_level));
			converted->height = static_cast<unsigned short>(std::max(1, asset->height >> top_level));
			if (is_3d_image(asset))
			{
				converted->depth = static_cast<unsigned short>(std::max(1, asset->depth >> top_level));
			}

			converted->levelCount = static_cast<unsigned char>(asset->levelCount - top_level);
		}

		converted->totalSize = static_cast<unsigned int>(pixels->pixels.size());
		converted->pixels.residentData = allocator.allocate_array<char>(pixels->pixels.size());
		std::memcpy(converted->pixels.residentData, pixels->pixels.data(), pixels->pixels.size());
		return converted;
	}

	void dump(GfxImage* asset)
	{
		utils::memory::allocator allocator;
		const auto converted = convert(asset, allocator);
		if (!converted)
		{
			return;
		}

		zonetool::jup::gfx_image::dump(converted);
		add_csv_row(zonetool::jup::type_to_string(zonetool::jup::ASSET_TYPE_IMAGE), zonetool::jup::asset_name_string(converted->name));
	}
}
