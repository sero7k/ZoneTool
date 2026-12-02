#include <std_include.hpp>

#include "../include.hpp"
#include "gfximage.hpp"
#include "material.hpp"

#include <formats/image_compress.hpp>

#include <DirectXTex.h>

#include <utils/flags.hpp>

namespace zonetool::iw8::converter::iw9::gfximage
{
	namespace
	{
		std::unordered_set<std::string> dumped_images;
		std::unordered_set<std::string> remapped_sky_images;
		std::unordered_map<std::string, std::array<unsigned char, 4>> average_colors;

		std::optional<unsigned int> convert_map_type(const GfxImageFlags flags)
		{
			switch (flags & IMG_DISK_FLAG_MAPTYPE_MASK)
			{
			case IMG_DISK_FLAG_MAPTYPE_2D: return zonetool::iw9::IMG_FLAG_MAPTYPE_2D;
			case IMG_DISK_FLAG_MAPTYPE_1D: return zonetool::iw9::IMG_FLAG_MAPTYPE_1D;
			case IMG_DISK_FLAG_MAPTYPE_3D: return zonetool::iw9::IMG_FLAG_MAPTYPE_3D;
			case IMG_DISK_FLAG_MAPTYPE_CUBE: return zonetool::iw9::IMG_FLAG_MAPTYPE_CUBE;
			case IMG_DISK_FLAG_MAPTYPE_ARRAY: return zonetool::iw9::IMG_FLAG_MAPTYPE_ARRAY;
			case IMG_DISK_FLAG_MAPTYPE_CUBE_ARRAY: return zonetool::iw9::IMG_FLAG_MAPTYPE_CUBE_ARRAY;
			default: return {};
			}
		}

		zonetool::iw9::GfxImageFlags convert_flags_with_map_type(const GfxImageFlags flags, const unsigned int map_type)
		{
			auto result = map_type;
			if (flags & IMG_DISK_FLAG_NOPICMIP)
			{
				result |= zonetool::iw9::IMG_FLAG_NOPICMIP;
			}

			if (flags & IMG_DISK_FLAG_NOMIPMAPS)
			{
				result |= zonetool::iw9::IMG_FLAG_NOMIPMAPS;
			}

			if (flags & IMG_DISK_FLAG_GAMMA_SRGB)
			{
				result |= zonetool::iw9::IMG_FLAG_GAMMA_SRGB;
			}

			if (flags & IMG_DISK_FLAG_PACKED_ATLAS)
			{
				result |= zonetool::iw9::IMG_FLAG_PACKED_ATLAS;
			}

			return static_cast<zonetool::iw9::GfxImageFlags>(result);
		}

		zonetool::iw9::XHash image_name(const std::string_view name)
		{
			return name.find('*') != std::string_view::npos ? zonetool::iw9::xhash(name) : zonetool::iw9::xhash_named(name);
		}

		std::size_t get_max_image_size()
		{
			return std::stoull(utils::flags::get_flag("max_image_size").value_or("0"));
		}

		std::uint32_t get_first_level(const GfxImage* asset)
		{
			const auto max_size = get_max_image_size();
			if (!max_size)
			{
				return 0;
			}

			auto level = 0u;
			while (level + 1 < asset->levelCount && std::max<std::size_t>(asset->width >> level, asset->height >> level) > max_size)
			{
				level++;
			}

			return level;
		}

		std::optional<std::string> drop_levels(const GfxImage* asset, const std::string_view pixels, const std::uint32_t first_level)
		{
			const auto format = get_dxgi_format(asset->format);
			const auto is_3d = (asset->flags & IMG_DISK_FLAG_MAPTYPE_MASK) == IMG_DISK_FLAG_MAPTYPE_3D;

			std::string result;
			std::size_t offset{};
			for (auto item = 0u; item < get_image_item_count(asset); item++)
			{
				for (auto level = 0u; level < std::max<std::uint32_t>(1, asset->levelCount); level++)
				{
					std::size_t row_pitch{};
					std::size_t slice_pitch{};
					if (FAILED(DirectX::ComputePitch(format, std::max(1, asset->width >> level), std::max(1, asset->height >> level), row_pitch, slice_pitch)))
					{
						return {};
					}

					const auto size = slice_pitch * (is_3d ? std::max(1, asset->depth >> level) : 1);
					const auto padded_size = (size + 15) & ~static_cast<std::size_t>(15);
					if (offset + padded_size > pixels.size())
					{
						return {};
					}

					if (level >= first_level)
					{
						result.append(pixels.substr(offset, padded_size));
					}

					offset += padded_size;
				}
			}

			if (offset != pixels.size())
			{
				return {};
			}

			return result;
		}

		std::optional<DirectX::Image> get_average_level(const GfxImage* asset, const std::string_view pixels)
		{
			DirectX::Image image{};
			image.format = get_dxgi_format(asset->format);

			std::size_t offset{};
			for (auto level = 0u; level < std::max<std::uint32_t>(1, asset->levelCount); level++)
			{
				image.width = std::max(1, asset->width >> level);
				image.height = std::max(1, asset->height >> level);
				if (FAILED(DirectX::ComputePitch(image.format, image.width, image.height, image.rowPitch, image.slicePitch))
					|| offset + image.slicePitch > pixels.size())
				{
					return {};
				}

				image.pixels = reinterpret_cast<std::uint8_t*>(const_cast<char*>(pixels.data())) + offset;
				offset += (image.slicePitch + 15) & ~static_cast<std::size_t>(15);
				if (image.width <= 1024 && image.height <= 1024)
				{
					break;
				}
			}

			return image;
		}

