#include <std_include.hpp>
#include "converter.hpp"

#include <t7/xpak.hpp>
#include <t7/zone/loader.hpp>

#include <game.hpp>
#include <utils/flags.hpp>

namespace zonetool::t7::converter::iw7
{
	namespace
	{
		std::filesystem::path target_folder;
	}

	const std::filesystem::path& iw7_folder()
	{
		if (target_folder.empty())
		{
			throw std::runtime_error("IW7 game folder is not set");
		}

		return target_folder;
	}

	std::string normalize_name(std::string name)
	{
		std::ranges::replace(name, '\\', '/');
		return utils::string::to_lower(std::move(name));
	}

	const char* option(const std::string& name)
	{
		static std::mutex mutex;
		static std::unordered_map<std::string, std::optional<std::string>> values;
		std::lock_guard _(mutex);
		auto [entry, inserted] = values.try_emplace(name);
		if (inserted)
		{
			entry->second = utils::flags::get_flag(name);
		}

		return entry->second ? entry->second->data() : nullptr;
	}

	void set_iw7_folder(const std::filesystem::path& folder)
	{
		target_folder = folder;
	}
}

namespace zonetool::convert::t7_iw7
{
	namespace
	{
		std::vector<std::pair<std::int32_t, void*>> zone_assets;

		bool convert_only(const std::string_view part)
		{
			const auto* only = zonetool::t7::converter::iw7::option("convert_only");
			return only && only == part;
		}

		void dump_asset(const std::int32_t type, void* header)
		{
			namespace source = zonetool::t7;
			namespace target = zonetool::t7::converter::iw7;

			if (convert_only("loadscreen"))
			{
				if (type == source::ASSET_TYPE_IMAGE)
				{
					target::gfximage::register_image(static_cast<source::GfxImage*>(header));
				}
				return;
			}

			if (target::map::remember(static_cast<source::XAssetType>(type), header))
			{
				return;
			}

			if (convert_only("fx"))
			{
				switch (type)
				{
				case source::ASSET_TYPE_IMAGE:
					target::gfximage::register_image(static_cast<source::GfxImage*>(header));
					break;
				case source::ASSET_TYPE_FX:
					target::fxeffectdef::dump(static_cast<source::FxEffectDef*>(header));
					target::particlesystem::dump(static_cast<source::FxEffectDef*>(header));
					break;
				default:
					break;
				}
				return;
			}

			switch (type)
			{
			case source::ASSET_TYPE_XMODELMESH:
				target::xmodel_mesh::dump(static_cast<source::XModelMesh*>(header));
				break;
			case source::ASSET_TYPE_IMAGE:
				target::gfximage::dump(target::gfximage::register_image(static_cast<source::GfxImage*>(header)));
				break;
			case source::ASSET_TYPE_XANIMPARTS:
			case source::ASSET_TYPE_MATERIAL:
			case source::ASSET_TYPE_FX:
				zone_assets.emplace_back(type, header);
				break;
			default:
				break;
			}
		}

		void dump_zone_assets()
		{
			namespace source = zonetool::t7;
			namespace target = zonetool::t7::converter::iw7;

			for (const auto& [type, header] : zone_assets)
			{
				switch (type)
				{
				case source::ASSET_TYPE_XANIMPARTS:
					target::xanim::dump(static_cast<source::XAnimParts*>(header));
					break;
				case source::ASSET_TYPE_MATERIAL:
					target::material::dump(static_cast<source::Material*>(header), true);
					break;
				case source::ASSET_TYPE_FX:
					target::fxeffectdef::dump(static_cast<source::FxEffectDef*>(header));
					target::particlesystem::dump(static_cast<source::FxEffectDef*>(header));
					break;
				default:
					break;
				}
			}
			target::gfximage::flush_dumps();
		}

		void setup(const std::filesystem::path& target_game_path)
		{
			zonetool::t7::converter::iw7::set_iw7_folder(target_game_path);
			zonetool::t7::set_resolve_references(true);
		}

		void finish(const std::string& zone_name)
		{
			namespace target = zonetool::t7::converter::iw7;

			if (convert_only("fx"))
			{
				target::map::convert_pending_fx();
				zonetool::t7::xpak::clear();
				return;
			}

			if (convert_only("loadscreen"))
			{
				target::loadscreen::dump(zone_name, target::map::map_name(zone_name));
				zonetool::t7::xpak::clear();
				return;
			}

			if (!target::map::only_map_assets())
			{
				dump_zone_assets();
			}
			zone_assets.clear();

			const auto map = target::map::convert_pending();
			target::map::add_stock_techset_rows(map.empty() ? zone_name : map);
			if (!map.empty())
			{
				target::loadscreen::dump(zone_name, map);
			}
			zonetool::t7::xpak::clear();
		}

		std::vector<std::string> required_zones(const std::string& zone_name)
		{
			std::vector<std::string> zones = {"core_pre_gfx", "core_gfx", "core_common", "core_ui", "core_frontend", "core_specialists",
				"core_patch"};
			if (zone_name.starts_with("zm_"))
			{
				zones.insert(zones.end(), {"zm_common", "zm_levelcommon", "zm_patch"});
			}
			else
			{
				zones.insert(zones.end(), {"mp_common", "mp_patch"});
			}
			zones.emplace_back("en_" + zone_name);
			return zones;
		}
	}

	const converter& definition()
	{
		static const converter t7_iw7
		{
			.source = "t7",
			.target = "iw7",
			.dump_asset = dump_asset,
			.setup = setup,
			.finish = finish,
			.required_zones = required_zones,
		};

		return t7_iw7;
	}
}
