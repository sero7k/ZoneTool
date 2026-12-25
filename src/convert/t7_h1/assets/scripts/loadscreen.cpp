#include <std_include.hpp>
#include "loadscreen.hpp"
#include "picture.hpp"

#include <io/game_files.hpp>
#include <iw7_h1/converter.hpp>

#include <objbase.h>

namespace zonetool::t7::converter::h1::scripts::loadscreen
{
	namespace
	{
		std::string find_image_name(const std::string& map)
		{
			std::string image;
			db_enum_assets(ASSET_TYPE_MAPTABLE, [&](void* header)
			{
				const auto* table = static_cast<const MapTable*>(header);
				for (const auto& entry : std::span(table->entries, table->entries ? table->entryCount : 0))
				{
					if (entry.mapName && entry.loadingImage && map == entry.mapName)
					{
						image = entry.loadingImage;
					}
				}
			});
			return image;
		}

		std::optional<DirectX::ScratchImage> read_file(const std::filesystem::path& path)
		{
			std::error_code error;
			if (!std::filesystem::is_regular_file(path, error))
			{
				return {};
			}

			const auto com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
			DirectX::ScratchImage file;
			DirectX::ScratchImage plain;
			auto loaded = SUCCEEDED(DirectX::LoadFromWICFile(path.c_str(), DirectX::WIC_FLAGS_FORCE_RGB | DirectX::WIC_FLAGS_IGNORE_SRGB, nullptr, file));
			if (loaded && file.GetMetadata().format != DXGI_FORMAT_R8G8B8A8_UNORM)
			{
				loaded = SUCCEEDED(DirectX::Convert(*file.GetImage(0, 0, 0), DXGI_FORMAT_R8G8B8A8_UNORM, DirectX::TEX_FILTER_DEFAULT,
					DirectX::TEX_THRESHOLD_DEFAULT, plain));
				file = std::move(plain);
			}

			if (SUCCEEDED(com))
			{
				CoUninitialize();
			}

			return loaded ? std::optional{std::move(file)} : std::nullopt;
		}

		std::optional<DirectX::ScratchImage> find_picture(const std::string& map, std::string& source_name)
		{
			source_name = find_image_name(map);
			if (auto picture = source_name.empty() ? std::nullopt : picture::read(iw7::find_asset<GfxImage>(ASSET_TYPE_IMAGE, source_name.data())))
			{
				return picture;
			}

			const auto zone = game_files::find_zone(map);
			source_name = "loadingimage.png";
			return zone ? read_file(zone->parent_path() / source_name) : std::nullopt;
		}
	}

	void dump(const map_source& source)
	{
		std::string source_name;
		const auto picture = find_picture(source.zone, source_name);
		if (!picture)
		{
			ZONETOOL_WARNING("load screen: BO3 has no picture for \"%s\"", source.map.data());
			return;
		}

		const auto zone = source.map + "_load";
		const auto image = "loadscreen_" + source.map;
		filesystem::set_fastfile(zone);
		if (picture::dump_image(image, *picture, 0))
		{
			picture::dump_materials({"$levelbriefing", "$levelbriefingcrossfade"}, image);
			add_csv_row("material", "$victorybackdrop", true);
			add_csv_row("material", "$defeatbackdrop", true);
			add_csv_row("rawfile", zone);
			zonetool::iw7::converter::h1::write_csv(zone);
			ZONETOOL_INFO("load screen: zone \"%s\" from \"%s\" (%zux%zu)", zone.data(), source_name.data(), picture->GetMetadata().width,
				picture->GetMetadata().height);
		}

		filesystem::set_fastfile(source.zone);
	}
}
