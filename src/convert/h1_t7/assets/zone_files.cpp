#include <std_include.hpp>
#include "image.hpp"
#include "map_script.hpp"
#include "minimap.hpp"
#include "sound.hpp"
#include "zone_files.hpp"

#include <utils/flags.hpp>
#include <utils/string.hpp>

namespace zonetool::h1::converter::t7::zone_files
{
	namespace
	{
		namespace target = zonetool::t7;

		void write_text(const std::string& path, const std::string& text)
		{
			filesystem::file file(path);
			file.open("wb");
			file.write(text);
			file.close();
		}

		std::string get_display_name(const std::string& map_name) // -display_name <name>, else Shipment from mp_shipment
		{
			auto name = map_name.starts_with("mp_") ? map_name.substr(3) : map_name;
			name[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(name[0])));
			return utils::flags::get_flag("display_name").value_or(name);
		}

		void dump_stream_file(const std::string& zone_name)
		{
			constexpr auto xpak_read = 0x1C4D6; // sub_14264DA10
			target::KeyValuePair pair{};
			pair.unknown0 = xpak_read;
			pair.value = zone_name.data();
			target::KeyValuePairs pairs{zone_name.data(), 1, &pair};
			write_asset(target::ASSET_TYPE_KEYVALUEPAIRS, &pairs, zone_name);
		}

		void dump_display_name(const std::string& zone_name)
		{
			const auto display_name = get_display_name(zone_name);
			const auto upper = utils::string::to_upper(zone_name);
			const std::pair<std::string, std::string> entries[]
			{
				{upper, display_name},
				{upper + "_CAPS", utils::string::to_upper(display_name)},
				{"MPUI_" + upper, display_name},
				{"MPUI_" + upper + "_CAPS", utils::string::to_upper(display_name)},
			};

			for (const auto& [name, value] : entries)
			{
				target::LocalizeEntry entry{value.data(), name.data()};
				write_asset(target::ASSET_TYPE_LOCALIZE_ENTRY, &entry, name);
			}
		}

		void dump_vision(const std::string& zone_name) // the grade is in the LUT, stock maps hold the same neutral vision
		{
			const std::string text = R"(vkTT "6500.000000"
vkTS "0.000000"
vkTC "1.000000 1.000000 1.000000 0.000000"
vkTO "0.000000 0.000000 0.000000"
vkRGB0 "0.000000 0.000000 0.000000"
vkL0 "0.000000"
vkM0 "0.500000"
vkRGB1 "0.229575 0.229575 0.229575"
vkL1 "0.250000"
vkM1 "0.500000"
vkRGB2 "0.464734 0.464734 0.464734"
vkL2 "0.500000"
vkRGB3 "0.722482 0.722482 0.722482"
vkL3 "0.750000"
vkM3 "0.500000"
vkRGB4 "1.000000 1.000000 1.000000"
vkL4 "1.000000"
vkM4 "0.500000"
vkRM "0.000000"
)";
			const auto name = std::format("vision/{}.vision", zone_name);
			target::RawFile vision{name.data(), static_cast<std::int32_t>(text.size()), text.data()};
			write_asset(target::ASSET_TYPE_RAWFILE, &vision, name);
		}

		void dump_language_zone(const std::string& zone_name)
		{
			const auto name = "en_" + zone_name;
			target::KeyValuePairs pairs{name.data(), 0, nullptr};
			write_asset(target::ASSET_TYPE_KEYVALUEPAIRS, &pairs, name);
			write_text(std::format("zone_source/{}.csv", name), std::format("template,en_mp_sector\nkeyvaluepairs,{}\n", name));
		}

		std::uint64_t get_publisher_id(const std::string& zone_name) // BOIII finds a map by this number
		{
			std::uint64_t hash = 0xCBF29CE484222325;
			for (const auto c : "mwr_" + zone_name)
			{
				hash = (hash ^ static_cast<std::uint8_t>(c)) * 0x100000001B3;
			}

			return hash & std::numeric_limits<std::int64_t>::max();
		}

		void dump_workshop_json(const std::string& zone_name)
		{
			write_text(std::format("zone_source/{}.workshop.json", zone_name), std::format("{{\n    \"Description\": \"Converted from Modern Warfare Remastered with ZoneTool\",\n"
				"    \"FolderName\": \"{}\",\n    \"PublisherID\": \"{}\",\n    \"Tags\": \"Map,Multiplayer\",\n    \"Title\": \"{}\",\n    \"Type\": \"map\"\n}}\n",
				zone_name, get_publisher_id(zone_name), get_display_name(zone_name)));
		}

		bool write_picture(const DirectX::ScratchImage& picture, const std::filesystem::path& path)
		{
			std::filesystem::create_directories(path.parent_path());
			CoInitializeEx(nullptr, COINIT_MULTITHREADED); // no CoUninitialize, DirectXTex keeps its WIC factory
			const auto& codec = DirectX::GetWICCodec(DirectX::WIC_CODEC_PNG);
			return SUCCEEDED(DirectX::SaveToWICFile(*picture.GetImage(0, 0, 0), DirectX::WIC_FLAGS_FORCE_RGB, codec, path.wstring().data()));
		}

		void dump_loading_picture(const std::string& zone_name)
		{
			const auto name = "loadscreen_" + zone_name;
			const auto* source = static_cast<const GfxImage*>(db_find_asset(ASSET_TYPE_IMAGE, name));
			const auto picture = source ? image::load(source, DXGI_FORMAT_R8G8B8A8_UNORM) : std::nullopt;
			const auto folder = std::filesystem::path(filesystem::get_dump_path()) / "zone_source";
			if (!picture || !write_picture(*picture, folder / (zone_name + ".loadingimage.png")) || !write_picture(*picture, folder / (zone_name + ".previewimage.png")))
			{
				ZONETOOL_WARNING("zone \"%s\": the loading picture \"%s\" is not written", zone_name.data(), name.data());
			}
		}
	}

	void dump(const map_source& map)
	{
		map_script::dump(map);
		minimap::dump(map);
		sound::dump(map);
		dump_stream_file(map.name);
		dump_display_name(map.name);
		dump_vision(map.name);
		dump_language_zone(map.name);
		dump_workshop_json(map.name);
		dump_loading_picture(map.name);
	}
}
