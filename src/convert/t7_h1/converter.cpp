#include <std_include.hpp>
#include "converter.hpp"
#include "assets/aipaths.hpp"
#include "assets/atmosphere.hpp"
#include "assets/clipmap.hpp"
#include "assets/comworld.hpp"
#include "assets/decal_order.hpp"
#include "assets/effects.hpp"
#include "assets/gfxworld.hpp"
#include "assets/glass.hpp"
#include "assets/mapents.hpp"
#include "assets/pool_limits.hpp"
#include "assets/scripts.hpp"
#include "assets/scripts/script_entities.hpp"
#include "assets/siege_props.hpp"
#include "assets/wind.hpp"
#include "assets/sound.hpp"
#include "assets/weapon.hpp"
#include "assets/world_light.hpp"
#include "assets/xanim.hpp"
#include "assets/xmodel.hpp"

#include <game.hpp>
#include <iw7_h1/converter.hpp>
#include <t7/xpak.hpp>
#include <t7/zone/loader.hpp>
#include <t7/surface_shader.hpp>
#include <t7_iw7/include.hpp>
#include <t7_iw7/forward_surface.hpp>
#include <t7_iw7/map_common.hpp>
#include <t7_iw7/assets/exposure_zones.hpp>
#include <t7_iw7/assets/glass.hpp>
#include <t7_iw7/assets/light_cookies.hpp>
#include <t7_iw7/assets/material.hpp>
#include <t7_iw7/assets/material_texture.hpp>
#include <t7_iw7/assets/sound.hpp>
#include <t7_iw7/assets/volume_decals.hpp>
#include <t7_iw7/assets/world_material.hpp>
#include <t7_iw7/assets/world_material_bake.hpp>
#include <t7_iw7/assets/xmodel.hpp>

#include <utils/string.hpp>

namespace zonetool::t7::converter::h1
{
	std::string bsp_name(const map_source& source)
	{
		return std::format("maps/mp/{}.d3dbsp", source.map);
	}

	void add_csv_row(const std::string_view type, const std::string_view name, const bool referenced)
	{
		zonetool::iw7::converter::h1::add_csv_row(type, name, referenced);
	}

