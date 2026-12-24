#include <std_include.hpp>

#include "../include.hpp"
#include "gfximage.hpp"

#include <iw7/assets/gfximage.hpp>

#include <formats/image_compress.hpp>
#include <io/output_cache.hpp>
#include <utils/io.hpp>

namespace zonetool::iw7::converter::h1::gfximage
{
	namespace
	{
		namespace target = zonetool::h1;

		std::unordered_set<std::string> dumped_images;

		std::string clean_name(std::string name)
		{
			std::ranges::replace(name, '*', '_');
			return name;
		}

		std::size_t count_levels(const DXGI_FORMAT format, std::size_t width, std::size_t height, const std::size_t size)
		{
			std::size_t total = 0;
			for (std::size_t level = 1;; level++)
			{
				std::size_t row_pitch, slice_pitch;
				if (FAILED(DirectX::ComputePitch(format, width, height, row_pitch, slice_pitch)))
				{
					return 0;
				}

				total += slice_pitch;
				if (total >= size)
				{
					return total == size ? level : 0;
				}

				if (width == 1 && height == 1)
				{
					return 0;
				}

				width = std::max<std::size_t>(1, width / 2);
				height = std::max<std::size_t>(1, height / 2);
			}
		}

		std::optional<DirectX::ScratchImage> load_pixels(const DXGI_FORMAT format, const std::size_t width, const std::size_t height,
			const std::size_t level_count, const std::size_t cube_count, const std::string_view pixels)
		{
			DirectX::ScratchImage image;
			const auto result = cube_count
				? image.InitializeCube(DirectX::MakeLinear(format), width, height, cube_count, level_count)
				: image.Initialize2D(DirectX::MakeLinear(format), width, height, 1, level_count);
			if (FAILED(result) || image.GetPixelsSize() != pixels.size())
			{
				return {};
			}

			std::memcpy(image.GetPixels(), pixels.data(), pixels.size());
			return image;
		}

