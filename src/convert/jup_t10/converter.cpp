#include <std_include.hpp>
#include "converter.hpp"

#include <game.hpp>
#include <io/game_files.hpp>

namespace zonetool::t10
{
	const game& definition();
}

namespace zonetool::jup::converter::t10
{
	namespace
	{
		std::vector<std::string> csv_rows;
		std::vector<std::pair<std::string, std::string>> server_assets;
		std::filesystem::path target_folder;

		int csv_type_tier(const std::string_view type)
		{
			if (type == "image" || type == "rawfile" || type == "stringtable" || type == "keyvaluepairs" ||
				type == "netconststrings" || type == "xanimcurve" || type == "fogspline" || type == "iesprofile" ||
				type == "lightstate" || type == "xmodelsurfs" || type == "xmodeldetailcollision" ||
				type == "physicsfxshape" || type == "physicssfxeventasset" || type == "decalvolumemask" ||
				type == "gfxumbratome" || type == "edgelist" || type == "collisiontile" || type == "techset" ||
				type == "sndasset" || type == "dynamicbones")
			{
				return 0;
			}
			if (type == "lightdef" || type == "decalvolumematerial" || type == "physicsasset" ||
				type == "soundbank" || type == "soundbanktransient" || type == "gradingclut")
			{
				return 1;
			}
			if (type == "material")
			{
				return 2;
			}
			if (type == "xmodel" || type == "scriptbrushmodel")
			{
				return 3;
			}
			if (type == "particlesystem")
			{
				return 4;
			}
			if (type == "scriptable" || type == "watersystem" || type == "watervis" || type == "surfacefx" ||
				type == "impacttypetoimpactfxtable")
			{
				return 5;
			}
			if (type == "glass_map" || type == "com_map" || type == "fx_map_trzone" || type == "gfx_map_trzone" ||
				type == "map_ents_trzone" || type == "dynentitylist" || type == "map_game_objects" ||
				type == "map_fx_objects")
			{
				return 6;
			}
			if (type == "gfx_map" || type == "fx_map" || type == "map_ents")
			{
				return 7;
			}
			if (type == "col_map")
			{
				return 8;
			}
			if (type == "streaminginfo")
			{
				return 9;
			}

			return 10;
		}

		void write_text(const std::string& name, const std::string& text)
		{
			filesystem::file file(name);
			file.open("wb");
			file.write(text);
			file.close();
		}
	}

	const std::filesystem::path& t10_folder()
	{
		return target_folder;
	}

	void set_t10_folder(const std::filesystem::path& folder)
	{
		target_folder = folder;
	}

	bool has_t10_zone(const std::string& name)
	{
		auto previous_files = game_files::exchange(zonetool::t10::definition().open_files(target_folder));
		const auto _ = gsl::finally([&previous_files] { game_files::set(std::move(previous_files)); });
		return game_files::find_zone(name).has_value();
	}

	t10_zone load_t10_zone(const std::string& name, const zonetool::t10::load_stop& stop)
	{
		auto previous_files = game_files::exchange(zonetool::t10::definition().open_files(target_folder));
		const auto _ = gsl::finally([&previous_files] { game_files::set(std::move(previous_files)); });

		const auto path = game_files::find_zone(name);
		if (!path)
		{
			throw std::runtime_error(std::format("the T10 zone {} is missing", name));
		}

		t10_zone result{.db = db_create()};
		db_scope scope(*result.db);
		result.zone = zonetool::t10::load_zone(*path, stop);
		return result;
	}

	void add_csv_row(const std::string_view type, const std::string_view name)
	{
		auto row = std::format("{},{}", type, name);
		if (std::ranges::find(csv_rows, row) == csv_rows.end())
		{
			csv_rows.emplace_back(std::move(row));
		}
	}

	void add_server_asset(const std::string_view type, const std::string_view name)
	{
		server_assets.emplace_back(type, name);
	}

	void write_server_csv(const std::string& zone_name)
	{
		if (server_assets.empty())
		{
			return;
		}

		std::string text;
		for (const auto& [type, name] : server_assets)
		{
			if (const auto rename = std::format("rename,{},{}\n", name, zone_name); !text.contains(rename))
			{
				text += rename;
			}

			text += std::format("{},{}\n", type, name);
		}

		write_text("srv_" + zone_name + ".csv", text);
		server_assets.clear();
	}

