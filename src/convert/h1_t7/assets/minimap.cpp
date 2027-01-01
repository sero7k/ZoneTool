#include <std_include.hpp>
#include "image.hpp"
#include "material.hpp"
#include "minimap.hpp"

#include <formats/images/image_compress.hpp>

namespace zonetool::h1::converter::t7::minimap
{
	namespace
	{
		namespace target = zonetool::t7;

		const GfxImage* find_picture(const Material* material)
		{
			return material && material->textureCount ? material->textureTable[0].u.image : nullptr;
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

		void darken(DirectX::ScratchImage& picture) // the BO3 HUD adds it to the screen (2d_add), stock pictures are dark (mp_dome)
		{
			constexpr std::array<float, 3> background{0.01f, 0.025f, 0.055f};
			const auto& texels = *picture.GetImage(0, 0, 0);
			for (std::size_t i = 0; i < texels.width * texels.height; i++)
			{
				auto* pixel = texels.pixels + i / texels.width * texels.rowPitch + i % texels.width * 4;
				const auto alpha = static_cast<float>(pixel[3]) / 255.0f;
				for (std::size_t channel = 0; channel < background.size(); channel++)
				{
					const auto value = std::lerp(background[channel], 0.06f + 0.42f * static_cast<float>(pixel[channel]) / 255.0f, alpha);
					pixel[channel] = static_cast<std::uint8_t>(value * 255.0f + 0.5f);
				}

				pixel[3] = 255;
			}
		}

		bool write_image(const std::string& name, const DirectX::ScratchImage& picture)
		{
			const auto compressed = image_compress::compress(picture, DXGI_FORMAT_BC7_UNORM, DirectX::TEX_COMPRESS_DEFAULT); // stock compass images (mp_nuketown_x, mp_dome)
			if (!compressed)
			{
				return false;
			}

			const auto& texels = *compressed->GetImage(0, 0, 0);
			target::GfxImage image{};
			image.name = name.data();
			image.hash = hash_name(name);
			image.semantic = target::IMG_SEMANTIC_2D;
			image.mapType = target::MAPTYPE_2D;
			image.category = target::IMG_CATEGORY_LOAD_FROM_FILE;
			image.width = image.width1 = static_cast<std::uint16_t>(texels.width);
			image.height = image.height1 = static_cast<std::uint16_t>(texels.height);
			image.depth = 1;
			image.levelCount = image.levelCount1 = 1;
			image.alignment = 16;
			image.format = DXGI_FORMAT_BC7_UNORM;
			image.totalSize = static_cast<std::uint32_t>(texels.slicePitch);
			image.pixels = texels.pixels;
			write_asset(target::ASSET_TYPE_IMAGE, &image, name);
			return true;
		}
	}

	void dump(const map_source& map)
	{
		const auto name = "compass_map_" + map.name;
		const auto* source = find_picture(static_cast<const Material*>(db_find_asset(ASSET_TYPE_MATERIAL, name)));
		auto picture = source ? image::load(source) : std::nullopt;
		const auto full_image = std::format("i_{}_full", name);
		const auto hud_image = std::format("i_{}_t7", name);
		if (!picture || !write_image(full_image, *picture))
		{
			ZONETOOL_WARNING("minimap \"%s\": MWR's picture is not readable", name.data());
			return;
		}

		darken(*picture);
		write_image(hud_image, *picture);
		material::dump_compass(name, hud_image, full_image);
		ZONETOOL_INFO("minimap \"%s\": from the picture \"%s\"", name.data(), source->name);
	}
}