	bool has_module(const std::string_view name)
	{
		const auto* modules = iw7::option("direct");
		return !modules || std::ranges::contains(utils::string::split(modules, '+'), name);
	}
}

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

		target::map_source map;
		std::vector<const source::Material*> volume_decals;
		std::vector<target::gfxworld::world_surface> world_surfaces;
		std::vector<used_material> used_materials;
		std::unordered_set<std::string> names;

		void dump_asset(const std::int32_t type, void* header)
		{
			switch (type)
			{
			case source::ASSET_TYPE_GFXWORLD:
				map.gfx_world = static_cast<const source::GfxWorld*>(header);
				break;
			case source::ASSET_TYPE_COMWORLD:
				map.com_world = static_cast<const source::ComWorld*>(header);
				break;
			case source::ASSET_TYPE_CLIPMAP:
				map.clip_map = static_cast<const source::clipMap_t*>(header);
				break;
			case source::ASSET_TYPE_GAMEWORLD:
				map.game_world = static_cast<const source::GameWorld*>(header);
				break;
			case source::ASSET_TYPE_MAP_ENTS:
				map.map_ents = static_cast<const source::MapEnts*>(header);
				break;
			case source::ASSET_TYPE_NAVMESH:
				map.navmesh = static_cast<const source::NavMeshData*>(header);
				break;
			case source::ASSET_TYPE_GLASSES:
				map.glasses = static_cast<const source::Glasses*>(header);
				break;
			case source::ASSET_TYPE_XMODEL:
				map.models.push_back(static_cast<const source::XModel*>(header));
				break;
			case source::ASSET_TYPE_XANIMPARTS:
				map.anims.push_back(static_cast<const source::XAnimParts*>(header));
				break;
			case source::ASSET_TYPE_FX:
				map.effects.push_back(static_cast<const source::FxEffectDef*>(header));
				break;
			case source::ASSET_TYPE_WEAPON:
				target::weapon::add(static_cast<const source::WeaponVariantDef*>(header));
				break;
			case source::ASSET_TYPE_MATERIAL:
				map.materials.push_back(static_cast<const source::Material*>(header));
				if (std::string_view(map.materials.back()->name).starts_with("vd/"))
				{
					volume_decals.push_back(map.materials.back());
				}
				break;
			default:
				map.others.emplace_back(type, header);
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
			}
		}

		void add_model_materials(const source::XModel* model)
		{
			for (const auto* material : stage::xmodel::materials(model))
			{
				add_material(material, stage::material::get_converted_name(const_cast<source::Material*>(material)), true);
			}
		}

		void make_world_surfaces()
		{
			if (map.gfx_world && world_surfaces.empty())
			{
				world_surfaces = target::gfxworld::make_surfaces(map);
				target::decal_order::build(map, world_surfaces);
			}
		}

		void dump_materials()
		{
			const auto* world = map.gfx_world;
			if (world)
			{
				stage::exposure_zones::build(world);
				stage::world_material::measure_rel_hdr_exposure(world);
				for (auto i = 0; i < world->surfaceCount; i++)
				{
					const auto* material = world->dpvs.surfaces[i].material;
					add_material(material, material ? material->name : "", false);
				}

				make_world_surfaces();
				for (const auto& surface : world_surfaces)
				{
					add_material(surface.source_material, surface.material, false);
				}

				for (auto i = 0u; i < world->dpvs.smodelCount; i++)
				{
					add_model_materials(world->dpvs.smodelDrawInsts[i].model);
				}
			}

			for (const auto* material : volume_decals)
			{
				add_material(material, material->name, false);
			}

			for (const auto* material : stage::glass::materials(map.glasses))
			{
				add_material(material, target::glass::get_material_name(material), true);
			}

			for (const auto* model : stage::map::placed_entity_models(map.map_ents))
			{
				add_model_materials(model);
			}

			for (const auto& used : used_materials)
			{
				target::material::dump(used.material, used.name, used.model);
			}
		}

		void dump_listed_materials()
		{
			for (const auto* model : map.models)
			{
				add_model_materials(model);
			}

			target::decal_order::build(map, world_surfaces);
			for (const auto* material : map.materials)
			{
				const std::string_view name = material->name;
				const auto world = name.starts_with("wc/") || name.starts_with("vd/");
				add_material(material, world ? material->name : stage::material::get_converted_name(const_cast<source::Material*>(material)), !world);
			}

			for (const auto& used : used_materials)
			{
				target::material::dump(used.material, used.name, used.model);
			}
		}

		void dump_listed_models()
		{
			for (const auto* model : map.models)
			{
				target::xmodel::use(model);
			}

			for (const auto* anim : map.anims)
			{
				target::xanim::use(anim);
			}
		}

		void dump_listed_effects()
		{
			for (const auto* effect : map.effects)
			{
				target::effects::use(effect);
			}

			target::effects::finish();
		}

		using dump_step = std::pair<std::string_view, void(*)()>;

		std::vector<dump_step> get_modules()
		{
			if (!map.gfx_world && !target::weapon::is_empty())
			{
				return
				{
					{"weapons", [] { target::weapon::dump(map.zone); }},
					{"effects", target::effects::finish},
					{"sound", [] { target::sound::dump(map); }},
					{"materials", target::material::finish},
				};
			}

			if (!map.gfx_world)
			{
				return
				{
					{"materials", dump_listed_materials},
					{"models", dump_listed_models},
					{"effects", dump_listed_effects},
					{"sound", [] { target::sound::dump(map); }},
					{"materials", target::material::finish},
				};
			}

			return
			{
				{"materials", dump_materials},
				{"world", []
				{
					make_world_surfaces();
					target::gfxworld::dump(map, std::move(world_surfaces));
				}},
				{"lights", [] { target::comworld::dump(map); }},
				{"atmosphere", [] { target::atmosphere::dump(map); }},
				{"collision", [] { target::clipmap::dump(map); }},
				{"entities", [] { target::mapents::dump(map); }},
				{"effects", [] { target::effects::dump(map); }},
				{"scripts", [] { target::scripts::dump(map); }},
				{"effects", [] { target::effects::finish(); }},
				{"sound", [] { target::sound::dump(map); }},
				{"models", [] { target::xmodel::finish(map); }},
				{"materials", target::material::finish},
			};
		}

		void clear()
		{
			map = {};
			volume_decals.clear();
			used_materials.clear();
			names.clear();
			world_surfaces.clear();
			target::aipaths::clear();
			target::atmosphere::clear();
			target::comworld::clear();
			target::decal_order::clear();
			target::effects::clear();
			target::mapents::clear();
			target::material::clear();
			target::siege_props::clear();
			target::scripts::clear();
			target::sound::clear();
			target::world_light::clear();
			target::xanim::clear();
			target::xmodel::clear();
			stage::exposure_zones::clear();
			stage::forward_surface::clear();
			stage::sound::clear();
			stage::world_material::clear();
			stage::xmodel::clear();
			stage::xmodel_mesh::clear();
			source::surface_shader::clear();
			source::xpak::clear();
		}

		void dump_menu_images()
		{
			const auto* image_names = source::converter::iw7::option("menu_images");
			for (const auto& name : image_names ? utils::string::split(image_names, '+') : std::vector<std::string>{})
			{
				const auto* image = stage::find_asset<source::GfxImage>(source::ASSET_TYPE_IMAGE, name.data());
				const auto written = image ? target::material::use_image(image) : "";
				if (written.empty())
				{
					ZONETOOL_WARNING("Image \"%s\" is not converted", name.data());
				}
			}
		}

		void finish(const std::string& zone_name)
		{
			const auto _ = gsl::finally(clear);
			map.zone = zone_name;
			const auto* map_name = source::converter::iw7::option("h1_map_name");
			map.map = map_name ? map_name : zone_name;
			if (map.gfx_world)
			{
				stage::volume_decals::load_mesh_techsets(map.gfx_world);
				target::scripts::script_entities::apply(map);
				target::material::use_map_probes();
				if (const stage::light_cookies::sun_clouds clouds(map.gfx_world); clouds.has_image())
				{
					target::material::use_cloud_shadows(clouds, map.map);
				}

				target::material::use_weather(map);
				target::xmodel::merge_scene_bones(map);
				target::xmodel::use_static_props(map.clip_map);
				target::wind::read_weather(map);
			}
			else
			{
				target::material::use_scene_glow();
				stage::world_material::bake::set_rel_hdr_exposure({}, 429.5f); // sprites: daylight of mp_nuketown_x
			}

			dump_menu_images();

			std::string failed;
			for (const auto& [name, dump_module] : get_modules())
			{
				if (target::has_module(name))
				{
					ZONETOOL_INFO("t7 to h1: %s", name.data());
					try
					{
						dump_module();
					}
					catch (const std::exception& e)
					{
						ZONETOOL_ERROR("t7 to h1: %s stopped: %s", name.data(), e.what());
						failed += std::format(" {}", name);
					}
				}
			}

			zonetool::iw7::converter::h1::write_csv(zone_name);
			if (map.gfx_world && target::has_module("scripts"))
			{
				target::scripts::finish(map);
			}

			if (!failed.empty())
			{
				throw std::runtime_error("not converted:" + failed);
			}

			target::pool_limits::check(zone_name);
		}

		std::vector<std::string> required_zones(const std::string& zone_name)
		{
			return {"core_pre_gfx", "core_gfx", "core_common", "core_ui", "core_frontend", "core_specialists", "core_patch", "mp_common", "mp_patch", "en_core_patch",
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
