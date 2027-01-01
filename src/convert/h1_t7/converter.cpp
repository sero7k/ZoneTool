#include <std_include.hpp>
#include "converter.hpp"

#include <game.hpp>

namespace zonetool::convert::h1_t7
{
	namespace
	{
		namespace source = zonetool::h1;
		namespace target = zonetool::h1::converter::t7;

		std::mutex dump_mutex;
		target::map_source map{};
		std::vector<const source::GfxImage*> images;
		std::vector<const source::Material*> materials;
		std::vector<const source::XModel*> models;

		void dump_asset(const std::int32_t type, void* header)
		{
			std::lock_guard lock(dump_mutex);

			switch (type)
			{
			case source::ASSET_TYPE_IMAGE:
				images.push_back(static_cast<const source::GfxImage*>(header));
				break;
			case source::ASSET_TYPE_MATERIAL:
				materials.push_back(static_cast<const source::Material*>(header));
				break;
			case source::ASSET_TYPE_XMODEL:
				models.push_back(static_cast<const source::XModel*>(header));
				break;
			case source::ASSET_TYPE_GFXWORLD:
				map.gfx_world = static_cast<const source::GfxWorld*>(header);
				break;
			case source::ASSET_TYPE_COMWORLD:
				map.com_world = static_cast<const source::ComWorld*>(header);
				break;
			case source::ASSET_TYPE_CLIPMAP:
				map.clip_map = static_cast<const source::clipMap_t*>(header);
				break;
			case source::ASSET_TYPE_MAP_ENTS:
				map.map_ents = static_cast<const source::MapEnts*>(header);
				break;
			case source::ASSET_TYPE_GLASSWORLD:
				map.glass_world = static_cast<const source::GlassWorld*>(header);
				break;
			case source::ASSET_TYPE_FXWORLD:
				map.fx_world = static_cast<const source::FxWorld*>(header);
				break;
			case source::ASSET_TYPE_PATHDATA:
				map.path_data = static_cast<const source::PathData*>(header);
				break;
			case source::ASSET_TYPE_PHYSWORLDMAP:
				map.phys_world = static_cast<const source::PhysWorld*>(header);
				break;
			default:
				break;
			}
		}

		void setup(const std::filesystem::path& target_game_path)
		{
			target::output::set_t7_folder(target_game_path);
		}

		void dump_map()
		{
			const auto light_count = target::comworld::dump(map);
			target::gfxworld::dump(map, light_count);
			target::layer_data::dump();
			target::clipmap::dump(map);
			target::mapents::dump(map);
			target::grading::dump(map);
			target::zone_files::dump(map);
		}

		void dump_listed_assets()
		{
			for (const auto* image : images)
			{
				target::image::dump(image);
			}

			for (const auto* material : materials)
			{
				target::material::dump(material);
			}

			for (const auto* model : models)
			{
				target::xmodel::dump(model);
			}
		}

		void finish(const std::string& zone_name)
		{
			map.name = zone_name;
			const auto is_map = map.gfx_world != nullptr;
			if (is_map) // a map converts what it uses
			{
				dump_map();
			}
			else
			{
				dump_listed_assets();
			}

			target::output::finish(zone_name, is_map);
			map = {};
			images.clear();
			materials.clear();
			models.clear();
		}

		std::vector<std::string> required_zones(const std::string& zone_name)
		{
			return {"code_post_gfx_mp", "patch_code_post_gfx_mp", "techsets_common_core_mp", "techsets_common_mp", "common_core_mp", "common_mp", "patch_common_mp",
				"techsets_" + zone_name, "patch_" + zone_name, "eng_patch_" + zone_name, zone_name + "_path", zone_name + "_load"};
		}
	}

	const converter& definition()
	{
		static const converter h1_t7
		{
			.source = "h1",
			.target = "t7",
			.dump_asset = dump_asset,
			.setup = setup,
			.finish = finish,
			.required_zones = required_zones,
		};

		return h1_t7;
	}
}
