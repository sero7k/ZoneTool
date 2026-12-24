#include <std_include.hpp>
#include "picture.hpp"

#include <h1/assets/material.hpp>
#include <iw7_h1/assets/gfximage.hpp>
#include <iw7_h1/assets/techset.hpp>

namespace zonetool::t7::converter::h1::scripts::picture
{
	namespace
	{
		namespace stage = zonetool::iw7::converter::h1;

		std::optional<DirectX::ScratchImage> turn(const DirectX::Image& source)
		{
			DirectX::ScratchImage plain;
			const auto* pixels = &source;
			if (DirectX::IsCompressed(source.format) || source.format != DXGI_FORMAT_R8G8B8A8_UNORM)
			{
				const auto result = DirectX::IsCompressed(source.format) ? DirectX::Decompress(source, DXGI_FORMAT_R8G8B8A8_UNORM, plain)
					: DirectX::Convert(source, DXGI_FORMAT_R8G8B8A8_UNORM, DirectX::TEX_FILTER_DEFAULT, DirectX::TEX_THRESHOLD_DEFAULT, plain);
				if (FAILED(result))
				{
					return {};
				}

				pixels = plain.GetImage(0, 0, 0);
			}

			DirectX::ScratchImage turned;
			if (FAILED(turned.Initialize2D(DXGI_FORMAT_R8G8B8A8_UNORM, pixels->height, pixels->width, 1, 1)))
			{
				return {};
			}

			const auto& output = *turned.GetImage(0, 0, 0);
			for (std::size_t y = 0; y < output.height; y++)
			{
				for (std::size_t x = 0; x < output.width; x++)
				{
					const auto* texel = pixels->pixels + x * pixels->rowPitch + (pixels->width - 1 - y) * 4;
					std::memcpy(output.pixels + y * output.rowPitch + x * 4, texel, 4);
				}
			}

			return turned;
		}
	}

	std::optional<DirectX::ScratchImage> read(const GfxImage* image)
	{
		iw7::gfximage::image_pixels pixels;
		if (!image || !iw7::gfximage::get_pixels(image, pixels) || pixels.data.empty())
		{
			return {};
		}

		DirectX::ScratchImage picture;
		const auto format = DirectX::IsSRGB(pixels.format) ? DirectX::MakeTypelessUNORM(DirectX::MakeTypeless(pixels.format)) : pixels.format;
		if (FAILED(picture.Initialize2D(format, pixels.width, pixels.height, 1, 1)) || picture.GetPixelsSize() > pixels.data.size())
		{
			return {};
		}

		std::memcpy(picture.GetPixels(), pixels.data.data(), picture.GetPixelsSize());
		return picture;
	}

	bool dump_image(const std::string& name, const DirectX::ScratchImage& picture, const int quarter_turns)
	{
		std::optional<DirectX::ScratchImage> turned;
		for (auto i = 0; i < quarter_turns; i++)
		{
			turned = turn(*(turned ? *turned : picture).GetImage(0, 0, 0));
			if (!turned)
			{
				ZONETOOL_WARNING("picture \"%s\" cannot be turned", name.data());
				return false;
			}
		}

		if (!stage::gfximage::write(name, turned ? *turned : picture, target::TS_2D))
		{
			return false;
		}

		add_csv_row("image", name);
		return true;
	}

	void dump_materials(const std::vector<std::string>& names, const std::string& image)
	{
		for (const auto& name : names)
		{
			stage::techset::use("2d", name, {});
		}

		stage::techset::dump_used([&](const std::string& name, const target::Material* stock)
		{
			target::MaterialTextureDef texture{};
			target::GfxImage image_stub{};
			image_stub.name = image.data();
			texture.nameHash = 0xA0AB1041; // colorMap
			texture.nameStart = 'c';
			texture.nameEnd = 'p';
			texture.samplerState = 226;
			texture.u.image = &image_stub;

			auto material = *stock;
			material.info.name = name.data();
			material.info.gameFlags = 0;
			material.info.sortKey = 60;
			material.info.textureAtlasRowCount = 1;
			material.info.textureAtlasColumnCount = 1;
			material.info.textureAtlasFrameBlend = 0;
			material.info.textureAtlasAsArray = 0;
			material.info.surfaceTypeBits = static_cast<target::SurfaceTypeBits>(0);
			material.cameraRegion = 12;
			material.materialType = 0;
			material.assetFlags = 0;
			material.constantCount = 0;
			material.constantTable = nullptr;
			material.textureCount = 1;
			material.textureTable = &texture;
			target::material::dump(&material);
			add_csv_row("material", name);
		});
	}
}
