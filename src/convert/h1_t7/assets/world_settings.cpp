#include <std_include.hpp>
#include "geometry.hpp"
#include "image.hpp"
#include "stock.hpp"
#include "world_settings.hpp"

#include <t7/sun_volume.hpp>

namespace zonetool::h1::converter::t7::world_settings
{
	namespace
	{
		namespace target = zonetool::t7;

		target::GfxImage* dump_filled(const std::string& name, const target::MapType type, const DXGI_FORMAT format, const std::uint16_t width, const std::uint16_t height,
			const std::uint8_t levels, const std::uint8_t value, utils::memory::allocator& allocator)
		{
			auto* picture = allocator.allocate<target::GfxImage>();
			picture->name = allocator.duplicate_string(name);
			picture->hash = image::hash_name(name);
			picture->mapType = type;
			picture->category = target::IMG_CATEGORY_LIGHTMAP;
			picture->width = picture->width1 = width;
			picture->height = picture->height1 = height;
			picture->depth = 1;
			picture->levelCount = picture->levelCount1 = levels;
			picture->alignment = 16;
			picture->format = format;
			for (auto level = 0; level < levels; level++)
			{
				picture->totalSize += static_cast<std::uint32_t>((width >> level) * (height >> level) * DirectX::BitsPerPixel(format) / 8);
			}

			picture->pixels = allocator.allocate_array<target::byte>(picture->totalSize);
			std::memset(picture->pixels, value, picture->totalSize);
			write_asset(target::ASSET_TYPE_IMAGE, picture, name);
			return picture;
		}

		void set_default_fog(target::GfxWorld& world) // stock, the fog volume covers the map
		{
			auto& fog = world.worldSpawnConfig.defaultFog;
			std::ranges::fill(fog._fogcolor, 0.5f);
			std::ranges::fill(fog._sunfogcolor, 1.0f);
			fog.fogintensity = 1.0f;
			fog.halfdist = 1024.0f;
			fog.baseheight = 1.0f;
			fog.halfheight = 1.0f;
			fog.probebakeworldfogdensityscaler = 1.0f;
			fog.sunfogintensity = 1.0f;
			fog.sunfogouter = 45.0f;
			fog.worldfogskysize = 65000.0f;
		}

		void set_sky_colors(target::GfxWorld& world)
		{
			world.skyDynIntensity.factor0 = 1.0f;
			world.skyDynIntensity.factor1 = 1.0f;
			auto& colors = world.skyColorSets[0];
			for (auto i = 0; i < 3; i++)
			{
				colors.skyMatrix[i][i] = colors.sunMatrix[i][i] = 1.0f;
				colors.skyViewGain[i] = colors.sunViewGain[i] = 1.0f;
			}
		}
	}

	void build(const map_source& map, target::GfxWorld& world, utils::memory::allocator& allocator)
	{
		world.lightingFlags = 4; // stock
		world.worldSpawnConfig.expEvAuto = 0x180040; // stock
		world.worldSpawnConfig.numSpotShadowSlices = 2;
		set_default_fog(world);
		set_sky_colors(world);

		world.genericVolumeCount = 1;
		world.genericVolumes = allocator.allocate<target::GfxGenericVolume>();
		world.genericVolumes[0].planeCount = 6;
		world.genericVolumePlaneCount = 6;
		world.genericVolumePlanes = allocator.allocate_array<target::vec4_t>(6);
		target::sun_volume::set_box_planes(world.genericVolumePlanes, world.mins, world.maxs);

		auto* grade = allocator.allocate<target::Material>();
		grade->info.name = allocator.duplicate_string("luts_" + map.name);
		world.lutMaterial = grade;

		world.draw.cookieArray = dump_filled("*cookie_array", target::MAPTYPE_2D_ARRAY, DXGI_FORMAT_R8G8B8A8_UNORM, 512, 512, 10, 0xFF, allocator); // TODO: light cookies of MWR
		world.draw.cookieCount = 1;
		world.volumeDecalRevealTexture = dump_filled("vdReveal", target::MAPTYPE_2D, DXGI_FORMAT_R8_UNORM, 128, 8, 1, 0, allocator); // read without a null check

		const auto* stock = static_cast<const target::GfxWorld*>(stock::find_first(target::ASSET_TYPE_GFXWORLD, [](const void* header)
		{
			return static_cast<const target::GfxWorld*>(header)->lensPackData != nullptr;
		}));
		if (!stock)
		{
			ZONETOOL_ERROR("gfxworld \"%s\": no stock BO3 map with the lens table, BO3 stops without it", map.name.data());
			return;
		}

		world.lensPackCount = stock->lensPackCount; // engine table, the same in every stock map
		world.lensPackData = geometry::copy_array(std::vector(stock->lensPackData, stock->lensPackData + stock->lensPackCount), allocator);
		std::ranges::copy(stock->vbloom, world.vbloom);
		for (auto& bloom : world.vbloom) // TODO: veil of MWR, its glow is off
		{
			for (auto* weights : {bloom.vRGB1, bloom.vRGB2, bloom.vRGB3, bloom.vRGB4, bloom.vRGB5, bloom.vLUM1, bloom.vLUM2, bloom.vLUM3, bloom.vLUM4, bloom.vLUM5})
			{
				std::fill_n(weights, 3, 0.0f);
			}

			std::fill_n(bloom.vLOB, 3, 0.0f);
		}

		ZONETOOL_INFO("gfxworld \"%s\": %u lenses of the stock \"%s\"", map.name.data(), world.lensPackCount, stock->baseName ? stock->baseName : "");
	}
}
