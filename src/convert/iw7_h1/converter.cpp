#include <std_include.hpp>
#include "converter.hpp"

#include <game.hpp>
#include <iw7/zone/loader.hpp>

namespace zonetool::convert::iw7_h1
{
	namespace
	{
		template <typename S>
		S* header_as(void* header)
		{
			return static_cast<S*>(header);
		}

		void dump_asset(const std::int32_t type, void* header)
		{
			namespace source = zonetool::iw7;
			namespace target = zonetool::iw7::converter::h1;

			const auto asset_type = static_cast<source::XAssetType>(type);
			target::fxeffectdef::note_dumped(asset_type, source::get_asset_name(asset_type, header));

			switch (type)
			{
			case source::ASSET_TYPE_COMWORLD:
				target::comworld::dump(header_as<source::ComWorld>(header));
				break;
			case source::ASSET_TYPE_FX:
				target::fxeffectdef::dump(header_as<source::FxEffectDef>(header));
				break;
			case source::ASSET_TYPE_VFX:
				target::createfx::note_vfx(source::get_asset_name(asset_type, header));
				target::particlesystem::dump(header_as<source::ParticleSystemDef>(header));
				break;
			case source::ASSET_TYPE_SCRIPTFILE:
				target::createfx::dump(header_as<source::ScriptFile>(header));
				break;
			case source::ASSET_TYPE_GFXWORLD:
				target::gfxworld::dump(header_as<source::GfxWorld>(header));
				break;
			case source::ASSET_TYPE_MAP_ENTS:
				target::mapents::dump(header_as<source::MapEnts>(header));
				break;
			case source::ASSET_TYPE_IMAGE:
				target::gfximage::dump(header_as<source::GfxImage>(header));
				break;
			case source::ASSET_TYPE_MATERIAL:
				target::material::dump(header_as<source::Material>(header));
				break;
			case source::ASSET_TYPE_XMODEL:
				target::xmodel::dump(header_as<source::XModel>(header));
				break;
			case source::ASSET_TYPE_XMODEL_SURFS:
				target::xsurface::dump(header_as<source::XModelSurfs>(header));
				break;
			case source::ASSET_TYPE_XANIMPARTS:
				target::xanim::dump(header_as<source::XAnimParts>(header));
				break;
			case source::ASSET_TYPE_WEAPON:
				target::weapon::dump(header_as<source::WeaponCompleteDef>(header));
				break;
			default:
				break;
			}
		}

		void finish(const std::string& zone_name)
		{
			namespace target = zonetool::iw7::converter::h1;

			target::fxeffectdef::flush();
			target::createfx::finalize(zone_name);

			if (zone_name.starts_with("mp_"))
			{
				target::lightsets::dump(zone_name);
			}
		}

		std::vector<std::string> required_zones(const std::string& zone_name)
		{
			if (zone_name.starts_with("mp_weapon_view_") && zone_name.ends_with("_tr"))
			{
				const auto family = zone_name.substr(15, zone_name.size() - 18);
				return {"techsets_global_core_mp", "techsets_common_core_mp", "global_core_mp", "common_core_mp", "common_mp", "patch_common_core_mp", "patch_common_mp", "mp_weapon_world_" + family + "_tr"};
			}

			if (!zone_name.starts_with("mp_"))
			{
				return {};
			}

			return {"techsets_global_core_mp", "techsets_common", "techsets_common_core_mp", "techsets_common_mp", "common_core_mp", "techsets_" + zone_name};
		}
	}

	const converter& definition()
	{
		static const converter iw7_h1
		{
			.source = "iw7",
			.target = "h1",
			.dump_asset = dump_asset,
			.finish = finish,
			.required_zones = required_zones,
		};

		return iw7_h1;
	}
}