		void store_average_color(const GfxImage* asset, const std::string_view pixels)
		{
			if ((asset->flags & IMG_DISK_FLAG_MAPTYPE_MASK) != IMG_DISK_FLAG_MAPTYPE_2D)
			{
				return;
			}

			const auto level = get_average_level(asset, pixels);
			if (!level)
			{
				return;
			}

			const auto format = DirectX::IsSRGB(level->format) ? DXGI_FORMAT_R8G8B8A8_UNORM_SRGB : DXGI_FORMAT_R8G8B8A8_UNORM;
			DirectX::ScratchImage decoded;
			if (level->format != format)
			{
				const auto result = DirectX::IsCompressed(level->format)
					? DirectX::Decompress(*level, format, decoded)
					: DirectX::Convert(*level, format, DirectX::TEX_FILTER_DEFAULT, DirectX::TEX_THRESHOLD_DEFAULT, decoded);
				if (FAILED(result))
				{
					return;
				}
			}

			const auto& image = decoded.GetImageCount() ? *decoded.GetImage(0, 0, 0) : *level;
			std::array<std::size_t, 4> sums{};
			for (std::size_t row = 0; row < image.height; row++)
			{
				for (std::size_t column = 0; column < image.width; column++)
				{
					for (std::size_t channel = 0; channel < 4; channel++)
					{
						sums[channel] += image.pixels[row * image.rowPitch + column * 4 + channel];
					}
				}
			}

			auto& average = average_colors[asset->name];
			for (std::size_t channel = 0; channel < 4; channel++)
			{
				average[channel] = static_cast<unsigned char>(sums[channel] / (image.width * image.height));
			}
		}

		bool has_zero_occlusion(const GfxImage* asset, const std::string_view pixels)
		{
			if (asset->semantic != TS_NORMAL_OCCLUSION_GLOSS_MAP
				|| asset->format != GFX_PF_BC7
				|| (asset->flags & IMG_DISK_FLAG_MAPTYPE_MASK) != IMG_DISK_FLAG_MAPTYPE_2D)
			{
				return false;
			}

			const auto level = get_average_level(asset, pixels);
			if (!level)
			{
				return false;
			}

			DirectX::ScratchImage decoded;
			if (FAILED(DirectX::Decompress(*level, DXGI_FORMAT_R8G8B8A8_UNORM, decoded)))
			{
				return false;
			}

			const auto* image = decoded.GetImage(0, 0, 0);
			if (!image || !image->width || !image->height)
			{
				return false;
			}

			for (std::size_t row = 0; row < image->height; row++)
			{
				for (std::size_t column = 0; column < image->width; column++)
				{
					if (image->pixels[row * image->rowPitch + column * 4 + 2] != 0)
					{
						return false;
					}
				}
			}

			return true;
		}

		std::optional<std::string> fill_normal_occlusion(const GfxImage* asset, const std::string_view pixels)
		{
			const auto src_format = get_dxgi_format(asset->format);
			std::string result;
			std::size_t offset{};
			for (auto item = 0u; item < get_image_item_count(asset); item++)
			{
				for (auto level = 0u; level < std::max<std::uint32_t>(1, asset->levelCount); level++)
				{
					const auto width = std::max(1, asset->width >> level);
					const auto height = std::max(1, asset->height >> level);
					std::size_t row_pitch{};
					std::size_t slice_pitch{};
					if (FAILED(DirectX::ComputePitch(src_format, width, height, row_pitch, slice_pitch)))
					{
						return {};
					}

					const auto padded_size = (slice_pitch + 15) & ~static_cast<std::size_t>(15);
					if (offset + padded_size > pixels.size())
					{
						return {};
					}

					const DirectX::Image src{
						static_cast<std::size_t>(width),
						static_cast<std::size_t>(height),
						src_format,
						row_pitch,
						slice_pitch,
						reinterpret_cast<std::uint8_t*>(const_cast<char*>(pixels.data())) + offset,
					};

					DirectX::ScratchImage rgba;
					if (FAILED(DirectX::Decompress(src, DXGI_FORMAT_R8G8B8A8_UNORM, rgba)))
					{
						return {};
					}

					const auto* dst = rgba.GetImage(0, 0, 0);
					for (std::size_t row = 0; row < dst->height; row++)
					{
						for (std::size_t column = 0; column < dst->width; column++)
						{
							dst->pixels[row * dst->rowPitch + column * 4 + 2] = 255;
						}
					}

					const auto compressed = image_compress::compress(rgba, DXGI_FORMAT_BC7_UNORM, DirectX::TEX_COMPRESS_DEFAULT);
					if (!compressed)
					{
						return {};
					}

					const auto* out = compressed->GetImage(0, 0, 0);
					if (!out || out->slicePitch > compressed->GetPixelsSize())
					{
						return {};
					}

					result.append(reinterpret_cast<const char*>(out->pixels), out->slicePitch);
					const auto out_padded = (out->slicePitch + 15) & ~static_cast<std::size_t>(15);
					result.append(out_padded - out->slicePitch, '\0');
					offset += padded_size;
				}
			}

			if (offset != pixels.size())
			{
				return {};
			}

			return result;
		}

