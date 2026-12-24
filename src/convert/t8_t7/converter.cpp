#include <std_include.hpp>
#include "converter.hpp"

#include <t7/zone/loader.hpp>

#include <game.hpp>

namespace zonetool::t8::converter::t7
{
	namespace
	{
		std::vector<std::string> csv_rows;
		std::set<std::pair<zonetool::t7::XAssetType, std::string>> written;
	}

	void write_asset(const zonetool::t7::XAssetType type, void* header, const std::string& name)
	{
		const auto data = zonetool::t7::write_converted_asset_file({type, header});

		filesystem::file file(zonetool::t7::get_asset_file_path(type, name));
		file.open("wb");
		file.write(data);
		file.close();

		csv_rows.emplace_back(std::format("{},{}", zonetool::t7::type_to_string(type), name));
	}

	void write_stream(const std::uint64_t key, const std::string& data)
	{
		filesystem::file file(std::format("streams/{:016x}.bin", key));
		file.open("wb");
		file.write(data);
		file.close();
	}

	bool mark_written(const zonetool::t7::XAssetType type, const std::string& name)
	{
		return written.emplace(type, name).second;
	}

	std::uint32_t hash_name(const std::string& name)
	{
		std::uint32_t hash{};
		for (const auto c : name)
		{
			hash = hash * 33 ^ static_cast<std::uint8_t>(c);
		}

		return hash;
	}

	void write_csv(const std::string& zone_name)
	{
		std::string text = "template,mp_nuketown_x\n";
		for (const auto& row : csv_rows)
		{
			text += row + "\n";
		}

		filesystem::file file(std::format("zone_source/{}.csv", zone_name));
		file.open("wb");
		file.write(text);
		file.close();
	}

	void clear_csv()
	{
		csv_rows.clear();
		written.clear();
	}
}

namespace zonetool::convert::t8_t7
{
	namespace
	{
		std::map<zonetool::t8::XAssetType, std::size_t> skipped_assets;
		const zonetool::t8::EntityList* zone_entities;
		const zonetool::t8::TriggerList* zone_triggers;

		void clear()
		{
			zonetool::t8::converter::t7::clear_csv();
			skipped_assets.clear();
			zone_entities = nullptr;
			zone_triggers = nullptr;
		}

		void dump_asset(const std::int32_t type, void* header)
		{
			switch (type)
			{
			case zonetool::t8::ASSET_TYPE_PHYSPRESET:
				zonetool::t8::converter::t7::physpreset::dump(static_cast<const zonetool::t8::PhysPreset*>(header));
				break;
			case zonetool::t8::ASSET_TYPE_IMAGE:
				zonetool::t8::converter::t7::image::dump(static_cast<const zonetool::t8::GfxImage*>(header));
				break;
			case zonetool::t8::ASSET_TYPE_XMODEL:
				zonetool::t8::converter::t7::xmodel::dump(static_cast<const zonetool::t8::XModel*>(header));
				break;
			case zonetool::t8::ASSET_TYPE_XMODELMESH:
				break;
			case zonetool::t8::ASSET_TYPE_ENTITYLIST:
				zone_entities = static_cast<const zonetool::t8::EntityList*>(header);
				break;
			case zonetool::t8::ASSET_TYPE_TRIGGERLIST:
				zone_triggers = static_cast<const zonetool::t8::TriggerList*>(header);
				break;
			default:
				skipped_assets[static_cast<zonetool::t8::XAssetType>(type)]++;
				break;
			}
		}

		void setup([[maybe_unused]] const std::filesystem::path& target_game_path)
		{
			clear();
		}

		void finish(const std::string& zone_name)
		{
			if (zone_entities || zone_triggers)
			{
				zonetool::t8::converter::t7::mapents::dump(zone_entities, zone_triggers, zone_name);
			}

			for (const auto& [type, count] : skipped_assets)
			{
				ZONETOOL_WARNING("%zu assets of type %s are not converted", count, zonetool::t8::type_to_string(type));
			}

			zonetool::t8::converter::t7::write_csv(zone_name);
			clear();
		}
	}

	const converter& definition()
	{
		static const converter t8_t7
		{
			.source = "t8",
			.target = "t7",
			.dump_asset = dump_asset,
			.setup = setup,
			.finish = finish,
		};

		return t8_t7;
	}
}
