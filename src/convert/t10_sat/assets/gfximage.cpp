#include <std_include.hpp>
#include "gfximage.hpp"
#include "streamed_data.hpp"

#include <utils/flags.hpp>

namespace zonetool::t10::converter::sat::gfximage
{
	std::optional<target::GfxPixelFormat> convert_format(const unsigned char format)
	{
		switch (format)
		{
		case GFX_PF_INVALID: return target::GFX_PF_INVALID;
		case GFX_PF_R8: return target::GFX_PF_R8;
		case GFX_PF_A8: return target::GFX_PF_A8;
		case GFX_PF_L8: return target::GFX_PF_L8;
		case GFX_PF_R8G8: return target::GFX_PF_R8G8;
		case GFX_PF_L8A8: return target::GFX_PF_L8A8;
		case GFX_PF_R8G8B8A8: return target::GFX_PF_R8G8B8A8;
		case GFX_PF_R8G8B8A8_SRGB: return target::GFX_PF_R8G8B8A8_SRGB;
		case GFX_PF_B8G8R8A8: return target::GFX_PF_B8G8R8A8;
		case GFX_PF_UNKNOWN9: return target::GFX_PF_UNKNOWN9;
		case GFX_PF_R8_SNORM: return target::GFX_PF_R8_SNORM;
		case GFX_PF_R8G8_SNORM: return target::GFX_PF_R8G8_SNORM;
		case GFX_PF_R16: return target::GFX_PF_R16;
		case GFX_PF_R16G16: return target::GFX_PF_R16G16;
		case GFX_PF_R16G16B16A16: return target::GFX_PF_R16G16B16A16;
		case GFX_PF_R16_SNORM: return target::GFX_PF_R16_SNORM;
		case GFX_PF_R16G16_SNORM: return target::GFX_PF_R16G16_SNORM;
		case GFX_PF_R16G16B16A16_SNORM: return target::GFX_PF_R16G16B16A16_SNORM;
		case GFX_PF_R16F: return target::GFX_PF_R16F;
		case GFX_PF_R16G16F: return target::GFX_PF_R16G16F;
		case GFX_PF_R16G16B16A16F: return target::GFX_PF_R16G16B16A16F;
		case GFX_PF_R32F: return target::GFX_PF_R32F;
		case GFX_PF_R32G32F: return target::GFX_PF_R32G32F;
		case GFX_PF_R32G32B32A32F: return target::GFX_PF_R32G32B32A32F;
		case GFX_PF_D16: return target::GFX_PF_D16;
		case GFX_PF_D32F: return target::GFX_PF_D32F;
		case GFX_PF_D32F_S8: return target::GFX_PF_D32F_S8;
		case GFX_PF_R8_UINT: return target::GFX_PF_R8_UINT;
		case GFX_PF_R16_UINT: return target::GFX_PF_R16_UINT;
		case GFX_PF_R32_UINT: return target::GFX_PF_R32_UINT;
		case GFX_PF_R32G32_UINT: return target::GFX_PF_R32G32_UINT;
		case GFX_PF_UNKNOWN1F: return target::GFX_PF_UNKNOWN1F;
		case GFX_PF_UNKNOWN20: return target::GFX_PF_UNKNOWN20;
		case GFX_PF_R32G32B32A32_UINT: return target::GFX_PF_R32G32B32A32_UINT;
		case GFX_PF_R10G10B10A2_UINT: return target::GFX_PF_R10G10B10A2_UINT;
		case GFX_PF_R5G6B5: return target::GFX_PF_R5G6B5;
		case GFX_PF_R4G4B4A4: return target::GFX_PF_R4G4B4A4;
		case GFX_PF_R10G10B10A2: return target::GFX_PF_R10G10B10A2;
		case GFX_PF_R9G9B9E5_SHAREDEXP: return target::GFX_PF_R9G9B9E5_SHAREDEXP;
		case GFX_PF_R11G11B10F: return target::GFX_PF_R11G11B10F;
		case GFX_PF_BC1: return target::GFX_PF_BC1;
		case GFX_PF_BC1_SRGB: return target::GFX_PF_BC1_SRGB;
		case GFX_PF_BC2: return target::GFX_PF_BC2;
		case GFX_PF_BC2_SRGB: return target::GFX_PF_BC2_SRGB;
		case GFX_PF_BC3: return target::GFX_PF_BC3;
		case GFX_PF_BC3_SRGB: return target::GFX_PF_BC3_SRGB;
		case GFX_PF_BC4: return target::GFX_PF_BC4;
		case GFX_PF_BC5: return target::GFX_PF_BC5;
		case GFX_PF_BC5S: return target::GFX_PF_BC5S;
		case GFX_PF_BC6H: return target::GFX_PF_BC6H;
		case GFX_PF_BC6HS: return target::GFX_PF_BC6HS;
		case GFX_PF_BC7: return target::GFX_PF_BC7;
		case GFX_PF_BC7_SRGB: return target::GFX_PF_BC7_SRGB;
		case GFX_PF_R8G8B8A8_SNORM: return target::GFX_PF_R8G8B8A8_SNORM;
		default: return {};
		}
	}

	namespace
	{
		void trim_to_present_streams(GfxImage& image)
		{
			const auto name = xhash_name(image.name);
			const auto part_count = static_cast<unsigned int>(image.streamedPartCount & 0xF);
			auto present = 0u;
			while (present < part_count && image.streams[present].key && streamed_data::dump_entry(image.streams[present].key))
			{
				present++;
			}

			if (!present)
			{
				ZONETOOL_WARNING("Image \"%s\": no stream part is on disk", name.data());
				return;
			}

			if (present == part_count)
			{
				return;
			}

			const auto& last = image.streams[present - 1];
			ZONETOOL_WARNING("Image \"%s\": %u of %u stream parts are on disk, the image is reduced to %ux%u", name.data(), present, part_count,
				static_cast<unsigned int>(last.width), static_cast<unsigned int>(last.height));
			image.width = static_cast<unsigned short>(last.width);
			image.height = static_cast<unsigned short>(last.height);
			image.totalSize = static_cast<unsigned int>(last.pixelSize);
			image.levelCount = static_cast<unsigned char>(last.levelCount);
			image.streamedPartCount = static_cast<unsigned char>((image.streamedPartCount & 0xF0) | present);
		}

		void convert_stream(const GfxImageStreamData& source, target::GfxImageStreamData& result)
		{
			result.key = source.key;
			result.unknown8 = source.unknown8;
			result.width = source.width;
			result.height = source.height;
			result.pixelSizeDiv16 = source.pixelSize / 16;
			result.levelCount = source.levelCount;
			result.qualityTiers = 7; // all tiers (0xA834340)
		}
	}

	void dump(GfxImage* asset)
	{
		const auto format = convert_format(asset->format);
		if (!format)
		{
			ZONETOOL_WARNING("Image \"%s\": pixel format %u has no BO7 format", xhash_name(asset->name).data(), asset->format);
			return;
		}

		auto source = *asset;
		if (source.flags & IMG_FLAG_STREAMED && source.streams && utils::flags::has_flag("dump_streamed_image"))
		{
			trim_to_present_streams(source);
		}

		target::GfxImage result;
		copy_field(result, source);
		result.format = static_cast<unsigned char>(*format);

		utils::memory::allocator allocator;
		result.streams = convert_array<target::GfxImageStreamData>(source.streams, source.streamedPartCount & 0xF, allocator, convert_stream);

		dump_target<target::gfx_image>(target::ASSET_TYPE_IMAGE, &result);
	}
}
