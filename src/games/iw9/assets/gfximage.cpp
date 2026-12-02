#include <std_include.hpp>
#include "gfximage.hpp"
#include "../xpak.hpp"

#include <DirectXTex.h>

#include <utils/flags.hpp>

namespace zonetool::iw9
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
					offset += (size + 15) & ~static_cast<std::size_t>(15);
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

				const auto padded_size = (slice_pitch + 15) & ~static_cast<std::size_t>(15);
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

		struct image_pixels
		{
			std::string pixels;
			std::uint32_t top_level;
		};

		std::optional<image_pixels> get_image_pixels(const GfxImage* image, const DXGI_FORMAT format)
		{
			const auto level_count = std::max<std::uint32_t>(1, image->levelCount);
			std::vector<std::vector<std::string_view>> levels(get_item_count(image), std::vector<std::string_view>(level_count));
			std::vector<std::string> parts(image->streamedPartCount);
			auto top_level = 0u;

			if (!(image->flags & IMG_FLAG_STREAMED))
			{
				if (!image->pixels.residentData
					|| !split_levels(image, format, std::string_view(image->pixels.residentData, image->totalSize), 0, level_count, levels))
				{
					return {};
				}
			}
			else
			{
				if (!image->streams || parts.empty())
				{
					return {};
				}

				auto end_level = level_count;
				for (auto i = 0u; i < parts.size(); i++)
				{
					const auto& stream = image->streams[i];
					const auto first_level = find_stream_level(image, stream);
					if (!first_level)
					{
						return {};
					}

					auto part = stream.key ? xpak::read(stream.key) : get_fallback_slice(image, format);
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

				top_level = end_level;
			}

			image_pixels result{{}, top_level};
			for (const auto& item : levels)
			{
				for (auto level = top_level; level < level_count; level++)
				{
					result.pixels.append(item[level]);
				}
			}

			return result;
		}

		void dump_dds(const GfxImage* image)
		{
			const auto name = xhash_name(image->name);
			const auto format = get_dxgi_format(image->format);
			if (format == DXGI_FORMAT_UNKNOWN)
			{
				ZONETOOL_WARNING("Image \"%s\" has the unknown format %d", name.data(), image->format);
				return;
			}

			const auto pixels = get_image_pixels(image, format);
			if (!pixels)
			{
				ZONETOOL_WARNING("Cannot find the pixels of image \"%s\"", name.data());
				return;
			}

			const auto top_level = pixels->top_level;
			if (top_level)
			{
				ZONETOOL_WARNING("Image \"%s\" has no local data for its %u largest levels", name.data(), top_level);
			}

			DirectX::TexMetadata metadata{};
			metadata.width = std::max(1, image->width >> top_level);
			metadata.height = std::max(1, image->height >> top_level);
			metadata.depth = is_3d_image(image) ? std::max(1, image->depth >> top_level) : 1;
			metadata.arraySize = get_item_count(image);
			metadata.mipLevels = std::max<std::size_t>(1, image->levelCount) - top_level;
			metadata.format = format;
			metadata.dimension = is_3d_image(image) ? DirectX::TEX_DIMENSION_TEXTURE3D : DirectX::TEX_DIMENSION_TEXTURE2D;

			DirectX::ScratchImage scratch;
			if (FAILED(scratch.Initialize(metadata)) || scratch.GetPixelsSize() != pixels->pixels.size())
			{
				ZONETOOL_WARNING("Cannot create the DDS of image \"%s\"", name.data());
				return;
			}

			std::memcpy(scratch.GetPixels(), pixels->pixels.data(), pixels->pixels.size());

			const std::filesystem::path path = filesystem::get_dump_path() + "images\\" + name + ".dds";
			std::filesystem::create_directories(path.parent_path());
			if (FAILED(DirectX::SaveToDDSFile(scratch.GetImages(), scratch.GetImageCount(), metadata, DirectX::DDS_FLAGS_NONE, path.wstring().data())))
			{
				ZONETOOL_WARNING("Cannot write \"%s\"", path.string().data());
			}
		}

		GfxImageFallbackData* shared_fallback_data(GfxImageFallbackData* data, const zone_memory* mem)
		{
			static const zone_memory* owner;
			static std::unordered_map<std::string, GfxImageFallbackData*> shared;
			if (owner != mem)
			{
				owner = mem;
				shared.clear();
			}

			auto header = *data;
			header.pixels = nullptr;
			std::string key(reinterpret_cast<const char*>(&header), sizeof(header));
			if (data->pixels)
			{
				key.append(data->pixels, data->size);
			}

			return shared.try_emplace(std::move(key), data).first->second;
		}

		template <typename Walk>
		void walk_image(Walk walk, GfxImage& asset)
		{
			walk.array(asset.packedAtlasData, asset.flags & IMG_FLAG_PACKED_ATLAS ? asset.packedAtlasDataSize : 0, 0);
			walk.array(asset.streams, asset.streamedPartCount, 7);
			if (const auto fallback = walk.array(asset.fallback, 1, 7))
			{
				if (const auto data = walk.array(fallback->data, 1, 7))
				{
					walk.array(data->pixels, data->size, 15);
				}
			}

			if (!(asset.flags & IMG_FLAG_STREAMED))
			{
				walk.push_stream(XFILE_BLOCK_TEMP);
				walk.array(asset.pixels.residentData, asset.totalSize, 15);
				walk.keep_temp(asset.pixels.residentData, asset.totalSize);
				walk.pop_stream();
			}
		}
	}

	void gfx_image::read(zone_reader& reader, GfxImage* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		walk_image(read_walk{reader}, *asset);
		reader.pop_stream();
	}

	void gfx_image::write(zone_base* zone, zone_buffer* buf)
	{
		auto* data = this->asset_;
		auto* dest = buf->write(data);

		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		walk_image(write_walk{zone, buf}, *dest);
		buf->pop_stream();
	}

	void gfx_image::dump(GfxImage* asset)
	{
		if (utils::flags::has_flag("dds") && (!(asset->flags & IMG_FLAG_STREAMED) || utils::flags::has_flag("dump_streamed_image")))
		{
			dump_dds(asset);
		}

		assetmanager::dumper dump;
		if (!dump.open("images\\"s + xhash_name(asset->name) + ".gfximageb"))
		{
			return;
		}

		dump.dump_single(asset);
		walk_image(dump_walk{dump}, *asset);
		dump.close();
	}

	GfxImage* gfx_image::parse(const std::string& name, zone_memory* mem)
	{
		assetmanager::reader read(mem);
		if (!read.open("images\\"s + name + ".gfximageb"))
		{
			return nullptr;
		}

		auto* asset = read.read_single<GfxImage>();
		asset->name = parsed_asset_hash(asset->name, name);
		walk_image(parse_walk{read}, *asset);
		read.close();

		if (asset->flags & IMG_FLAG_STREAMED)
		{
			for (auto i = 0u; i < asset->streamedPartCount; i++)
			{
				xpak::add_build_entry(asset->streams[i].key);
			}
		}

		if (asset->fallback && asset->fallback->data)
		{
			asset->fallback->data = shared_fallback_data(asset->fallback->data, mem);
		}
		return asset;
	}

	void gfx_image::init(const std::string& name, zone_memory* mem)
	{
		this->name_ = name;

		if (this->referenced())
		{
			this->asset_ = mem->allocate<GfxImage>();
			this->asset_->name = xhash_reference(name.substr(1));
			return;
		}

		this->asset_ = this->parse(name, mem);
	}

	void gfx_image::load_depending(zone_base*)
	{
	}

	std::string gfx_image::name()
	{
		return this->name_;
	}

	std::int32_t gfx_image::type()
	{
		return ASSET_TYPE_IMAGE;
	}
}