	void write_csv(const std::string& zone_name)
	{
		if (csv_rows.empty())
		{
			return;
		}

		std::ranges::stable_sort(csv_rows, [](const std::string& a, const std::string& b)
		{
			const auto type_of = [](const std::string& row) -> std::string_view
			{
				const auto comma = row.find(',');
				return comma == std::string::npos ? std::string_view(row) : std::string_view(row).substr(0, comma);
			};

			return csv_type_tier(type_of(a)) < csv_type_tier(type_of(b));
		});

		std::string text;
		for (const auto& row : csv_rows)
		{
			text += row + "\n";
		}

		write_text(zone_name + ".csv", text);
		csv_rows.clear();
	}
}

namespace zonetool::convert::jup_t10
{
	namespace
	{
		std::map<std::int32_t, std::size_t> skipped_types;

		template <typename S>
		S* header_as(void* header)
		{
			return static_cast<S*>(header);
		}

		void dump_asset(const std::int32_t type, void* header)
		{
			namespace source = zonetool::jup;
			namespace target = zonetool::jup::converter::t10;

			switch (type)
			{
#define CONVERT_SAME_LAYOUT(type_, class_, struct_) \
			case source::type_: \
				target::same_layout::dump<zonetool::t10::class_, zonetool::t10::struct_>(header_as<source::struct_>(header), zonetool::t10::type_); \
				break;
			JUP_T10_SAME_LAYOUT_ASSETS(CONVERT_SAME_LAYOUT)
#undef CONVERT_SAME_LAYOUT
			case source::ASSET_TYPE_NET_CONST_STRINGS:
				target::netconststrings::dump(header_as<source::NetConstStrings>(header));
				break;
			case source::ASSET_TYPE_MATERIAL:
				target::material::dump(header_as<source::Material>(header));
				break;
			case source::ASSET_TYPE_DECAL_VOLUME_MATERIAL:
				target::material::dump(header_as<source::GfxDecalVolumeMaterial>(header));
				break;
			case source::ASSET_TYPE_IMAGE:
				target::gfximage::dump(header_as<source::GfxImage>(header));
				break;
			case source::ASSET_TYPE_PHYSICSASSET:
				target::physics::dump(header_as<source::PhysicsAsset>(header));
				break;
			case source::ASSET_TYPE_PHYSICS_FX_SHAPE:
				target::physics::dump(header_as<source::PhysicsFXShape>(header));
				break;
			case source::ASSET_TYPE_XMODEL:
				target::xmodel::dump(header_as<source::XModel>(header));
				break;
			case source::ASSET_TYPE_XANIM_DYNAMICBONES:
				target::dynamicbones::dump(header_as<source::XAnimDynamicBones>(header));
				break;
			case source::ASSET_TYPE_NAVMESH:
				target::navmesh::dump(header_as<source::NavMeshData>(header));
				break;
			case source::ASSET_TYPE_PATHDATA:
				target::pathdata::dump(header_as<source::PathData>(header));
				break;
			case source::ASSET_TYPE_XMODEL_SURFS:
				target::xsurface::dump(header_as<source::XModelSurfs>(header));
				break;
			case source::ASSET_TYPE_CLIPMAP:
				target::clipmap::dump(header_as<source::clipMap_t>(header));
				break;
			case source::ASSET_TYPE_MAP_ENTS:
				target::mapents::dump(header_as<source::MapEnts>(header));
				break;
			case source::ASSET_TYPE_MAP_ENTS_TRZONE:
				target::mapents::dump(header_as<source::MapEntsTrZone>(header));
				break;
			case source::ASSET_TYPE_EDGE_LIST:
				target::mapents::dump(header_as<source::MapEdgeList>(header));
				break;
			case source::ASSET_TYPE_FXWORLD:
				target::fxworld::dump(header_as<source::FxWorld>(header));
				break;
			case source::ASSET_TYPE_FXWORLD_TRANSIENT_ZONE:
				target::fxworld::dump(header_as<source::FxWorldTransientZone>(header));
				break;
			case source::ASSET_TYPE_GLASSWORLD:
				target::fxworld::dump(header_as<source::GlassWorld>(header));
				break;
			case source::ASSET_TYPE_WATERSYSTEM:
				target::fxworld::dump(header_as<source::WaterSystem>(header));
				break;
			case source::ASSET_TYPE_WATERVIS:
				target::fxworld::dump(header_as<source::WaterVis>(header));
				break;
			case source::ASSET_TYPE_VFX:
				target::fxworld::dump(header_as<source::ParticleSystemDef>(header));
				break;
			case source::ASSET_TYPE_SCRIPTABLE:
				target::mapents::dump(header_as<source::ScriptableDef>(header));
				break;
			case source::ASSET_TYPE_SNDASSET:
				target::mapents::dump(header_as<source::SndAsset>(header));
				break;
			case source::ASSET_TYPE_SOUND_BANK:
				target::mapents::dump(header_as<source::SndBank>(header));
				break;
			case source::ASSET_TYPE_SOUND_BANK_TRANSIENT:
				target::mapents::dump(header_as<source::SndBankTransient>(header));
				break;
			case source::ASSET_TYPE_STREAMING_INFO:
				target::streaminginfo::dump(header_as<source::StreamingInfo>(header));
				break;
			case source::ASSET_TYPE_DYN_ENTITY_LIST:
				target::dynentitylist::dump(header_as<source::DynEntityList>(header));
				break;
			case source::ASSET_TYPE_KEY_VALUE_PAIRS:
				target::keyvaluepairs::dump(header_as<source::KeyValuePairs>(header));
				break;
			case source::ASSET_TYPE_COMWORLD:
				target::comworld::dump(header_as<source::ComWorld>(header));
				break;
			case source::ASSET_TYPE_IESPROFILE:
				target::comworld::dump_ies_profile(header_as<source::GfxLightIesProfile>(header));
				break;
			case source::ASSET_TYPE_GFXWORLD:
				target::gfxworld::dump(header_as<source::GfxWorld>(header));
				break;
			case source::ASSET_TYPE_GFXWORLD_TRANSIENT_ZONE:
				target::gfxworld::dump(header_as<source::GfxWorldTransientZone>(header));
				break;
			case source::ASSET_TYPE_XMODEL_DETAIL_COLLISION:
				target::physics::dump(header_as<source::XModelDetailCollision>(header));
				break;
			case source::ASSET_TYPE_VTM_SURFACEMAPSDATA:
				target::collisiontile::dump(header_as<source::VtmSurfaceMapsData>(header));
				break;
			case source::ASSET_TYPE_IMPACTTYPETOIMPACTFXTABLE:
				target::impactfx::dump(header_as<source::ImpactTypeToImpactFxTable>(header));
				break;
			case source::ASSET_TYPE_SURFACE_FX:
				target::impactfx::dump(header_as<source::SurfaceFxTable>(header));
				break;
			default:
				skipped_types[type]++;
				break;
			}
		}