		std::optional<std::string> remap_octahedron_sky(const GfxImage* asset, const std::string_view pixels)
		{
			if ((asset->format != GFX_PF_BC6H && asset->format != GFX_PF_BC6HS)
				|| (asset->flags & IMG_DISK_FLAG_MAPTYPE_MASK) != IMG_DISK_FLAG_MAPTYPE_2D)
			{
				return {};
			}

			const auto src_format = get_dxgi_format(asset->format);
			std::string result;
			std::size_t offset{};
			for (auto item = 0u; item < get_image_item_count(asset); item++)
			{
				for (auto level = 0u; level < std::max<std::uint32_t>(1, asset->levelCount); level++)
				{
					const auto width = std::max(1, asset->width >> level);
					const auto height = std::max(1, asset->height >> level);
					std::size_t row_pitch{};
					std::size_t slice_pitch{};
					if (FAILED(DirectX::ComputePitch(src_format, width, height, row_pitch, slice_pitch)))
					{
						return {};
					}

					const auto padded_size = (slice_pitch + 15) & ~static_cast<std::size_t>(15);
					if (offset + padded_size > pixels.size())
					{
						return {};
					}

					const DirectX::Image src{
						static_cast<std::size_t>(width),
						static_cast<std::size_t>(height),
						src_format,
						row_pitch,
						slice_pitch,
						reinterpret_cast<std::uint8_t*>(const_cast<char*>(pixels.data())) + offset,
					};

					DirectX::ScratchImage decoded;
					if (FAILED(DirectX::Decompress(src, DXGI_FORMAT_R32G32B32A32_FLOAT, decoded)))
					{
						return {};
					}

					const auto* src_img = decoded.GetImage(0, 0, 0);
					if (!src_img || !src_img->width || !src_img->height)
					{
						return {};
					}

					DirectX::ScratchImage remapped;
					if (FAILED(remapped.Initialize2D(DXGI_FORMAT_R32G32B32A32_FLOAT, width, height, 1, 1)))
					{
						return {};
					}

					const auto* dst_img = remapped.GetImage(0, 0, 0);
					const auto w_f = static_cast<float>(width);
					const auto h_f = static_cast<float>(height);
					for (std::size_t y = 0; y < dst_img->height; y++)
					{
						auto* dst_row = reinterpret_cast<float*>(dst_img->pixels + y * dst_img->rowPitch);
						const auto v = (static_cast<float>(y) + 0.5f) / h_f;
						for (std::size_t x = 0; x < dst_img->width; x++)
						{
							const auto u = (static_cast<float>(x) + 0.5f) / w_f;
							const auto u_src = 0.5f * (v - u) + 0.5f;
							const auto v_src = 0.5f * (u + v);
							const auto fx = std::clamp(u_src * w_f - 0.5f, 0.0f, w_f - 1.0f);
							const auto fy = std::clamp(v_src * h_f - 0.5f, 0.0f, h_f - 1.0f);

							const auto x0 = static_cast<std::size_t>(fx);
							const auto y0 = static_cast<std::size_t>(fy);
							const auto x1 = std::min(x0 + 1, src_img->width - 1);
							const auto y1 = std::min(y0 + 1, src_img->height - 1);
							const auto tx = fx - static_cast<float>(x0);
							const auto ty = fy - static_cast<float>(y0);

							const auto* p00 = reinterpret_cast<const float*>(src_img->pixels + y0 * src_img->rowPitch) + x0 * 4;
							const auto* p10 = reinterpret_cast<const float*>(src_img->pixels + y0 * src_img->rowPitch) + x1 * 4;
							const auto* p01 = reinterpret_cast<const float*>(src_img->pixels + y1 * src_img->rowPitch) + x0 * 4;
							const auto* p11 = reinterpret_cast<const float*>(src_img->pixels + y1 * src_img->rowPitch) + x1 * 4;

							for (std::size_t c = 0; c < 4; c++)
							{
								const auto top = p00[c] + (p10[c] - p00[c]) * tx;
								const auto bot = p01[c] + (p11[c] - p01[c]) * tx;
								dst_row[x * 4 + c] = top + (bot - top) * ty;
							}
						}
					}

					const auto compressed = image_compress::compress(remapped, src_format, DirectX::TEX_COMPRESS_DEFAULT);
					if (!compressed)
					{
						return {};
					}

					const auto* out = compressed->GetImage(0, 0, 0);
					if (!out || out->slicePitch > compressed->GetPixelsSize())
					{
						return {};
					}

					result.append(reinterpret_cast<const char*>(out->pixels), out->slicePitch);
					const auto out_padded = (out->slicePitch + 15) & ~static_cast<std::size_t>(15);
					result.append(out_padded - out->slicePitch, '\0');
					offset += padded_size;
				}
			}

			if (offset != pixels.size())
			{
				return {};
			}

			return result;
		}

