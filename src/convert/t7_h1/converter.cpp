#include <std_include.hpp>
#include "converter.hpp"
#include "assets/aipaths.hpp"

#include <game.hpp>
#include <iw7_h1/converter.hpp>
#include <t7/xpak.hpp>
#include <t7/zone/loader.hpp>
#include <t7_iw7/include.hpp>
#include <t7_iw7/map_common.hpp>
#include <t7_iw7/assets/exposure_zones.hpp>
#include <t7_iw7/assets/material.hpp>
#include <t7_iw7/assets/world_material.hpp>
#include <t7_iw7/assets/xmodel.hpp>

namespace zonetool::convert::t7_h1
{
	namespace
	{
		namespace source = zonetool::t7;
		namespace stage = zonetool::t7::converter::iw7;
		namespace target = zonetool::t7::converter::h1;

		struct used_material
		{
			const source::Material* material;
			std::string name;
			bool model;
		};

		const source::GfxWorld* world;
		const source::NavMeshData* navmesh;
		const source::MapEnts* map_ents;
		std::vector<const source::XModel*> models;
		std::vector<const source::Material*> volume_decals;
		std::vector<used_material> used_materials;
		std::unordered_set<std::string> names;

		void dump_asset(const std::int32_t type, void* header)
		{
			switch (type)
			{
			case source::ASSET_TYPE_GFXWORLD:
				world = static_cast<const source::GfxWorld*>(header);
				break;
			case source::ASSET_TYPE_MAP_ENTS:
				map_ents = static_cast<const source::MapEnts*>(header);
				break;
			case source::ASSET_TYPE_NAVMESH:
				navmesh = static_cast<const source::NavMeshData*>(header);
				break;
			case source::ASSET_TYPE_XMODEL:
				models.push_back(static_cast<const source::XModel*>(header));
				break;
			case source::ASSET_TYPE_MATERIAL:
				if (const auto* material = static_cast<const source::Material*>(header); std::string_view(material->name).starts_with("vd/"))
				{
					volume_decals.push_back(material);
				}
				break;
			default:
				break;
			}
		}

		void setup(const std::filesystem::path& target_game_path)
		{
			zonetool::iw7::converter::h1::techset::set_h1_folder(target_game_path);
			source::set_resolve_references(true);
		}

		void add_material(const source::Material* material, const std::string& name, const bool model)
		{
			if (material && !name.empty() && names.insert(name).second)
			{
				used_materials.emplace_back(material, name, model);
				target::material::add_decal_layer(material);
			}
		}

		void add_model_materials(const source::XModel* model)
		{
			for (const auto* material : stage::xmodel::materials(model))
			{
				add_material(material, stage::material::get_converted_name(const_cast<source::Material*>(material)), true);
			}
		}

		void finish(const std::string& zone_name)
		{
			if (world)
			{
				stage::exposure_zones::build(world);
				stage::world_material::measure_rel_hdr_exposure(world);
				for (auto i = 0; i < world->surfaceCount; i++)
				{
					const auto* material = world->dpvs.surfaces[i].material;
					add_material(material, material ? material->name : "", false);
				}

				for (auto i = 0u; i < world->dpvs.smodelCount; i++)
				{
					add_model_materials(world->dpvs.smodelDrawInsts[i].model);
				}
			}

			if (navmesh)
			{
				target::aipaths::dump(navmesh, zone_name);
			}

			for (const auto* material : volume_decals)
			{
				add_material(material, material->name, false);
			}

			for (const auto* model : stage::map::placed_entity_models(map_ents))
			{
				add_model_materials(model);
			}

			for (const auto* model : models)
			{
				add_model_materials(model);
			}

			for (const auto& used : used_materials)
			{
				target::material::dump(used.material, used.name, used.model);
			}

			target::material::finish();
			zonetool::iw7::converter::h1::write_csv(zone_name);
			source::xpak::clear();
		}

		std::vector<std::string> required_zones(const std::string& zone_name)
		{
			return {"core_pre_gfx", "core_gfx", "core_common", "core_ui", "core_frontend", "core_specialists", "core_patch", "mp_common", "mp_patch",
				"en_" + zone_name};
		}
	}

	const converter& definition()
	{
		static const converter t7_h1
		{
			.source = "t7",
			.target = "h1",
			.dump_asset = dump_asset,
			.setup = setup,
			.finish = finish,
			.required_zones = required_zones,
		};

		return t7_h1;
	}
}
