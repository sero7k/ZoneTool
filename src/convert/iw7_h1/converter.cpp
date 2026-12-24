#include <std_include.hpp>
#include "converter.hpp"

#include <game.hpp>
#include <utils/flags.hpp>

#include <combaseapi.h>

namespace zonetool::iw7::converter::h1
{
	namespace
	{
		std::vector<csv_row> csv_rows;
		std::unordered_set<std::string> csv_keys;

		constexpr std::array<zonetool::h1::materialSurfType_t, SURFACE_TYPE_COUNT> surface_types
		{
			zonetool::h1::SURF_TYPE_DEFAULT,
			zonetool::h1::SURF_TYPE_BARK,
			zonetool::h1::SURF_TYPE_BRICK,
			zonetool::h1::SURF_TYPE_CARPET,
			zonetool::h1::SURF_TYPE_CLOTH,
			zonetool::h1::SURF_TYPE_CONCRETE,
			zonetool::h1::SURF_TYPE_DIRT,
			zonetool::h1::SURF_TYPE_FLESH,
			zonetool::h1::SURF_TYPE_FOLIAGE_DEBRIS,
			zonetool::h1::SURF_TYPE_GLASS,
			zonetool::h1::SURF_TYPE_GRASS,
			zonetool::h1::SURF_TYPE_GRAVEL,
			zonetool::h1::SURF_TYPE_ICE,
			zonetool::h1::SURF_TYPE_METAL_SOLID,
			zonetool::h1::SURF_TYPE_METAL_GRATE,
			zonetool::h1::SURF_TYPE_MUD,
			zonetool::h1::SURF_TYPE_PAPER,
			zonetool::h1::SURF_TYPE_PLASTER,
			zonetool::h1::SURF_TYPE_ROCK,
			zonetool::h1::SURF_TYPE_SAND,
			zonetool::h1::SURF_TYPE_SNOW,
			zonetool::h1::SURF_TYPE_WATER_ANKLE,
			zonetool::h1::SURF_TYPE_WOOD_SOLID,
			zonetool::h1::SURF_TYPE_ASPHALT,
			zonetool::h1::SURF_TYPE_CERAMIC,
			zonetool::h1::SURF_TYPE_PLASTIC_SOLID,
			zonetool::h1::SURF_TYPE_RUBBER,
			zonetool::h1::SURF_TYPE_FRUIT,
			zonetool::h1::SURF_TYPE_PAINTEDMETAL,
			zonetool::h1::SURF_TYPE_RIOTSHIELD,
			zonetool::h1::SURF_TYPE_SLUSH,
			zonetool::h1::SURF_TYPE_ASPHALT_WET,
			zonetool::h1::SURF_TYPE_CARPET,
			zonetool::h1::SURF_TYPE_CARPET,
			zonetool::h1::SURF_TYPE_CONCRETE_WET,
			zonetool::h1::SURF_TYPE_CUSHION,
			zonetool::h1::SURF_TYPE_DEFAULT,
			zonetool::h1::SURF_TYPE_FOLIAGE_VEGETATION,
			zonetool::h1::SURF_TYPE_GLASS,
			zonetool::h1::SURF_TYPE_GLASS,
			zonetool::h1::SURF_TYPE_GLASS,
			zonetool::h1::SURF_TYPE_GRASS_TALL,
			zonetool::h1::SURF_TYPE_ICE,
			zonetool::h1::SURF_TYPE_METAL_THIN,
			zonetool::h1::SURF_TYPE_METAL_SOLID,
			zonetool::h1::SURF_TYPE_METAL_SOLID,
			zonetool::h1::SURF_TYPE_METAL_SOLID,
			zonetool::h1::SURF_TYPE_METAL_SOLID,
			zonetool::h1::SURF_TYPE_METAL_SOLID,
			zonetool::h1::SURF_TYPE_METAL_SOLID,
			zonetool::h1::SURF_TYPE_WATER_KNEE,
			zonetool::h1::SURF_TYPE_WATER_WAIST,
			zonetool::h1::SURF_TYPE_WOOD_SOLID,
			zonetool::h1::SURF_TYPE_DIRT,
			zonetool::h1::SURF_TYPE_DIRT,
			zonetool::h1::SURF_TYPE_DIRT,
			zonetool::h1::SURF_TYPE_DIRT,
			zonetool::h1::SURF_TYPE_DIRT,
			zonetool::h1::SURF_TYPE_DIRT,
			zonetool::h1::SURF_TYPE_DIRT,
			zonetool::h1::SURF_TYPE_DIRT,
			zonetool::h1::SURF_TYPE_DIRT,
			zonetool::h1::SURF_TYPE_DIRT,
			zonetool::h1::SURF_TYPE_DEFAULT,
		};