		const GfxImage* find_loaded(const GfxImage* asset)
		{
			const auto loaded = static_cast<const GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, asset->name));
			return loaded ? loaded : asset;
		}

		bool has_pixels(const GfxImage* asset)
		{
			return asset->pixelData || asset->streamed;
		}

		std::optional<DirectX::ScratchImage> load_source(const GfxImage* asset)
		{
			const auto cube = asset->mapType == MAPTYPE_CUBE || asset->mapType == MAPTYPE_CUBE_ARRAY;
			if ((asset->mapType != MAPTYPE_2D && !cube) || asset->depth > 1 || (!cube && asset->numElements > 1))
			{
				return {};
			}

			const auto cube_count = cube ? std::max<unsigned int>(1, asset->numElements) : 0u;
			const auto face_count = cube ? 6u * cube_count : 1u;
			const auto format = static_cast<DXGI_FORMAT>(asset->imageFormat);
			if (!asset->streamed)
			{
				if (!asset->pixelData)
				{
					return {};
				}

				return load_pixels(format, asset->width, asset->height, asset->levelCount, cube_count,
					{reinterpret_cast<const char*>(asset->pixelData), asset->dataLen1});
			}

			std::array<unsigned int, 4> streams{0, 1, 2, 3};
			std::ranges::sort(streams, std::greater{}, [&](const unsigned int i) { return asset->streams[i].width; });
			for (const auto stream : streams)
			{
				const auto& data = asset->streams[stream];
				if (!data.width)
				{
					continue;
				}

				const auto pixels = read_streamed_image_pixels(asset, stream);
				const auto levels = pixels && pixels->size() % face_count == 0
					? count_levels(format, data.width, data.height, pixels->size() / face_count)
					: 0;
				if (levels)
				{
					return load_pixels(format, data.width, data.height, levels, cube_count, *pixels);
				}
			}

			return {};
		}

		float srgb_to_linear(const float srgb)
		{
			return srgb <= 0.04045f ? srgb / 12.92f : std::pow((srgb + 0.055f) / 1.055f, 2.4f);
		}

		float linear_to_srgb(const float linear)
		{
			return linear <= 0.0031308f ? linear * 12.92f : 1.055f * std::pow(linear, 1.0f / 2.4f) - 0.055f;
		}

		const float* sample(const DirectX::Image& image, const std::size_t x, const std::size_t y, const std::size_t width, const std::size_t height)
		{
			const auto sx = std::min(image.width - 1, x * image.width / width);
			const auto sy = std::min(image.height - 1, y * image.height / height);
			return reinterpret_cast<const float*>(image.pixels + sy * image.rowPitch) + sx * 4;
		}

		std::uint64_t get_fingerprint(const std::string_view kind, const std::initializer_list<const GfxImage*> sources)
		{
			fingerprint result;
			result.add("iw7_h1_image_7").add(kind);
			for (const auto* source : sources)
			{
				if (!source)
				{
					result.add_value(0);
					continue;
				}

				const auto* image = find_loaded(source);
				result.add(image->name).add_value(image->imageFormat).add_value(image->flags).add_value(image->mapType).add_value(image->width)
					.add_value(image->height).add_value(image->depth).add_value(image->numElements).add_value(image->levelCount)
					.add_value(image->streamed).add_value(image->dataLen1).add_value(image->streams);
				if (image->pixelData)
				{
					result.add({reinterpret_cast<const char*>(image->pixelData), static_cast<std::size_t>(image->dataLen1)});
				}

				if (image->streamed)
				{
					for (const auto& file : get_image_stream_files(image))
					{
						result.add_value(file.offset).add_value(file.offsetEnd).add_file_stamp(get_imagefile_path(file.fileIndex));
					}
				}
			}

			return result.value();
		}

		void dump_header(const std::string& path, target::GfxImage* image)
		{
			assetmanager::dumper write;
			if (!write.open(path))
			{
				return;
			}

			write.dump_single(image);
			write.dump_string(image->name);
			if (image->pixelData)
			{
				write.dump_array(image->pixelData, image->dataLen1);
			}

			write.close();
		}

		std::string image_path(const std::string& name, const bool streamed)
		{
			return std::format("{}\\{}.h1Image", streamed ? "streamed_images" : "images", clean_name(name));
		}

		void register_image(const std::string& name)
		{
			if (dumped_images.insert(name).second)
			{
				add_csv_row("image", name);
			}
		}

		std::optional<std::string> dump_cached(const std::string& name, const std::uint64_t fingerprint, const std::function<bool()>& convert)
		{
			if (dumped_images.contains(name))
			{
				return name;
			}

			for (const auto streamed : {false, true})
			{
				const auto output = filesystem::get_dump_path() + image_path(name, streamed);
				if (is_dump_current(output, fingerprint))
				{
					register_image(name);
					return name;
				}
			}

			if (!convert())
			{
				return {};
			}

			for (const auto streamed : {false, true})
			{
				const auto output = filesystem::get_dump_path() + image_path(name, streamed);
				if (utils::io::file_exists(output))
				{
					update_dump_cache(output, fingerprint);
				}
			}

			register_image(name);
			return name;
		}

		bool is_loadable(const DXGI_FORMAT format) // Image_GetCardMemoryAmountForMipLevel
		{
			switch (format)
			{
			case DXGI_FORMAT_R32G32B32A32_FLOAT:
			case DXGI_FORMAT_R16G16B16A16_FLOAT:
			case DXGI_FORMAT_R16G16B16A16_UNORM:
			case DXGI_FORMAT_R32G32_FLOAT:
			case DXGI_FORMAT_R10G10B10A2_UNORM:
			case DXGI_FORMAT_R11G11B10_FLOAT:
			case DXGI_FORMAT_R8G8B8A8_UNORM:
			case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB:
			case DXGI_FORMAT_R16G16_FLOAT:
			case DXGI_FORMAT_R16G16_SNORM:
			case DXGI_FORMAT_R32_FLOAT:
			case DXGI_FORMAT_R8G8_UNORM:
			case DXGI_FORMAT_R8G8_SNORM:
			case DXGI_FORMAT_R16_FLOAT:
			case DXGI_FORMAT_R16_UNORM:
			case DXGI_FORMAT_R8_UNORM:
			case DXGI_FORMAT_A8_UNORM:
			case DXGI_FORMAT_BC1_UNORM:
			case DXGI_FORMAT_BC2_UNORM:
			case DXGI_FORMAT_BC3_UNORM:
			case DXGI_FORMAT_BC4_UNORM:
			case DXGI_FORMAT_BC5_UNORM:
			case DXGI_FORMAT_BC5_SNORM:
			case DXGI_FORMAT_BC6H_UF16:
			case DXGI_FORMAT_BC6H_SF16:
			case DXGI_FORMAT_BC7_UNORM:
			case DXGI_FORMAT_BC7_UNORM_SRGB:
				return true;
			default:
				return false;
			}
		}

		target::GfxImage make_image(const std::string& name, const DirectX::TexMetadata& metadata, const target::MapType map_type)
		{
			target::GfxImage image{};
			image.imageFormat = metadata.format;
			image.mapType = map_type;
			image.semantic = target::TS_2D;
			image.category = target::IMG_CATEGORY_LOAD_FROM_FILE;
			image.width = static_cast<unsigned short>(metadata.width);
			image.height = static_cast<unsigned short>(metadata.height);
			image.depth = static_cast<unsigned short>(metadata.depth);
			image.numElements = static_cast<unsigned short>(map_type == target::MAPTYPE_ARRAY ? metadata.arraySize : 1);
			image.levelCount = static_cast<unsigned char>(metadata.mipLevels);
			image.flags = metadata.mipLevels > 1 ? 0 : target::IMAGE_FLAG_NOMIPMAPS;
			image.name = name.data();
			return image;
		}

		bool repeat_slice(const DirectX::ScratchImage& texture, DirectX::ScratchImage& result)
		{
			const auto& metadata = texture.GetMetadata();
			if (FAILED(result.Initialize2D(metadata.format, metadata.width, metadata.height, 2, metadata.mipLevels)))
			{
				return false;
			}

			std::memcpy(result.GetPixels(), texture.GetPixels(), texture.GetPixelsSize());
			std::memcpy(result.GetPixels() + texture.GetPixelsSize(), texture.GetPixels(), texture.GetPixelsSize());
			return true;
		}

		bool write_chain(const std::string& name, const DirectX::ScratchImage& chain, const target::IMG_TS semantic,
			const target::IMG_CATEGORY category = target::IMG_CATEGORY_LOAD_FROM_FILE)
		{
			const auto& metadata = chain.GetMetadata();
			const auto cube = metadata.IsCubemap();

			target::GfxImage image{};
			image.imageFormat = metadata.format;
			image.mapType = cube ? target::MAPTYPE_CUBE : target::MAPTYPE_2D;
			image.semantic = semantic;
			image.category = category;
			image.width = static_cast<unsigned short>(metadata.width);
			image.height = static_cast<unsigned short>(metadata.height);
			image.depth = 1;
			image.numElements = 1;
			image.levelCount = static_cast<unsigned char>(metadata.mipLevels);
			image.name = name.data();
			if (metadata.mipLevels == 1)
			{
				image.flags = 2; // no picmip (sub_1405DCED0)
			}

			const auto whole_blocks = !DirectX::IsCompressed(metadata.format) || (metadata.width % 32 == 0 && metadata.height % 32 == 0); // each of the 4 streams
			const auto streamed = !cube && category == target::IMG_CATEGORY_LOAD_FROM_FILE && std::max(metadata.width, metadata.height) >= 512
				&& metadata.mipLevels >= 4 && whole_blocks;
			if (!streamed)
			{
				image.dataLen1 = static_cast<unsigned int>(chain.GetPixelsSize());
				image.dataLen2 = image.dataLen1;
				image.pixelData = chain.GetPixels();
				dump_header(image_path(name, false), &image);
				return true;
			}

			image.streamed = 1;
			image.width = 1;
			image.height = 1;
			image.levelCount = 1;
			std::size_t tail_size{};
			for (auto mip = 0u; mip < metadata.mipLevels; mip++)
			{
				tail_size += chain.GetImage(mip, 0, 0)->slicePitch;
			}

			for (auto level = 0u; level < 4; level++)
			{
				std::string blob;
				const auto last_mip = level == 3 ? metadata.mipLevels : level + 1;
				for (auto mip = level; mip < last_mip; mip++)
				{
					const auto* source = chain.GetImage(mip, 0, 0);
					blob.append(reinterpret_cast<const char*>(source->pixels), source->slicePitch);
				}

				auto& stream = image.streams[3 - level];
				stream.width = static_cast<unsigned short>(std::max<std::size_t>(1, metadata.width >> level));
				stream.height = static_cast<unsigned short>(std::max<std::size_t>(1, metadata.height >> level));
				stream.levelCountAndSize.pixelSize = static_cast<int>(tail_size);
				tail_size -= chain.GetImage(level, 0, 0)->slicePitch;
				stream.levelCountAndSize.levelCount = static_cast<int>(metadata.mipLevels - level);
				utils::io::write_file(std::format("{}streamed_images\\{}_stream{}.pixels", filesystem::get_dump_path(), clean_name(name), 3 - level), blob, false);
			}

			image.dataLen2 = image.streams[3].levelCountAndSize.pixelSize;
			dump_header(image_path(name, true), &image);
			return true;
		}

		bool write_rgba(const std::string& name, const DirectX::ScratchImage& rgba, const DXGI_FORMAT format, const target::IMG_TS semantic)
		{
			const auto& metadata = rgba.GetMetadata();
			if (DirectX::IsCompressed(format) && (metadata.width % 4 || metadata.height % 4))
			{
				DirectX::ScratchImage blocks;
				if (FAILED(DirectX::Resize(rgba.GetImages(), rgba.GetImageCount(), metadata, (metadata.width + 3) / 4 * 4, (metadata.height + 3) / 4 * 4,
					DirectX::TEX_FILTER_LINEAR | DirectX::TEX_FILTER_FORCE_NON_WIC, blocks)))
				{
					ZONETOOL_WARNING("Cannot resize image \"%s\"", name.data());
					return false;
				}

				return write_rgba(name, blocks, format, semantic);
			}

			DirectX::ScratchImage mips;
			if (metadata.width == 1 && metadata.height == 1)
			{
				if (FAILED(mips.InitializeFromImage(*rgba.GetImage(0, 0, 0))))
				{
					return false;
				}
			}
			else if (FAILED(DirectX::GenerateMipMaps(rgba.GetImages(), rgba.GetImageCount(), metadata, DirectX::TEX_FILTER_FORCE_NON_WIC, 0, mips)))
			{
				ZONETOOL_WARNING("Cannot make the mip levels of image \"%s\"", name.data());
				return false;
			}

			if (!DirectX::IsCompressed(format))
			{
				DirectX::ScratchImage result;
				if (FAILED(DirectX::Convert(mips.GetImages(), mips.GetImageCount(), mips.GetMetadata(), format, DirectX::TEX_FILTER_DEFAULT,
					DirectX::TEX_THRESHOLD_DEFAULT, result)))
				{
					ZONETOOL_WARNING("Cannot convert image \"%s\"", name.data());
					return false;
				}

				return write_chain(name, result, semantic);
			}

			const auto result = image_compress::compress(mips, format, DirectX::TEX_COMPRESS_DEFAULT);
			if (!result)
			{
				ZONETOOL_WARNING("Cannot compress image \"%s\"", name.data());
				return false;
			}

			return write_chain(name, *result, semantic);
		}

		std::optional<DirectX::ScratchImage> make_rgba(const std::size_t width, const std::size_t height,
			const std::function<void(std::size_t, std::size_t, float*)>& texel)
		{
			DirectX::ScratchImage image;
			if (FAILED(image.Initialize2D(DXGI_FORMAT_R32G32B32A32_FLOAT, width, height, 1, 1)))
			{
				return {};
			}

			const auto& target = *image.GetImage(0, 0, 0);
			for (auto y = 0u; y < height; y++)
			{
				auto* row = reinterpret_cast<float*>(target.pixels + y * target.rowPitch);
				for (auto x = 0u; x < width; x++)
				{
					texel(x, y, row + x * 4);
				}
			}

			return image;
		}

		bool has_alpha(const DirectX::ScratchImage& rgba)
		{
			const auto& image = *rgba.GetImage(0, 0, 0);
			for (auto y = 0u; y < image.height; y++)
			{
				const auto* row = reinterpret_cast<const float*>(image.pixels + y * image.rowPitch);
				for (auto x = 0u; x < image.width; x++)
				{
					if (row[x * 4 + 3] < 254.5f / 255.0f)
					{
						return true;
					}
				}
			}

			return false;
		}

		void decode_normal(const float* source, float* normal)
		{
			const auto u = source[1] * 2.0f - 1.0f;
			const auto v = source[3] * 2.0f - 1.0f;
			const auto x = (u + v) * 0.5f;
			const auto y = (u - v) * 0.5f;
			const auto z = std::max(0.0f, 1.0f - std::fabs(x) - std::fabs(y));
			const auto length = std::max(std::sqrt(x * x + y * y + z * z), 1e-6f);
			normal[0] = x / length;
			normal[1] = y / length;
			normal[2] = z / length;
		}

		float convert_gloss(const float iw7_gloss)
		{
			return std::clamp(1.0f - std::sqrt(std::max(0.0f, 1.0f - iw7_gloss)), 0.0f, 1.0f);
		}

		float metalness(const float packed_specular)
		{
			return packed_specular >= 0.1f ? std::min((packed_specular - 0.1f) / 0.9f, 1.0f) : 0.0f;
		}

		bool is_packed(const GfxImage* asset)
		{
			return asset->semantic == TS_COLOR_SPECULAR_MAP || asset->semantic == TS_NORMAL_OCCLUSSION_GLOSS_MAP
				|| asset->semantic == TS_ALPHA_REVEAL_THICKNESS_MAP;
		}

		bool copy_image(const GfxImage* asset, const std::string& name)
		{
			target::GfxImage image{};
			image.imageFormat = static_cast<DXGI_FORMAT>(asset->imageFormat);
			image.mapType = asset->mapType == MAPTYPE_CUBE_ARRAY ? target::MAPTYPE_CUBE : static_cast<target::MapType>(asset->mapType);
			image.semantic = convert_semantic(asset->semantic);
			image.category = target::IMG_CATEGORY_LOAD_FROM_FILE;
			image.width = asset->width;
			image.height = asset->height;
			image.depth = asset->depth;
			image.numElements = asset->numElements;
			image.levelCount = asset->levelCount;
			image.flags = asset->flags & IMG_DISK_FLAG_NOPICMIP ? target::IMAGE_FLAG_NOMIPMAPS : 0;
			image.name = name.data();

			static_assert(sizeof(image.streams) == sizeof(asset->streams));
			std::memcpy(image.streams, asset->streams, sizeof(image.streams));

			if (!asset->streamed)
			{
				if (!asset->pixelData)
				{
					return false;
				}

				image.dataLen1 = asset->dataLen1;
				image.dataLen2 = asset->dataLen1;
				image.pixelData = asset->pixelData;
				dump_header(image_path(name, false), &image);
				return true;
			}

			auto found = false;
			for (auto i = 0u; i < std::size(asset->streams); i++)
			{
				if (!asset->streams[i].width)
				{
					continue;
				}

				const auto pixels = read_streamed_image_pixels(asset, i);
				if (!pixels)
				{
					ZONETOOL_WARNING("Stream %u of image \"%s\" is not in the image files", i, asset->name);
					image.streams[i] = {};
					continue;
				}

				found = true;
				image.dataLen2 = asset->streams[i].levelCountAndSize.pixelSize;
				utils::io::write_file(std::format("{}streamed_images\\{}_stream{}.pixels", filesystem::get_dump_path(), clean_name(name), i), *pixels, false);
			}

			if (!found)
			{
				return false;
			}

			image.streamed = 1;
			dump_header(image_path(name, true), &image);
			return true;
		}

		bool convert_image(const GfxImage* asset, const std::string& name)
		{
			const auto rgba = read_rgba(asset);
			if (!rgba)
			{
				return false;
			}

			const auto format = static_cast<DXGI_FORMAT>(asset->imageFormat);
			if (DirectX::FormatDataType(format) == DirectX::FORMAT_TYPE_FLOAT)
			{
				DirectX::ScratchImage half;
				return SUCCEEDED(DirectX::Convert(rgba->GetImages(), rgba->GetImageCount(), rgba->GetMetadata(), DXGI_FORMAT_R16G16B16A16_FLOAT,
					DirectX::TEX_FILTER_DEFAULT, DirectX::TEX_THRESHOLD_DEFAULT, half)) && write_chain(name, half, convert_semantic(asset->semantic));
			}

			auto compressed = image_compress::compress(*rgba, DXGI_FORMAT_BC7_UNORM, DirectX::TEX_COMPRESS_DEFAULT);
			if (!compressed)
			{
				return false;
			}

			if (DirectX::IsSRGB(format))
			{
				compressed->OverrideFormat(DXGI_FORMAT_BC7_UNORM_SRGB);
			}

			return write_chain(name, *compressed, convert_semantic(asset->semantic));
		}

		std::array<float, 3> get_cube_direction(const std::size_t face, const float s, const float t)
		{
			switch (face)
			{
			case 0:
				return {1.0f, -t, -s};
			case 1:
				return {-1.0f, -t, s};
			case 2:
				return {s, 1.0f, t};
			case 3:
				return {s, -1.0f, -t};
			case 4:
				return {s, -t, 1.0f};
			default:
				return {-s, -t, -1.0f};
			}
		}

		std::array<float, 3> sample_cube(const DirectX::ScratchImage& cube, const std::array<float, 3>& direction)
		{
			const auto [x, y, z] = direction;
			const auto abs_x = std::abs(x);
			const auto abs_y = std::abs(y);
			const auto abs_z = std::abs(z);

			std::size_t face{};
			float s{}, t{}, major{};
			if (abs_x >= abs_y && abs_x >= abs_z)
			{
				face = x > 0.0f ? 0 : 1;
				s = x > 0.0f ? -z : z;
				t = -y;
				major = abs_x;
			}
			else if (abs_y >= abs_z)
			{
				face = y > 0.0f ? 2 : 3;
				s = x;
				t = y > 0.0f ? z : -z;
				major = abs_y;
			}
			else
			{
				face = z > 0.0f ? 4 : 5;
				s = z > 0.0f ? x : -x;
				t = -y;
				major = abs_z;
			}

			const auto& image = *cube.GetImage(0, face, 0);
			const auto column = std::clamp((s / major + 1.0f) * 0.5f * image.width - 0.5f, 0.0f, static_cast<float>(image.width - 1));
			const auto row = std::clamp((t / major + 1.0f) * 0.5f * image.height - 0.5f, 0.0f, static_cast<float>(image.height - 1));
			const auto column_0 = static_cast<std::size_t>(column);
			const auto row_0 = static_cast<std::size_t>(row);
			const auto column_1 = std::min(column_0 + 1, image.width - 1);
			const auto row_1 = std::min(row_0 + 1, image.height - 1);
			const auto texel = [&](const std::size_t texel_column, const std::size_t texel_row)
			{
				return reinterpret_cast<const float*>(image.pixels + texel_row * image.rowPitch) + texel_column * 4;
			};

			std::array<float, 3> result{};
			for (auto channel = 0u; channel < result.size(); channel++)
			{
				const auto top = std::lerp(texel(column_0, row_0)[channel], texel(column_1, row_0)[channel], column - column_0);
				const auto bottom = std::lerp(texel(column_0, row_1)[channel], texel(column_1, row_1)[channel], column - column_0);
				result[channel] = std::lerp(top, bottom, row - row_0);
			}

			return result;
		}

		std::optional<std::string> dump_specular_gloss(const GfxImage* asset)
		{
			return dump_cached(asset->name, get_fingerprint("specular_gloss", {asset}), [&]
			{
				const auto source = read_rgba(asset);
				if (!source)
				{
					return false;
				}

				const auto& image = *source->GetImage(0, 0, 0);
				const auto rgba = make_rgba(image.width, image.height, [&](const std::size_t x, const std::size_t y, float* texel)
				{
					const auto* source_texel = sample(image, x, y, image.width, image.height);
					texel[0] = source_texel[0];
					texel[1] = source_texel[1];
					texel[2] = source_texel[2];
					texel[3] = convert_gloss(source_texel[3]);
				});

				return rgba && write_rgba(asset->name, *rgba, DXGI_FORMAT_BC3_UNORM, target::TS_SPECULAR_MAP);
			});
		}
	}

	zonetool::h1::IMG_TS convert_semantic(const TextureSemantic semantic)
	{
		switch (semantic)
		{
		case TS_FUNCTION:
			return target::TS_FUNCTION;
		case TS_COLOR_MAP:
		case TS_THINFILM_MAP:
		case TS_COLOR_SPECULAR_MAP:
		case TS_ALPHA_REVEAL_THICKNESS_MAP:
			return target::TS_COLOR_MAP;
		case TS_DETAIL_MAP:
			return target::TS_DETAIL_MAP;
		case TS_NORMAL_MAP:
		case TS_NORMAL_OCCLUSSION_GLOSS_MAP:
			return target::TS_NORMAL_MAP;
		case TS_SPECULAR_MAP:
		case TS_SPECULAR_OCCLUSION_MAP:
			return target::TS_SPECULAR_MAP;
		case TS_DISPLACEMENT_MAP:
			return target::TS_DISPLACEMENT_MAP;
		case TS_PARALLAX_MAP:
			return target::TS_PARALLAX_MAP;
		default:
			return target::TS_2D;
		}
	}

	std::optional<DirectX::ScratchImage> read_rgba(const GfxImage* asset)
	{
		const auto source = load_source(find_loaded(asset));
		if (!source)
		{
			ZONETOOL_WARNING("Cannot read the pixels of image \"%s\"", asset->name);
			return {};
		}

		DirectX::ScratchImage decoded;
		const auto& metadata = source->GetMetadata();
		const auto hr = DirectX::IsCompressed(metadata.format)
			? DirectX::Decompress(source->GetImages(), source->GetImageCount(), metadata, DXGI_FORMAT_R32G32B32A32_FLOAT, decoded)
			: DirectX::Convert(source->GetImages(), source->GetImageCount(), metadata, DXGI_FORMAT_R32G32B32A32_FLOAT,
				DirectX::TEX_FILTER_DEFAULT, DirectX::TEX_THRESHOLD_DEFAULT, decoded);
		if (FAILED(hr))
		{
			ZONETOOL_WARNING("Cannot decode image \"%s\"", asset->name);
			return {};
		}

		return decoded;
	}

	std::optional<std::string> dump(const GfxImage* asset)
	{
		const auto* loaded = find_loaded(asset);
		if (!has_pixels(loaded))
		{
			return {};
		}

		if (loaded->semantic == TS_NORMAL_MAP)
		{
			return dump_normal(loaded);
		}

		if (loaded->semantic == TS_SPECULAR_MAP)
		{
			return dump_specular_gloss(loaded);
		}

		if (is_packed(loaded))
		{
			ZONETOOL_WARNING("Packed image \"%s\" has no H1 form without its material", loaded->name);
			return {};
		}

		const std::string out_name = std::string_view(loaded->name) == "glow_org" ? "iw7_glow_org" : loaded->name;
		return dump_cached(out_name, get_fingerprint("copy", {loaded}), [&]
		{
			return copy_image(loaded, out_name);
		});
	}

	std::optional<std::string> dump_native(const GfxImage* asset)
	{
		const auto* loaded = find_loaded(asset);
		if (!has_pixels(loaded))
		{
			return {};
		}

		const auto name = std::format("iw7_{}", loaded->name);
		return dump_cached(name, get_fingerprint("native", {loaded}), [&]
		{
			const auto format = static_cast<DXGI_FORMAT>(loaded->imageFormat);
			if (is_loadable(format))
			{
				return copy_image(loaded, name);
			}

			ZONETOOL_WARNING("Image \"%s\" gets a new format, H1 cannot load format %d", loaded->name, format);
			return convert_image(loaded, name);
		});
	}

	std::optional<std::string> dump_sky(const GfxImage* asset, const std::array<float, 3>& rotation_angles, const std::array<float, 3>& color_scale,
		const scriptfile::sky_fog_params& fog)
	{
		const auto* loaded = find_loaded(asset);
		const auto name = std::format("{}_h1sky", loaded->name);
		const auto sky_fingerprint = fingerprint().add_value(get_fingerprint("sky", {loaded})).add_value(rotation_angles).add_value(color_scale)
			.add_value(fog).value();
		return dump_cached(name, sky_fingerprint, [&]
		{
			const auto source = read_rgba(loaded);
			if (!source || !source->GetMetadata().IsCubemap())
			{
				ZONETOOL_WARNING("Sky image \"%s\" is not a cube map", loaded->name);
				return false;
			}

			std::array<std::array<float, 3>, 3> axis{};
			float right[3]{};
			AngleVectors(rotation_angles.data(), axis[0].data(), right, axis[2].data());
			axis[1] = {-right[0], -right[1], -right[2]};

			std::array<float, 3> to_sun{};
			if (fog.sun_enabled)
			{
				const auto len = std::hypot(fog.sun_dir[0], fog.sun_dir[1], fog.sun_dir[2]);
				if (len > 1e-6f)
				{
					to_sun = {-fog.sun_dir[0] / len, -fog.sun_dir[1] / len, -fog.sun_dir[2] / len};
				}
			}

			const auto size = source->GetMetadata().width;
			DirectX::ScratchImage cube;
			if (FAILED(cube.InitializeCube(DXGI_FORMAT_R32G32B32A32_FLOAT, size, size, 1, 1)))
			{
				return false;
			}

			const auto smoothstep = [](const float edge0, const float edge1, const float x)
			{
				if (edge1 <= edge0)
				{
					return x >= edge1 ? 1.0f : 0.0f;
				}
				const auto t = std::clamp((x - edge0) / (edge1 - edge0), 0.0f, 1.0f);
				return t * t * (3.0f - 2.0f * t);
			};

			double upper_sum[3]{}, lower_sum[3]{};
			std::size_t upper_cnt = 0, lower_cnt = 0;

			for (auto face = 0u; face < 6; face++)
			{
				const auto& image = *cube.GetImage(0, face, 0);
				for (auto row = 0u; row < size; row++)
				{
					auto* texel = reinterpret_cast<float*>(image.pixels + row * image.rowPitch);
					for (auto column = 0u; column < size; column++, texel += 4)
					{
						const auto direction = get_cube_direction(face, (column + 0.5f) * 2.0f / size - 1.0f, (row + 0.5f) * 2.0f / size - 1.0f);
						std::array<float, 3> sky_direction{};
						for (auto i = 0u; i < 3; i++)
						{
							sky_direction[i] = direction[0] * axis[i][0] + direction[1] * axis[i][1] + direction[2] * axis[i][2];
						}

						auto color = sample_cube(*source, sky_direction);
						for (auto channel = 0u; channel < 3; channel++)
						{
							color[channel] = std::max(color[channel] * color_scale[channel], 0.0f);
						}

						const auto dir_len = std::max(std::hypot(direction[0], direction[1], direction[2]), 1e-6f);
						const std::array<float, 3> unit_dir{direction[0] / dir_len, direction[1] / dir_len, direction[2] / dir_len};
						if (unit_dir[2] > 0.25f)
						{
							for (auto c = 0; c < 3; c++) upper_sum[c] += color[c];
							upper_cnt++;
						}
						else if (unit_dir[2] < -0.1f)
						{
							for (auto c = 0; c < 3; c++) lower_sum[c] += color[c];
							lower_cnt++;
						}

						if (fog.enabled && fog.sky_intensity > 0.0f)
						{
							const auto zenith_deg = std::acos(std::clamp(unit_dir[2], -1.0f, 1.0f)) * (180.0f / std::numbers::pi_v<float>);
							const auto fog_t = std::clamp(smoothstep(fog.sky_min_angle, fog.sky_max_angle, zenith_deg) * fog.sky_intensity, 0.0f, 1.0f);
							if (fog_t > 0.0f)
							{
								auto sun_t = 0.0f;
								if (fog.sun_enabled)
								{
									const auto dot_sun = unit_dir[0] * to_sun[0] + unit_dir[1] * to_sun[1] + unit_dir[2] * to_sun[2];
									const auto sun_deg = std::acos(std::clamp(dot_sun, -1.0f, 1.0f)) * (180.0f / std::numbers::pi_v<float>);
									sun_t = 1.0f - smoothstep(fog.sun_begin_angle, fog.sun_end_angle, sun_deg);
								}

								for (auto channel = 0u; channel < 3; channel++)
								{
									const auto base_fog = srgb_to_linear(fog.color[channel]) * fog.color_intensity;
									const auto sun_fog = srgb_to_linear(fog.sun_color[channel]) * fog.sun_color_intensity;
									const auto fog_radiance = std::lerp(base_fog, sun_fog, sun_t);
									color[channel] = std::lerp(color[channel], fog_radiance, fog_t);
								}
							}
						}

						texel[0] = color[0];
						texel[1] = color[1];
						texel[2] = color[2];
						texel[3] = 1.0f;
					}
				}
			}

			if (upper_cnt && lower_cnt)
			{
				ZONETOOL_INFO("Sky \"%s\": source upper mean=(%.2f,%.2f,%.2f), lower mean=(%.2f,%.2f,%.2f), baked skyFog=%d (%.0f..%.0f deg)",
					loaded->name, upper_sum[0] / upper_cnt, upper_sum[1] / upper_cnt, upper_sum[2] / upper_cnt,
					lower_sum[0] / lower_cnt, lower_sum[1] / lower_cnt, lower_sum[2] / lower_cnt,
					fog.enabled ? 1 : 0, fog.sky_min_angle, fog.sky_max_angle);
			}

			const auto compressed = image_compress::compress(cube, DXGI_FORMAT_BC6H_UF16, DirectX::TEX_COMPRESS_DEFAULT);
			if (!compressed)
			{
				ZONETOOL_WARNING("Cannot compress image \"%s\"", name.data());
				return false;
			}

			return write_chain(name, *compressed, target::TS_COLOR_MAP);
		});
	}

	std::optional<std::string> dump_texture(const std::string& name, const DirectX::ScratchImage& texture, const target::MapType map_type)
	{
		const auto& metadata = texture.GetMetadata();
		if (map_type == target::MAPTYPE_ARRAY && metadata.arraySize == 1)
		{
			DirectX::ScratchImage repeated; // one slice binds as texture2d
			return repeat_slice(texture, repeated) ? dump_texture(name, repeated, map_type) : std::nullopt;
		}

		const auto subresources = metadata.arraySize * metadata.mipLevels;
		if (!is_loadable(metadata.format) || !texture.GetPixelsSize() || subresources > 4096) // load_texture stack buffer
		{
			ZONETOOL_WARNING("Image \"%s\" cannot load in H1: format %d, %zu subresources, %zu bytes", name.data(), metadata.format, subresources,
				texture.GetPixelsSize());
			return {};
		}

		auto image = make_image(name, metadata, map_type);
		image.dataLen1 = static_cast<unsigned int>(texture.GetPixelsSize());
		image.dataLen2 = image.dataLen1;
		image.pixelData = texture.GetPixels();
		dump_header(image_path(name, false), &image);
		register_image(name);
		return name;
	}

	std::optional<std::string> dump_used(const std::string& name)
	{
		if (dumped_images.contains(name))
		{
			return name;
		}

		const auto asset = static_cast<const GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, name.data()));
		if (!asset)
		{
			return {};
		}

		return dump(asset);
	}

	std::optional<std::string> dump_color(const GfxImage* color_specular, const GfxImage* alpha)
	{
		const auto name = alpha ? std::format("{}_{}_h1c", color_specular->name, alpha->name) : std::format("{}_h1c", color_specular->name);
		return dump_cached(name, get_fingerprint("color", {color_specular, alpha}), [&]
		{
			const auto color = read_rgba(color_specular);
			const auto coverage = alpha ? read_rgba(alpha) : std::nullopt;
			if (!color || (alpha && !coverage))
			{
				return false;
			}

			const auto& color_image = *color->GetImage(0, 0, 0);
			const auto* coverage_image = coverage ? coverage->GetImage(0, 0, 0) : nullptr;
			const auto width = std::max(color_image.width, coverage_image ? coverage_image->width : 0);
			const auto height = std::max(color_image.height, coverage_image ? coverage_image->height : 0);
			const auto rgba = make_rgba(width, height, [&](const std::size_t x, const std::size_t y, float* texel)
			{
				const auto* source = sample(color_image, x, y, width, height);
				const auto diffuse_scale = 1.0f - metalness(source[3]);
				for (auto channel = 0u; channel < 3; channel++)
				{
					texel[channel] = linear_to_srgb(srgb_to_linear(source[channel]) * diffuse_scale);
				}

				texel[3] = coverage_image ? sample(*coverage_image, x, y, width, height)[0] : 1.0f;
			});

			if (!rgba)
			{
				return false;
			}

			const auto format = has_alpha(*rgba) ? DXGI_FORMAT_BC3_UNORM : DXGI_FORMAT_BC1_UNORM;
			return write_rgba(name, *rgba, format, target::TS_COLOR_MAP);
		});
	}

	std::optional<std::string> dump_alpha(const GfxImage* alpha)
	{
		const auto name = std::format("{}_h1a", alpha->name);
		return dump_cached(name, get_fingerprint("alpha", {alpha}), [&]
		{
			const auto coverage = read_rgba(alpha);
			if (!coverage)
			{
				return false;
			}

			const auto& image = *coverage->GetImage(0, 0, 0);
			const auto rgba = make_rgba(image.width, image.height, [&](const std::size_t x, const std::size_t y, float* texel)
			{
				const auto value = sample(image, x, y, image.width, image.height)[0];
				texel[0] = texel[1] = texel[2] = 1.0f;
				texel[3] = value;
			});

			return rgba && write_rgba(name, *rgba, DXGI_FORMAT_BC3_UNORM, target::TS_COLOR_MAP);
		});
	}

	std::optional<std::string> dump_normal(const GfxImage* normal_gloss)
	{
		const auto name = std::format("{}_h1n", normal_gloss->name);
		return dump_cached(name, get_fingerprint("normal", {normal_gloss}), [&]
		{
			const auto source = read_rgba(normal_gloss);
			if (!source)
			{
				return false;
			}

			const auto& image = *source->GetImage(0, 0, 0);
			const auto rgba = make_rgba(image.width, image.height, [&](const std::size_t x, const std::size_t y, float* texel)
			{
				decode_normal(sample(image, x, y, image.width, image.height), texel);
				texel[2] = 0.0f;
				texel[3] = 1.0f;
			});

			return rgba && write_rgba(name, *rgba, DXGI_FORMAT_BC5_SNORM, target::TS_NORMAL_MAP);
		});
	}

	std::optional<std::string> dump_specular(const GfxImage* color_specular, const GfxImage* normal_gloss)
	{
		const auto name = std::format("{}_{}_h1s", color_specular->name, normal_gloss ? normal_gloss->name : "nogloss");
		return dump_cached(name, get_fingerprint("specular_v2", {color_specular, normal_gloss}), [&]
		{
			const auto color = read_rgba(color_specular);
			const auto gloss = normal_gloss ? read_rgba(normal_gloss) : std::nullopt;
			if (!color || (normal_gloss && !gloss))
			{
				return false;
			}

			const auto& color_image = *color->GetImage(0, 0, 0);
			const auto* gloss_image = gloss ? gloss->GetImage(0, 0, 0) : nullptr;
			const auto width = gloss_image ? gloss_image->width : color_image.width;
			const auto height = gloss_image ? gloss_image->height : color_image.height;
			const auto rgba = make_rgba(width, height, [&](const std::size_t x, const std::size_t y, float* texel)
			{
				const auto* source = sample(color_image, x, y, width, height);
				const auto metal = metalness(source[3]);
				for (auto channel = 0u; channel < 3; channel++)
				{
					const auto specular = metal > 0.0f
						? 0.04f + (srgb_to_linear(source[channel]) - 0.04f) * metal
						: source[3];
					texel[channel] = std::sqrt(std::clamp(specular, 0.0f, 1.0f));
				}

				texel[3] = gloss_image ? convert_gloss(sample(*gloss_image, x, y, width, height)[0]) : 0.25f;
			});

			return rgba && write_rgba(name, *rgba, DXGI_FORMAT_BC3_UNORM, target::TS_SPECULAR_MAP);
		});
	}

	std::optional<std::string> dump_matte_specular()
	{
		const std::string name = "iw7_default_matte_spec";
		return dump_cached(name, get_fingerprint("matte_specular", {}), [&]
		{
			const auto rgba = make_rgba(4, 4, [](const std::size_t, const std::size_t, float* texel)
			{
				texel[0] = 0.0f;
				texel[1] = 0.0f;
				texel[2] = 0.0f;
				texel[3] = 0.0f;
			});

			return rgba && write_rgba(name, *rgba, DXGI_FORMAT_BC3_UNORM, target::TS_SPECULAR_MAP);
		});
	}

	std::optional<std::string> dump_occlusion(const GfxImage* normal_gloss)
	{
		const auto name = std::format("{}_h1o", normal_gloss->name);
		return dump_cached(name, get_fingerprint("occlusion", {normal_gloss}), [&]
		{
			const auto source = read_rgba(normal_gloss);
			if (!source)
			{
				return false;
			}

			const auto& image = *source->GetImage(0, 0, 0);
			const auto rgba = make_rgba(image.width, image.height, [&](const std::size_t x, const std::size_t y, float* texel)
			{
				const auto ao = sample(image, x, y, image.width, image.height)[2];
				texel[0] = texel[1] = texel[2] = ao;
				texel[3] = 1.0f;
			});

			return rgba && write_rgba(name, *rgba, DXGI_FORMAT_BC4_UNORM, static_cast<target::IMG_TS>(16));
		});
	}

	std::optional<std::string> dump_reveal(const GfxImage* alpha_reveal)
	{
		const auto name = std::format("{}_h1r", alpha_reveal->name);
		return dump_cached(name, get_fingerprint("reveal", {alpha_reveal}), [&]
		{
			const auto* loaded = find_loaded(alpha_reveal);
			const auto source = read_rgba(loaded);
			if (!source)
			{
				return false;
			}

			const auto channel = static_cast<DXGI_FORMAT>(loaded->imageFormat) == DXGI_FORMAT_BC4_UNORM ? 0 : 1;
			const auto& image = *source->GetImage(0, 0, 0);
			const auto rgba = make_rgba(image.width, image.height, [&](const std::size_t x, const std::size_t y, float* texel)
			{
				const auto value = sample(image, x, y, image.width, image.height)[channel];
				texel[0] = texel[1] = texel[2] = value;
				texel[3] = 1.0f;
			});

			return rgba && write_rgba(name, *rgba, DXGI_FORMAT_BC4_UNORM, target::TS_2D);
		});
	}

	std::optional<std::string> dump_rgba(const std::string& name, const std::size_t width, const std::size_t height, const std::vector<float>& texels,
		const DXGI_FORMAT format, const zonetool::h1::IMG_TS semantic, const bool cube)
	{
		DirectX::ScratchImage image;
		const auto hr = cube
			? image.InitializeCube(DXGI_FORMAT_R32G32B32A32_FLOAT, width, height, 1, 1)
			: image.Initialize2D(DXGI_FORMAT_R32G32B32A32_FLOAT, width, height, 1, 1);
		if (FAILED(hr) || image.GetPixelsSize() != texels.size() * sizeof(float))
		{
			return {};
		}

		std::memcpy(image.GetPixels(), texels.data(), image.GetPixelsSize());
		if (!write_rgba(name, image, format, semantic))
		{
			return {};
		}

		register_image(name);
		return name;
	}

	std::optional<std::string> dump_chain(const std::string& name, const DirectX::ScratchImage& rgba, const DXGI_FORMAT format,
		const zonetool::h1::IMG_TS semantic, const zonetool::h1::IMG_CATEGORY category)
	{
		DirectX::ScratchImage converted;
		if (DirectX::IsCompressed(format))
		{
			auto compressed = image_compress::compress(rgba, format, DirectX::TEX_COMPRESS_DEFAULT);
			if (!compressed)
			{
				ZONETOOL_WARNING("Cannot compress image \"%s\"", name.data());
				return {};
			}

			converted = std::move(*compressed);
		}
		else if (FAILED(DirectX::Convert(rgba.GetImages(), rgba.GetImageCount(), rgba.GetMetadata(), format, DirectX::TEX_FILTER_DEFAULT,
			DirectX::TEX_THRESHOLD_DEFAULT, converted)))
		{
			ZONETOOL_WARNING("Cannot convert image \"%s\"", name.data());
			return {};
		}

		if (!write_chain(name, converted, semantic, category))
		{
			return {};
		}

		register_image(name);
		return name;
	}

	bool write(const std::string& name, const DirectX::ScratchImage& levels, const target::IMG_TS semantic)
	{
		return write_chain(name, levels, semantic);
	}

	bool dump_loadscreen(const GfxImage* asset, const std::string& out_name)
	{
		const auto source = read_rgba(asset);
		if (!source || !source->GetImage(0, 0, 0))
		{
			return false;
		}

		DirectX::ScratchImage single;
		if (FAILED(single.InitializeFromImage(*source->GetImage(0, 0, 0))))
		{
			return false;
		}

		auto compressed = image_compress::compress(single, DXGI_FORMAT_BC1_UNORM, DirectX::TEX_COMPRESS_DEFAULT);
		if (!compressed)
		{
			return false;
		}

		return write_chain(out_name, *compressed, target::TS_2D, target::IMG_CATEGORY_LOAD_FROM_FILE);
	}

	bool is_dumped(const std::string& name)
	{
		return dumped_images.contains(name);
	}
}
