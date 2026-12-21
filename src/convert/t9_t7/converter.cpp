#include <std_include.hpp>
#include "converter.hpp"

#include <t7/zone/loader.hpp>

#include <game.hpp>

namespace zonetool::t9::converter::t7
{
	namespace
	{
		std::vector<std::string> csv_rows;
		std::unordered_set<std::string> written;
	}

	bool mark_written(const zonetool::t7::XAssetType type, const std::string& name)
	{
		return written.emplace(std::format("{},{}", static_cast<int>(type), name)).second;
	}

	void write_asset(const zonetool::t7::XAssetType type, void* header, const std::string& name)
	{
		try
		{
			const auto data = zonetool::t7::write_converted_asset_file({type, header});

			filesystem::file file(zonetool::t7::get_asset_file_path(type, name));
			file.open("wb");
			file.write(data);
			file.close();

			csv_rows.emplace_back(std::format("{},{}", zonetool::t7::type_to_string(type), name));
		}
		catch (const std::exception& e)
		{
			ZONETOOL_ERROR("Failed to write %s \"%s\": %s", zonetool::t7::type_to_string(type), name.data(), e.what());
		}
	}

	void write_stream(const std::uint64_t key, const std::string& data)
	{
		filesystem::file file(std::format("streams/{:016x}.bin", key));
		file.open("wb");
		file.write(data);
		file.close();
	}

	void dump_xpak_list(const std::string& zone_name)
	{
		utils::memory::allocator allocator;
		auto* pairs = allocator.allocate<zonetool::t7::KeyValuePairs>();
		pairs->name = allocator.duplicate_string(zone_name);
		pairs->numVariables = 1;
		pairs->keyValuePairs = allocator.allocate_array<zonetool::t7::KeyValuePair>(1);
		pairs->keyValuePairs[0].unknown0 = 0x1C4D6; // xpak_read (sub_14264DA10)
		pairs->keyValuePairs[0].value = pairs->name;
		write_asset(zonetool::t7::ASSET_TYPE_KEYVALUEPAIRS, pairs, zone_name);
	}

	void write_csv(const std::string& zone_name)
	{
		if (csv_rows.empty())
		{
			return;
		}

		auto text = std::string("template,core_common\n");
		for (const auto& row : csv_rows)
		{
			text += row + "\n";
		}

		filesystem::file csv(zone_name + ".csv");
		csv.open("wb");
		csv.write(text);
		csv.close();

		csv_rows.clear();
		written.clear();
	}
}

namespace zonetool::convert::t9_t7
{
	namespace
	{
		const zonetool::t9::Districts* zone_districts = nullptr;
		const zonetool::t9::ClipMap* zone_clip_map = nullptr;
		const zonetool::t9::EntityList* zone_entities = nullptr;
		const zonetool::t9::TriggerList* zone_triggers = nullptr;
		const zonetool::t9::TerrainGfx* zone_terrain = nullptr;

		void dump_asset(const std::int32_t type, void* header)
		{
			namespace target = zonetool::t9::converter::t7;

			switch (type)
			{
			case zonetool::t9::ASSET_TYPE_IMAGE:
				target::image::dump(static_cast<zonetool::t9::GfxImage*>(header));
				break;
			case zonetool::t9::ASSET_TYPE_XMODEL:
				target::xmodel::dump(static_cast<zonetool::t9::XModel*>(header));
				break;
			case zonetool::t9::ASSET_TYPE_DISTRICTS:
				zone_districts = static_cast<zonetool::t9::Districts*>(header);
				break;
			case zonetool::t9::ASSET_TYPE_CLIP_MAP:
				zone_clip_map = static_cast<zonetool::t9::ClipMap*>(header);
				break;
			case zonetool::t9::ASSET_TYPE_TERRAINGFX:
				zone_terrain = static_cast<zonetool::t9::TerrainGfx*>(header);
				break;
			case zonetool::t9::ASSET_TYPE_ENTITYLIST:
				zone_entities = static_cast<zonetool::t9::EntityList*>(header);
				break;
			case zonetool::t9::ASSET_TYPE_TRIGGERLIST:
				zone_triggers = static_cast<zonetool::t9::TriggerList*>(header);
				break;
			default:
				break;
			}
		}

		void setup(const std::filesystem::path& target_game_path)
		{
			zonetool::t9::converter::t7::material::set_bo3_folder(target_game_path);
		}

		void finish(const std::string& zone_name)
		{
			if (zone_districts)
			{
				const auto light_count = zonetool::t9::converter::t7::comworld::dump(zone_districts, zone_name);
				zonetool::t9::converter::t7::gfxworld::dump(zone_districts, zone_name, light_count, zone_clip_map ? zone_clip_map->regionList : nullptr, zone_terrain);
				zonetool::t9::converter::t7::minimap::dump(zone_districts, zone_entities, zone_clip_map ? zone_clip_map->regionList : nullptr,
					zonetool::t9::converter::t7::material::find_terrain_material(zone_terrain), zone_name);
				zonetool::t9::converter::t7::script::dump(zone_name);
			}

			std::optional<zonetool::t9::converter::t7::clipmap::ground_query> ground;
			if (zone_clip_map)
			{
				ground = zonetool::t9::converter::t7::clipmap::dump(zone_clip_map, zone_name);
			}

			if (zone_entities)
			{
				zonetool::t9::converter::t7::mapents::dump(zone_entities, zone_triggers, ground ? &*ground : nullptr, zone_name);
			}

			zone_districts = nullptr;
			zone_clip_map = nullptr;
			zone_entities = nullptr;
			zone_triggers = nullptr;
			zone_terrain = nullptr;
			zonetool::t9::converter::t7::dump_xpak_list(zone_name);
			zonetool::t9::converter::t7::write_csv(zone_name);
			zonetool::t9::converter::t7::image::clear();
		}

		std::vector<std::string> required_zones(const std::string& zone_name)
		{
			return {"core_bootstrap", "core_common", "mp_common", "ww_core_common", "ww_mp_common", "ww_" + zone_name, "techset_core_bootstrap", "techset_core_common",
				"techset_" + zone_name};
		}
	}

	const converter& definition()
	{
		static const converter t9_t7
		{
			.source = "t9",
			.target = "t7",
			.dump_asset = dump_asset,
			.setup = setup,
			.finish = finish,
			.required_zones = required_zones,
		};

		return t9_t7;
	}
}