		void map_flag(const std::uint32_t flags, std::uint32_t& result, const std::uint32_t from, const std::uint32_t to)
		{
			if ((flags & from) == from)
			{
				result |= to;
			}
		}
	}

	std::string get_map_name()
	{
		return utils::flags::get_flag("h1_map_name").value_or(filesystem::get_fastfile());
	}

	std::string convert_map_name(const std::string& name)
	{
		const auto& source_map = filesystem::get_fastfile();
		const auto position = name.find(source_map);
		return position == std::string::npos ? name : name.substr(0, position) + get_map_name() + name.substr(position + source_map.size());
	}

	std::uint32_t convert_surface_type(const std::uint32_t iw7_type)
	{
		return surface_types[iw7_type & 0x3F];
	}

	std::uint32_t convert_surface_flags(const std::uint32_t iw7_flags)
	{
		auto result = convert_surface_type(iw7_flags >> 19) << 20;
#define MAP_FLAG(__name__) map_flag(iw7_flags, result, SURFACE_FLAG_##__name__, zonetool::h1::SURF_FLAG_##__name__)
		MAP_FLAG(NONSOLID);
		MAP_FLAG(PORTAL);
		MAP_FLAG(SKY);
		MAP_FLAG(NOCASTSHADOW);
		MAP_FLAG(SLICK);
		MAP_FLAG(NOIMPACT);
		MAP_FLAG(NOMARKS);
		MAP_FLAG(NOPENETRATE);
		MAP_FLAG(LADDER);
		MAP_FLAG(NODAMAGE);
		MAP_FLAG(MANTLEON);
		MAP_FLAG(MANTLEOVER);
		MAP_FLAG(STAIRS);
		MAP_FLAG(SOFT);
		MAP_FLAG(NOSTEPS);
		MAP_FLAG(NODRAW);
		MAP_FLAG(NOLIGHTMAP);
		MAP_FLAG(NODLIGHT);
#undef MAP_FLAG
		return result;
	}

	void add_csv_row(const std::string_view type, const std::string_view name, const bool referenced)
	{
		if (csv_keys.insert(std::format("{},{}", type, name)).second)
		{
			csv_rows.emplace_back(std::string(type), std::string(name), referenced);
		}
	}

	void write_csv(const std::string& zone_name)
	{
		filesystem::file csv(zone_name + ".csv");
		csv.open("wb");

		for (const auto& row : csv_rows)
		{
			csv.write(std::format("{},{}{}\n", row.type, row.referenced ? "," : "", row.name));
		}

		csv.close();
		csv_rows.clear();
		csv_keys.clear();
	}
}

namespace zonetool::convert::iw7_h1
{
	namespace
	{
		namespace source = zonetool::iw7;
		namespace target = zonetool::iw7::converter::h1;

		template <typename S>
		S* header_as(void* header)
		{
			return static_cast<S*>(header);
		}

		void dump_single_techset(const source::MaterialTechniqueSet* asset)
		{
			if (!filesystem::get_dump_path().ends_with("assets\\"))
			{
				return; // material::finish converts the techsets of a zone
			}

			for (const auto target_usage : target::techset::native::get_usages(asset))
			{
				target::techset::native::convert(asset, target_usage, source::CAMERA_REGION_LIT_OPAQUE);
				target::techset::native::convert(asset, target_usage, source::CAMERA_REGION_LIT_TRANS);
			}
		}

		void dump_asset(const std::int32_t type, void* header)
		{
			switch (type)
			{
			case source::ASSET_TYPE_MATERIAL:
				target::material::dump(header_as<source::Material>(header));
				break;
			case source::ASSET_TYPE_TECHNIQUE_SET:
				dump_single_techset(header_as<source::MaterialTechniqueSet>(header));
				break;
			case source::ASSET_TYPE_XMODEL:
				target::xmodel::dump(header_as<source::XModel>(header));
				break;
			case source::ASSET_TYPE_COMWORLD:
				target::comworld::dump(header_as<source::ComWorld>(header));
				break;
			case source::ASSET_TYPE_GFXWORLD:
				target::gfxworld::dump(header_as<source::GfxWorld>(header));
				break;
			case source::ASSET_TYPE_SOUND_BANK:
				target::sound::add_bank(header_as<source::SndBank>(header));
				break;
			case source::ASSET_TYPE_FXWORLD:
				target::fxworld::dump(header_as<source::FxWorld>(header));
				break;
			case source::ASSET_TYPE_GLASSWORLD:
				target::fxworld::dump_glass(header_as<source::GlassWorld>(header));
				break;
			case source::ASSET_TYPE_VFX:
				target::particle_system::dump(header_as<source::ParticleSystemDef>(header));
				break;
			case source::ASSET_TYPE_SCRIPTFILE:
				target::scriptfile::dump(header_as<source::ScriptFile>(header));
				break;
			case source::ASSET_TYPE_RAWFILE:
				target::scriptfile::dump_rawfile(header_as<source::RawFile>(header));
				break;
			case source::ASSET_TYPE_CLIPMAP:
				target::clipmap::dump(header_as<source::clipMap_t>(header));
				break;
			case source::ASSET_TYPE_MAP_ENTS:
				target::clipmap::dump_map_ents(header_as<source::MapEnts>(header));
				break;
			case source::ASSET_TYPE_PATHDATA:
				target::aipaths::dump(header_as<source::PathData>(header));
				break;
			case source::ASSET_TYPE_NAVMESH:
				target::aipaths::dump_navmesh(header_as<source::NavMeshData>(header));
				break;
			case source::ASSET_TYPE_GFXWORLD_TRANSIENT_ZONE:
				target::gfxworld::add_transient_zone(header_as<source::GfxWorldTransientZone>(header));
				break;
			case source::ASSET_TYPE_WEAPON:
				target::weapon::dump(header_as<source::WeaponCompleteDef>(header));
				break;
			default:
				break;
			}
		}