		zonetool::iw9::GfxImage* convert_internal(const GfxImage* asset, utils::memory::allocator& allocator, const bool remap_sky)
		{
			const auto format = zonetool::iw8::converter::iw9::gfximage::convert_format(asset->format);
			if (!format)
			{
				ZONETOOL_WARNING("Image \"%s\" has the format %d, IW9 has no equivalent", asset->name, asset->format);
				return nullptr;
			}

			const auto map_type = convert_map_type(asset->flags);
			if (!map_type)
			{
				ZONETOOL_WARNING("Image \"%s\" has the map type 0x%X, IW9 has no equivalent", asset->name, asset->flags & IMG_DISK_FLAG_MAPTYPE_MASK);
				return nullptr;
			}

			auto pixels = get_image_pixels(asset);
			if (!pixels)
			{
				ZONETOOL_WARNING("Cannot read the pixels of image \"%s\"", asset->name);
				return nullptr;
			}

			if (remap_sky)
			{
				if (auto remapped = remap_octahedron_sky(asset, *pixels))
				{
					pixels = std::move(remapped);
				}
			}

			if (has_zero_occlusion(asset, *pixels))
			{
				if (auto fixed = fill_normal_occlusion(asset, *pixels))
				{
					pixels = std::move(fixed);
				}
			}

			store_average_color(asset, *pixels);

			auto first_level = get_first_level(asset);
			if (first_level)
			{
				if (auto trimmed = drop_levels(asset, *pixels, first_level))
				{
					pixels = std::move(trimmed);
				}
				else
				{
					ZONETOOL_WARNING("Cannot reduce the size of image \"%s\"", asset->name);
					first_level = 0;
				}
			}

			const auto is_3d = *map_type == zonetool::iw9::IMG_FLAG_MAPTYPE_3D;

			const auto result = allocator.allocate<zonetool::iw9::GfxImage>();
			result->name = image_name(asset->name);
			result->flags = convert_flags_with_map_type(asset->flags, *map_type);
			result->totalSize = static_cast<unsigned int>(pixels->size());
			result->unknown1C = asset->semanticSpecific.maxMipMap;
			result->width = static_cast<unsigned short>(std::max(1, asset->width >> first_level));
			result->height = static_cast<unsigned short>(std::max(1, asset->height >> first_level));
			result->depth = static_cast<unsigned short>(is_3d ? std::max(1, asset->depth >> first_level) : asset->depth);
			result->numElements = asset->numElements;
			result->format = *format;
			result->unknown2B = static_cast<char>((asset->semantic & 0xF) | (asset->category << 4));
			result->levelCount = static_cast<unsigned char>(std::max<std::uint32_t>(1, asset->levelCount) - first_level);
			if (result->levelCount <= 1)
			{
				result->flags = static_cast<zonetool::iw9::GfxImageFlags>(result->flags | zonetool::iw9::IMG_FLAG_NOMIPMAPS);
			}
			result->unknown2D = static_cast<char>(asset->unknown);

			if (asset->flags & IMG_DISK_FLAG_PACKED_ATLAS)
			{
				result->packedAtlasDataSize = asset->atlasInfo.packedAtlasDataSize;
				result->packedAtlasData = allocator.allocate_array<char>(asset->atlasInfo.packedAtlasDataSize);
				std::memcpy(result->packedAtlasData, asset->packedAtlasData, asset->atlasInfo.packedAtlasDataSize);
			}
			else
			{
				std::memcpy(&result->packedAtlasDataSize, &asset->atlasInfo, sizeof(result->packedAtlasDataSize));
			}

			result->pixels.residentData = allocator.allocate_array<char>(pixels->size());
			std::memcpy(result->pixels.residentData, pixels->data(), pixels->size());
			return result;
		}
	}

	std::optional<std::array<unsigned char, 4>> get_average_color(const GfxImage* asset)
	{
		const auto average = average_colors.find(asset->name);
		return average != average_colors.end() ? average->second : std::optional<std::array<unsigned char, 4>>{};
	}

