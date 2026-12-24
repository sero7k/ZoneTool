#include <std_include.hpp>
#include "../converter.hpp"

#include <io/game_files.hpp>

#include <utils/io.hpp>

#include <objbase.h>

#include <DirectXTex.h>

namespace zonetool::t7
{
	namespace converter::iw7
	{
		namespace loadscreen
		{
			namespace
			{
				std::string find_image_name(const std::string& map)
				{
					std::string image;
					db_enum_assets(ASSET_TYPE_MAPTABLE, [&](void* header)
					{
						const auto* table = static_cast<const MapTable*>(header);
						for (auto i = 0u; table->entries && i < table->entryCount; i++)
						{
							const auto& entry = table->entries[i];
							if (entry.mapName && entry.loadingImage && map == entry.mapName)
							{
								image = entry.loadingImage;
							}
						}
					});
					return image;
				}

				bool read_picture(const std::filesystem::path& path, gfximage::image_pixels& pixels)
				{
					std::error_code error;
					if (!std::filesystem::is_regular_file(path, error))
					{
						return false;
					}

					const auto com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
					DirectX::ScratchImage file, rgba, compressed;
					const auto loaded = SUCCEEDED(DirectX::LoadFromWICFile(path.c_str(), DirectX::WIC_FLAGS_FORCE_RGB, nullptr, file));
					const auto* source = loaded ? file.GetImage(0, 0, 0) : nullptr;
					if (source && source->format != DXGI_FORMAT_R8G8B8A8_UNORM)
					{
						source = SUCCEEDED(DirectX::Convert(*source, DXGI_FORMAT_R8G8B8A8_UNORM, DirectX::TEX_FILTER_DEFAULT,
							DirectX::TEX_THRESHOLD_DEFAULT, rgba)) ? rgba.GetImage(0, 0, 0) : nullptr;
					}
					const auto whole_blocks = source && source->width % 4 == 0 && source->height % 4 == 0;
					if (whole_blocks && SUCCEEDED(DirectX::Compress(*source, DXGI_FORMAT_BC1_UNORM, DirectX::TEX_COMPRESS_DEFAULT,
						DirectX::TEX_THRESHOLD_DEFAULT, compressed)))
					{
						source = compressed.GetImage(0, 0, 0);
					}
					if (source)
					{
						pixels.data.assign(source->pixels, source->pixels + source->slicePitch);
						pixels.width = static_cast<std::uint32_t>(source->width);
						pixels.height = static_cast<std::uint32_t>(source->height);
						pixels.format = source->format;
					}
					if (SUCCEEDED(com))
					{
						CoUninitialize();
					}
					return source != nullptr;
				}

				std::string find_picture(const std::string& map, gfximage::image_pixels& pixels)
				{
					if (const auto name = find_image_name(map); !name.empty())
					{
						const auto* image = find_asset<GfxImage>(ASSET_TYPE_IMAGE, name.data());
						if (image && gfximage::get_pixels(image, pixels) && !pixels.data.empty())
						{
							return name;
						}
						ZONETOOL_WARNING("load screen: cannot read BO3 image \"%s\"", name.data());
					}

					if (const auto zone = game_files::find_zone(map))
					{
						const auto path = zone->parent_path() / "loadingimage.png";
						if (read_picture(path, pixels))
						{
							return path.filename().string();
						}
					}
					return {};
				}
			}

			void dump(const std::string& t7_map, const std::string& iw7_map)
			{
				gfximage::image_pixels pixels;
				const auto source = find_picture(t7_map, pixels);
				if (source.empty())
				{
					ZONETOOL_WARNING("load screen: BO3 has no picture for \"%s\"", t7_map.data());
					return;
				}

				const auto load_zone = iw7_map + "_load";
				const auto material = "loadscreen_" + iw7_map;
				const auto map_zone = filesystem::get_fastfile();
				filesystem::set_fastfile(load_zone);
				if (map::dump_picture_material(material, pixels))
				{
					const auto rows = std::format("techset,,2d\nimage,{0}\nmaterial,{0}\n", material);
					utils::io::write_file(filesystem::get_dump_path() + "zone_source\\" + load_zone + ".csv", rows);
					ZONETOOL_INFO("load screen: zone \"%s\" from \"%s\" (%ux%u)", load_zone.data(), source.data(), pixels.width, pixels.height);
				}
				filesystem::set_fastfile(map_zone);
			}
		}
	}
}