		void setup(const std::filesystem::path& target_game_path)
		{
			static CO_MTA_USAGE_COOKIE com_cookie{}; // DirectXTex WIC paths
			if (FAILED(CoIncrementMTAUsage(&com_cookie)))
			{
				ZONETOOL_WARNING("Cannot start COM, some images are left out");
			}

			target::techset::set_h1_folder(target_game_path);
		}

		const source::GfxImage* find_load_image(const std::string& map_name)
		{
			if (const auto* img = static_cast<const source::GfxImage*>(zonetool::db_find_asset(source::ASSET_TYPE_IMAGE, "loadscreen_" + map_name)))
			{
				return img;
			}

			if (map_name.starts_with("mp_"))
			{
				const auto short_name = map_name.substr(3);
				if (const auto* img = static_cast<const source::GfxImage*>(zonetool::db_find_asset(source::ASSET_TYPE_IMAGE, "image_mp_map_" + short_name)))
				{
					return img;
				}
				if (short_name.ends_with("_iw"))
				{
					const auto base = short_name.substr(0, short_name.size() - 3);
					if (const auto* img = static_cast<const source::GfxImage*>(zonetool::db_find_asset(source::ASSET_TYPE_IMAGE, "image_mp_map_" + base)))
					{
						return img;
					}
				}
			}

			return nullptr;
		}

		void finish(const std::string& zone_name)
		{
			if (zone_name.ends_with("_load"))
			{
				const auto map_name = zone_name.substr(0, zone_name.size() - 5);
				const auto* load_image = find_load_image(map_name);
				target::material::dump_load_zone(map_name, load_image);
				target::write_csv(zone_name);
				return;
			}

			target::clipmap::finish();
			target::scriptfile::finish();
			target::particle_system::finish();
			target::sound::finish();
			target::gfxworld::reference_assets();
			target::material::finish();
			target::gfxworld::finish();
			target::comworld::finish();
			const auto map_name = target::get_map_name();
			target::write_csv(map_name);

			if (zone_name.starts_with("mp_"))
			{
				if (const auto* load_image = find_load_image(zone_name))
				{
					const auto load_zone = map_name + "_load";
					filesystem::set_fastfile(load_zone);
					target::material::dump_load_zone(map_name, load_image);
					target::write_csv(load_zone);
					filesystem::set_fastfile(zone_name);
					ZONETOOL_INFO("load zone: dumped \"%s\" from \"%s\"", load_zone.data(), load_image->name);
				}
			}
		}

		std::vector<std::string> required_zones(const std::string& zone_name)
		{
			if (zone_name.ends_with("_load"))
			{
				return {};
			}

			std::vector<std::string> zones{"code_post_gfx", "global_core_mp", "techsets_global_core_mp", "global_mp", "techsets_common", "common",
				"common_core_mp", "techsets_common_core_mp", "common_mp", "techsets_common_mp"};
			if (!zone_name.starts_with("techsets_"))
			{
				zones.emplace_back("techsets_" + zone_name);
			}

			const std::string view_prefix = "mp_weapon_view_";
			if (zone_name.starts_with(view_prefix))
			{
				zones.emplace_back("mp_weapon_world_" + zone_name.substr(view_prefix.size()));
			}
			else if (zone_name.starts_with("mp_"))
			{
				zones.emplace_back(zone_name + "_load");
				zones.emplace_back("ui");
			}

			return zones;
		}
	}

	const converter& definition()
	{
		static const converter iw7_h1
		{
			.source = "iw7",
			.target = "h1",
			.dump_asset = dump_asset,
			.setup = setup,
			.finish = finish,
			.required_zones = required_zones,
		};

		return iw7_h1;
	}
}
