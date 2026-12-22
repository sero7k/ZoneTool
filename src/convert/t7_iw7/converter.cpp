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
		bool convert_only_fx()
		{
			const auto* only = zonetool::t7::converter::iw7::option("convert_only");
			return only && std::string_view(only) == "fx";
		}

		void dump_asset(const std::int32_t type, void* header)
		{
			namespace source = zonetool::t7;
			namespace target = zonetool::t7::converter::iw7;

			if (target::map::remember(static_cast<source::XAssetType>(type), header))
			{
				return;
			}

			if (convert_only_fx())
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
			case source::ASSET_TYPE_XANIMPARTS:
				target::xanim::dump(static_cast<source::XAnimParts*>(header));
				break;
			case source::ASSET_TYPE_XMODELMESH:
				target::xmodel_mesh::dump(static_cast<source::XModelMesh*>(header));
				break;
			case source::ASSET_TYPE_IMAGE:
				target::gfximage::dump(target::gfximage::register_image(static_cast<source::GfxImage*>(header)));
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

		void setup(const std::filesystem::path& target_game_path)
		{
			zonetool::t7::converter::iw7::set_iw7_folder(target_game_path);
			zonetool::t7::set_resolve_references(true);
		}

		void finish(const std::string& zone_name)
		{
			namespace target = zonetool::t7::converter::iw7;

			if (convert_only_fx())
			{
				target::map::convert_pending_fx();
				zonetool::t7::xpak::clear();
				return;
			}

			target::gfximage::flush_dumps();
			target::map::convert_pending();
			target::map::add_stock_techset_rows(zone_name);
			zonetool::t7::xpak::clear();
		}

		std::vector<std::string> required_zones(const std::string& zone_name)
		{
			return {"core_pre_gfx", "core_gfx", "core_common", "core_ui", "core_frontend", "mp_common", "en_" + zone_name};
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