		void setup(const std::filesystem::path& target_game_path)
		{
			zonetool::jup::converter::t10::set_t10_folder(target_game_path);
		}

		void finish(const std::string& zone_name)
		{
			for (const auto& [type, count] : skipped_types)
			{
				ZONETOOL_WARNING("%zu %s assets are not converted to T10", count, zonetool::jup::type_to_string(static_cast<zonetool::jup::XAssetType>(type)));
			}

			skipped_types.clear();
			zonetool::jup::converter::t10::netconststrings::dump_t10_level_tables();
			zonetool::jup::converter::t10::material::dump_missing_jup_materials();
			zonetool::jup::converter::t10::material::dump_missing_jup_images();
			zonetool::jup::converter::t10::material::dump_minimap_alias(zone_name);
			zonetool::jup::converter::t10::material::dump_donor_techsets(zone_name);
			zonetool::jup::converter::t10::gfximage::reset();
			zonetool::jup::converter::t10::write_server_csv(zone_name);
			zonetool::jup::converter::t10::write_csv(zone_name);
		}

		std::vector<std::string> required_zones(const std::string& zone_name)
		{
			if (zone_name.starts_with("techsets_"))
			{
				return {};
			}

			return {"techsets_" + zone_name, "ww_" + zone_name, "eng_" + zone_name};
		}
	}

	const converter& definition()
	{
		static const converter jup_t10
		{
			.source = "jup",
			.target = "t10",
			.dump_asset = dump_asset,
			.setup = setup,
			.finish = finish,
			.required_zones = required_zones,
		};

		return jup_t10;
	}
}