	std::optional<unsigned char> convert_format(const GfxPixelFormat format)
	{
		switch (format)
		{
		case GFX_PF_R8: return zonetool::iw9::GFX_PF_R8;
		case GFX_PF_A8: return zonetool::iw9::GFX_PF_A8;
		case GFX_PF_L8: return zonetool::iw9::GFX_PF_L8;
		case GFX_PF_R8G8: return zonetool::iw9::GFX_PF_R8G8;
		case GFX_PF_L8A8: return zonetool::iw9::GFX_PF_L8A8;
		case GFX_PF_R8G8B8A8: return zonetool::iw9::GFX_PF_R8G8B8A8;
		case GFX_PF_R8G8B8A8_SRGB: return zonetool::iw9::GFX_PF_R8G8B8A8_SRGB;
		case GFX_PF_R8_SNORM: return zonetool::iw9::GFX_PF_R8_SNORM;
		case GFX_PF_R8G8_SNORM: return zonetool::iw9::GFX_PF_R8G8_SNORM;
		case GFX_PF_R16: return zonetool::iw9::GFX_PF_R16;
		case GFX_PF_R16G16: return zonetool::iw9::GFX_PF_R16G16;
		case GFX_PF_R16G16B16A16: return zonetool::iw9::GFX_PF_R16G16B16A16;
		case GFX_PF_R16_SNORM: return zonetool::iw9::GFX_PF_R16_SNORM;
		case GFX_PF_R16F: return zonetool::iw9::GFX_PF_R16F;
		case GFX_PF_R16G16F: return zonetool::iw9::GFX_PF_R16G16F;
		case GFX_PF_R16G16B16A16F: return zonetool::iw9::GFX_PF_R16G16B16A16F;
		case GFX_PF_R32F: return zonetool::iw9::GFX_PF_R32F;
		case GFX_PF_R32G32F: return zonetool::iw9::GFX_PF_R32G32F;
		case GFX_PF_R32G32B32A32F: return zonetool::iw9::GFX_PF_R32G32B32A32F;
		case GFX_PF_D16: return zonetool::iw9::GFX_PF_D16;
		case GFX_PF_D32F: return zonetool::iw9::GFX_PF_D32F;
		case GFX_PF_D32F_S8: return zonetool::iw9::GFX_PF_D32F_S8;
		case GFX_PF_R8_UINT: return zonetool::iw9::GFX_PF_R8_UINT;
		case GFX_PF_R16_UINT: return zonetool::iw9::GFX_PF_R16_UINT;
		case GFX_PF_R32_UINT: return zonetool::iw9::GFX_PF_R32_UINT;
		case GFX_PF_R32G32_UINT: return zonetool::iw9::GFX_PF_R32G32_UINT;
		case GFX_PF_R32G32B32A32_UINT: return zonetool::iw9::GFX_PF_R32G32B32A32_UINT;
		case GFX_PF_R10G10B10A2_UINT: return zonetool::iw9::GFX_PF_R10G10B10A2_UINT;
		case GFX_PF_R5G6B5: return zonetool::iw9::GFX_PF_R5G6B5;
		case GFX_PF_R10G10B10A2: return zonetool::iw9::GFX_PF_R10G10B10A2;
		case GFX_PF_R9G9B9E5_SHAREDEXP: return zonetool::iw9::GFX_PF_R9G9B9E5_SHAREDEXP;
		case GFX_PF_R11G11B10F: return zonetool::iw9::GFX_PF_R11G11B10F;
		case GFX_PF_BC1: return zonetool::iw9::GFX_PF_BC1;
		case GFX_PF_BC1_SRGB: return zonetool::iw9::GFX_PF_BC1_SRGB;
		case GFX_PF_BC2: return zonetool::iw9::GFX_PF_BC2;
		case GFX_PF_BC2_SRGB: return zonetool::iw9::GFX_PF_BC2_SRGB;
		case GFX_PF_BC3: return zonetool::iw9::GFX_PF_BC3;
		case GFX_PF_BC3_SRGB: return zonetool::iw9::GFX_PF_BC3_SRGB;
		case GFX_PF_BC4: return zonetool::iw9::GFX_PF_BC4;
		case GFX_PF_BC5: return zonetool::iw9::GFX_PF_BC5;
		case GFX_PF_BC5S: return zonetool::iw9::GFX_PF_BC5S;
		case GFX_PF_BC6H: return zonetool::iw9::GFX_PF_BC6H;
		case GFX_PF_BC6HS: return zonetool::iw9::GFX_PF_BC6HS;
		case GFX_PF_BC7: return zonetool::iw9::GFX_PF_BC7;
		case GFX_PF_BC7_SRGB: return zonetool::iw9::GFX_PF_BC7_SRGB;
		case GFX_PF_R8G8B8A8_SNORM: return zonetool::iw9::GFX_PF_R8G8B8A8_SNORM;
		default: return {};
		}
	}

	std::optional<zonetool::iw9::GfxImageFlags> convert_flags(const GfxImageFlags flags)
	{
		const auto map_type = convert_map_type(flags);
		if (!map_type)
		{
			return {};
		}

		return convert_flags_with_map_type(flags, *map_type);
	}

	zonetool::iw9::GfxImage* convert(const GfxImage* asset, utils::memory::allocator& allocator)
	{
		return convert_internal(asset, allocator, false);
	}

	void dump(GfxImage* asset)
	{
		if (!dumped_images.emplace(asset->name).second)
		{
			return;
		}

		utils::memory::allocator allocator;
		if (const auto converted = convert(asset, allocator))
		{
			zonetool::iw9::gfx_image::dump(converted);
			add_csv_row("image", zonetool::iw9::xhash_name(converted->name));
			if (std::string_view(asset->name).starts_with("compass_map_"))
			{
				material::dump_compass_material(asset);
			}
		}
	}

	void dump_octahedron_sky(GfxImage* asset)
	{
		if (!asset || !asset->name || !remapped_sky_images.emplace(asset->name).second)
		{
			return;
		}

		dumped_images.emplace(asset->name);
		utils::memory::allocator allocator;
		if (const auto converted = convert_internal(asset, allocator, true))
		{
			zonetool::iw9::gfx_image::dump(converted);
			add_csv_row("image", zonetool::iw9::xhash_name(converted->name));
		}
	}

	zonetool::iw9::GfxImage* dump_multiply_alpha(const GfxImage* asset, utils::memory::allocator& allocator)
	{
		if (!asset || !asset->name)
		{
			return nullptr;
		}

		const auto out_name = std::string(asset->name) + "_mul_alpha";
		const auto result = allocator.allocate<zonetool::iw9::GfxImage>();
		result->name = zonetool::iw9::xhash_named(out_name);
		if (!dumped_images.emplace(out_name).second)
		{
			return result;
		}

		const auto* loaded = static_cast<const GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, asset->name));
		const auto* source = loaded ? loaded : asset;
		const auto pixels = get_image_pixels(source);
		const auto src_format = get_dxgi_format(source->format);
		if (!pixels || !source->width || !source->height || src_format == DXGI_FORMAT_UNKNOWN)
		{
			ZONETOOL_WARNING("Cannot convert multiply decal image \"%s\"", asset->name);
			return nullptr;
		}

		std::size_t row_pitch{};
		std::size_t slice_pitch{};
		if (FAILED(DirectX::ComputePitch(src_format, source->width, source->height, row_pitch, slice_pitch))
			|| slice_pitch > pixels->size())
		{
			return nullptr;
		}

		const DirectX::Image mip0{
			source->width,
			source->height,
			src_format,
			row_pitch,
			slice_pitch,
			reinterpret_cast<std::uint8_t*>(const_cast<char*>(pixels->data())),
		};

		const auto srgb = DirectX::IsSRGB(src_format);
		const auto decode_format = srgb ? DXGI_FORMAT_R8G8B8A8_UNORM_SRGB : DXGI_FORMAT_R8G8B8A8_UNORM;
		DirectX::ScratchImage decoded;
		if (src_format != decode_format)
		{
			const auto hr = DirectX::IsCompressed(src_format)
				? DirectX::Decompress(mip0, decode_format, decoded)
				: DirectX::Convert(mip0, decode_format, DirectX::TEX_FILTER_DEFAULT, DirectX::TEX_THRESHOLD_DEFAULT, decoded);
			if (FAILED(hr))
			{
				return nullptr;
			}
		}

		DirectX::ScratchImage alpha_img;
		if (FAILED(alpha_img.Initialize2D(DXGI_FORMAT_R8G8B8A8_UNORM, source->width, source->height, 1, 1)))
		{
			return nullptr;
		}

		const auto* src_img = decoded.GetImageCount() ? decoded.GetImage(0, 0, 0) : &mip0;
		const auto* dst_img = alpha_img.GetImage(0, 0, 0);
		const auto to_linear = [srgb](const std::uint8_t v)
		{
			const auto c = v / 255.0f;
			return !srgb ? c : (c <= 0.04045f ? c / 12.92f : std::pow((c + 0.055f) / 1.055f, 2.4f));
		};

		for (std::size_t row = 0; row < source->height; row++)
		{
			for (std::size_t col = 0; col < source->width; col++)
			{
				const auto* s = src_img->pixels + row * src_img->rowPitch + col * 4;
				const auto lum = 0.2126f * to_linear(s[0]) + 0.7152f * to_linear(s[1]) + 0.0722f * to_linear(s[2]);
				const auto a = std::sqrt(std::clamp(1.0f - lum, 0.0f, 1.0f) * (s[3] / 255.0f));
				const auto byte_a = static_cast<std::uint8_t>(std::lround(a * 255.0f));
				std::memset(dst_img->pixels + row * dst_img->rowPitch + col * 4, byte_a, 4);
			}
		}

		DirectX::ScratchImage mip_chain;
		const DirectX::ScratchImage* to_compress = &alpha_img;
		if (source->levelCount > 1 && SUCCEEDED(DirectX::GenerateMipMaps(*dst_img, DirectX::TEX_FILTER_BOX | DirectX::TEX_FILTER_FORCE_NON_WIC, 0, mip_chain)))
		{
			to_compress = &mip_chain;
		}

		const auto compressed = image_compress::compress(*to_compress, DXGI_FORMAT_BC7_UNORM, DirectX::TEX_COMPRESS_DEFAULT);
		if (!compressed)
		{
			return nullptr;
		}

		std::string compressed_bytes;
		const auto level_count = static_cast<unsigned char>(compressed->GetMetadata().mipLevels);
		for (std::size_t level = 0; level < level_count; level++)
		{
			const auto* out = compressed->GetImage(level, 0, 0);
			if (!out)
			{
				return nullptr;
			}

			compressed_bytes.append(reinterpret_cast<const char*>(out->pixels), out->slicePitch);
			const auto padded = (out->slicePitch + 15) & ~static_cast<std::size_t>(15);
			compressed_bytes.append(padded - out->slicePitch, '\0');
		}

		utils::memory::allocator dump_alloc;
		zonetool::iw9::GfxImage* dump_img = dump_alloc.allocate<zonetool::iw9::GfxImage>();
		dump_img->name = result->name;
		dump_img->flags = level_count <= 1
			? static_cast<zonetool::iw9::GfxImageFlags>(zonetool::iw9::IMG_FLAG_MAPTYPE_2D | zonetool::iw9::IMG_FLAG_NOMIPMAPS)
			: zonetool::iw9::IMG_FLAG_MAPTYPE_2D;
		dump_img->totalSize = static_cast<unsigned int>(compressed_bytes.size());
		dump_img->width = source->width;
		dump_img->height = source->height;
		dump_img->depth = 1;
		dump_img->numElements = 1;
		dump_img->format = zonetool::iw9::GFX_PF_BC7;
		dump_img->unknown2B = static_cast<char>((zonetool::iw9::TS_2D & 0xF) | (zonetool::iw9::IMG_CATEGORY_LOAD_FROM_FILE << 4));
		dump_img->levelCount = level_count;
		dump_img->pixels.residentData = dump_alloc.allocate_array<char>(compressed_bytes.size());
		std::memcpy(dump_img->pixels.residentData, compressed_bytes.data(), compressed_bytes.size());

		zonetool::iw9::gfx_image::dump(dump_img);
		add_csv_row("image", zonetool::iw9::xhash_name(dump_img->name));
		return result;
	}

	std::pair<zonetool::iw9::GfxImage*, zonetool::iw9::GfxImage*> dump_additive_emissive_mask(const GfxImage* asset,
		utils::memory::allocator& allocator)
	{
		if (!asset || !asset->name)
		{
			return {};
		}

		const auto emissive_name = std::string(asset->name) + "_add_emissive";
		const auto mask_name = std::string(asset->name) + "_add_mask";
		const auto emissive_res = allocator.allocate<zonetool::iw9::GfxImage>();
		emissive_res->name = zonetool::iw9::xhash_named(emissive_name);
		const auto mask_res = allocator.allocate<zonetool::iw9::GfxImage>();
		mask_res->name = zonetool::iw9::xhash_named(mask_name);

		const auto need_emissive = dumped_images.emplace(emissive_name).second;
		const auto need_mask = dumped_images.emplace(mask_name).second;
		if (!need_emissive && !need_mask)
		{
			return {emissive_res, mask_res};
		}

		const auto* loaded = static_cast<const GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, asset->name));
		const auto* source = loaded ? loaded : asset;
		const auto pixels = get_image_pixels(source);
		const auto src_format = get_dxgi_format(source->format);
		if (!pixels || !source->width || !source->height || src_format == DXGI_FORMAT_UNKNOWN)
		{
			ZONETOOL_WARNING("Cannot convert additive light image \"%s\"", asset->name);
			return {};
		}

		std::size_t row_pitch{};
		std::size_t slice_pitch{};
		if (FAILED(DirectX::ComputePitch(src_format, source->width, source->height, row_pitch, slice_pitch))
			|| slice_pitch > pixels->size())
		{
			return {};
		}

		const DirectX::Image mip0{
			source->width,
			source->height,
			src_format,
			row_pitch,
			slice_pitch,
			reinterpret_cast<std::uint8_t*>(const_cast<char*>(pixels->data())),
		};

		const auto srgb = DirectX::IsSRGB(src_format);
		const auto decode_format = srgb ? DXGI_FORMAT_R8G8B8A8_UNORM_SRGB : DXGI_FORMAT_R8G8B8A8_UNORM;
		DirectX::ScratchImage decoded;
		if (src_format != decode_format)
		{
			const auto hr = DirectX::IsCompressed(src_format)
				? DirectX::Decompress(mip0, decode_format, decoded)
				: DirectX::Convert(mip0, decode_format, DirectX::TEX_FILTER_DEFAULT, DirectX::TEX_THRESHOLD_DEFAULT, decoded);
			if (FAILED(hr))
			{
				return {};
			}
		}

		const auto* src_img = decoded.GetImageCount() ? decoded.GetImage(0, 0, 0) : &mip0;
		const auto to_linear = [srgb](const std::uint8_t v)
		{
			const auto c = v / 255.0f;
			return !srgb ? c : (c <= 0.04045f ? c / 12.92f : std::pow((c + 0.055f) / 1.055f, 2.4f));
		};
		const auto linear_to_srgb_byte = [](const float v)
		{
			const auto c = std::clamp(v, 0.0f, 1.0f);
			const auto s = c <= 0.0031308f ? c * 12.92f : 1.055f * std::pow(c, 1.0f / 2.4f) - 0.055f;
			return static_cast<std::uint8_t>(std::lround(std::clamp(s, 0.0f, 1.0f) * 255.0f));
		};

		double sum_rgb[3]{};
		for (std::size_t row = 0; row < source->height; row++)
		{
			for (std::size_t col = 0; col < source->width; col++)
			{
				const auto* s = src_img->pixels + row * src_img->rowPitch + col * 4;
				const auto r = to_linear(s[0]);
				const auto g = to_linear(s[1]);
				const auto b = to_linear(s[2]);
				if (std::max({r, g, b}) > 1e-4f)
				{
					sum_rgb[0] += r;
					sum_rgb[1] += g;
					sum_rgb[2] += b;
				}
			}
		}

		const auto max_sum = std::max({sum_rgb[0], sum_rgb[1], sum_rgb[2]});
		const std::array<float, 3> fallback_rgb = max_sum > 0.0
			? std::array<float, 3>{static_cast<float>(sum_rgb[0] / max_sum), static_cast<float>(sum_rgb[1] / max_sum), static_cast<float>(sum_rgb[2] / max_sum)}
			: std::array<float, 3>{1.0f, 1.0f, 1.0f};

		DirectX::ScratchImage emissive_img;
		DirectX::ScratchImage mask_img;
		if (FAILED(emissive_img.Initialize2D(DXGI_FORMAT_R8G8B8A8_UNORM_SRGB, source->width, source->height, 1, 1))
			|| FAILED(mask_img.Initialize2D(DXGI_FORMAT_R8G8B8A8_UNORM, source->width, source->height, 1, 1)))
		{
			return {};
		}

		const auto* dst_emissive = emissive_img.GetImage(0, 0, 0);
		const auto* dst_mask = mask_img.GetImage(0, 0, 0);
		for (std::size_t row = 0; row < source->height; row++)
		{
			for (std::size_t col = 0; col < source->width; col++)
			{
				const auto* s = src_img->pixels + row * src_img->rowPitch + col * 4;
				const auto r = to_linear(s[0]);
				const auto g = to_linear(s[1]);
				const auto b = to_linear(s[2]);
				const auto m = std::clamp(std::max({r, g, b}), 0.0f, 1.0f);
				const auto byte_m = static_cast<std::uint8_t>(std::lround(m * 255.0f));
				std::memset(dst_mask->pixels + row * dst_mask->rowPitch + col * 4, byte_m, 4);

				auto* e = dst_emissive->pixels + row * dst_emissive->rowPitch + col * 4;
				if (m > 1e-4f)
				{
					e[0] = linear_to_srgb_byte(r / m);
					e[1] = linear_to_srgb_byte(g / m);
					e[2] = linear_to_srgb_byte(b / m);
				}
				else
				{
					e[0] = linear_to_srgb_byte(fallback_rgb[0]);
					e[1] = linear_to_srgb_byte(fallback_rgb[1]);
					e[2] = linear_to_srgb_byte(fallback_rgb[2]);
				}
				e[3] = 255;
			}
		}

		const auto dump_derived = [&](DirectX::ScratchImage& img, const DXGI_FORMAT bc_format, const zonetool::iw9::GfxPixelFormat iw9_format,
			const zonetool::iw9::XHash out_hash, const bool is_srgb)
		{
			DirectX::ScratchImage mip_chain;
			const DirectX::ScratchImage* to_compress = &img;
			if (source->levelCount > 1 && (source->width > 1 || source->height > 1)
				&& SUCCEEDED(DirectX::GenerateMipMaps(*img.GetImage(0, 0, 0), DirectX::TEX_FILTER_BOX | DirectX::TEX_FILTER_FORCE_NON_WIC, 0, mip_chain)))
			{
				to_compress = &mip_chain;
			}

			const auto compressed = image_compress::compress(*to_compress, bc_format, DirectX::TEX_COMPRESS_DEFAULT);
			if (!compressed)
			{
				return false;
			}

			std::string compressed_bytes;
			const auto level_count = static_cast<unsigned char>(compressed->GetMetadata().mipLevels);
			for (std::size_t level = 0; level < level_count; level++)
			{
				const auto* out = compressed->GetImage(level, 0, 0);
				if (!out)
				{
					return false;
				}

				compressed_bytes.append(reinterpret_cast<const char*>(out->pixels), out->slicePitch);
				const auto padded = (out->slicePitch + 15) & ~static_cast<std::size_t>(15);
				compressed_bytes.append(padded - out->slicePitch, '\0');
			}

			utils::memory::allocator dump_alloc;
			const auto dump_img = dump_alloc.allocate<zonetool::iw9::GfxImage>();
			dump_img->name = out_hash;
			auto flags = static_cast<unsigned int>(zonetool::iw9::IMG_FLAG_MAPTYPE_2D);
			if (level_count <= 1)
			{
				flags |= zonetool::iw9::IMG_FLAG_NOMIPMAPS;
			}
			if (is_srgb)
			{
				flags |= zonetool::iw9::IMG_FLAG_GAMMA_SRGB;
			}
			dump_img->flags = static_cast<zonetool::iw9::GfxImageFlags>(flags);
			dump_img->totalSize = static_cast<unsigned int>(compressed_bytes.size());
			dump_img->width = source->width;
			dump_img->height = source->height;
			dump_img->depth = 1;
			dump_img->numElements = 1;
			dump_img->format = static_cast<unsigned char>(iw9_format);
			dump_img->unknown2B = static_cast<char>((zonetool::iw9::TS_2D & 0xF) | (zonetool::iw9::IMG_CATEGORY_LOAD_FROM_FILE << 4));
			dump_img->levelCount = level_count;
			dump_img->pixels.residentData = dump_alloc.allocate_array<char>(compressed_bytes.size());
			std::memcpy(dump_img->pixels.residentData, compressed_bytes.data(), compressed_bytes.size());

			zonetool::iw9::gfx_image::dump(dump_img);
			add_csv_row("image", zonetool::iw9::xhash_name(dump_img->name));
			return true;
		};

		if (need_emissive && !dump_derived(emissive_img, DXGI_FORMAT_BC7_UNORM_SRGB, zonetool::iw9::GFX_PF_BC7_SRGB, emissive_res->name, true))
		{
			return {};
		}

		if (need_mask && !dump_derived(mask_img, DXGI_FORMAT_BC7_UNORM, zonetool::iw9::GFX_PF_BC7, mask_res->name, false))
		{
			return {};
		}

		return {emissive_res, mask_res};
	}
}
