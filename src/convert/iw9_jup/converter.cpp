#include <std_include.hpp>
#include "converter.hpp"

#include <game.hpp>

namespace zonetool::iw9::converter::jup
{
	namespace
	{
		std::vector<std::string> csv_rows;
		std::filesystem::path target_folder;
	}

	const std::filesystem::path& jup_folder()
	{
		return target_folder;
	}

	void set_jup_folder(const std::filesystem::path& folder)
	{
		target_folder = folder;
	}

	void add_csv_row(const std::string_view type, const std::string_view name)
	{
		auto row = std::format("{},{}", type, name);
		if (std::ranges::find(csv_rows, row) == csv_rows.end())
		{
			csv_rows.emplace_back(std::move(row));
		}
	}

	void write_csv(const std::string& zone_name)
	{
		if (csv_rows.empty())
		{
			return;
		}

		std::string text;
		for (const auto& row : csv_rows)
		{
			text += row + "\n";
		}

		filesystem::file csv(zone_name + ".csv");
		csv.open("wb");
		csv.write(text);
		csv.close();
		csv_rows.clear();
	}
}

namespace zonetool::convert::iw9_jup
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
			namespace source = zonetool::iw9;
			namespace target = zonetool::iw9::converter::jup;

			switch (type)
			{
#define CONVERT_SAME_LAYOUT(type_, class_, struct_) \
			case source::type_: \
				target::same_layout::dump<zonetool::jup::class_, zonetool::jup::struct_>(header_as<source::struct_>(header), zonetool::jup::type_); \
				break;
			IW9_JUP_SAME_LAYOUT_ASSETS(CONVERT_SAME_LAYOUT)
#undef CONVERT_SAME_LAYOUT
			case source::ASSET_TYPE_IMAGE:
				target::gfximage::dump(header_as<source::GfxImage>(header));
				break;
			case source::ASSET_TYPE_MATERIAL:
				target::material::dump(header_as<source::Material>(header));
				break;
			case source::ASSET_TYPE_XMODEL_SURFS:
				target::xsurface::dump(header_as<source::XModelSurfs>(header));
				break;
			case source::ASSET_TYPE_XANIMPARTS:
				target::xanim::dump(header_as<source::XAnimParts>(header));
				break;
			case source::ASSET_TYPE_PHYSICSASSET:
				target::physics::dump(header_as<source::PhysicsAsset>(header));
				break;
			case source::ASSET_TYPE_PHYSICS_FX_SHAPE:
				target::physics::dump(header_as<source::PhysicsFXShape>(header));
				break;
			case source::ASSET_TYPE_PHYSICS_SFX_EVENT_ASSET:
				target::physics::dump(header_as<source::PhysicsSFXEventAsset>(header));
				break;
			case source::ASSET_TYPE_COMWORLD:
				target::comworld::dump(header_as<source::ComWorld>(header));
				break;
			case source::ASSET_TYPE_CLIPMAP:
				target::clipmap::dump(header_as<source::clipMap_t>(header));
				break;
			case source::ASSET_TYPE_KEY_VALUE_PAIRS:
				target::keyvaluepairs::dump(header_as<source::KeyValuePairs>(header));
				break;
			case source::ASSET_TYPE_LIGHT_DEF:
				target::lightdef::dump(header_as<source::GfxLightDef>(header));
				break;
			case source::ASSET_TYPE_MAP_ENTS:
				target::mapents::dump(header_as<source::MapEnts>(header));
				break;
			case source::ASSET_TYPE_MAP_ENTS_TRZONE:
				target::mapents::dump(header_as<source::MapEntsTrZone>(header));
				break;
			case source::ASSET_TYPE_FXWORLD:
				target::fxworld::dump(header_as<source::FxWorld>(header));
				break;
			case source::ASSET_TYPE_FXWORLD_TRANSIENT_ZONE:
				target::fxworld::dump(header_as<source::FxWorldTransientZone>(header));
				break;
			case source::ASSET_TYPE_GFXWORLD:
				target::gfxworld::dump(header_as<source::GfxWorld>(header));
				break;
			case source::ASSET_TYPE_GFXWORLD_TRANSIENT_ZONE:
				target::gfxworld::dump(header_as<source::GfxWorldTransientZone>(header));
				break;
			case source::ASSET_TYPE_STREAMING_INFO:
				target::streaminginfo::dump(header_as<source::StreamingInfo>(header));
				break;
			case source::ASSET_TYPE_XMODEL:
				target::xmodel::dump(header_as<source::XModel>(header));
				break;
			default:
				skipped_types[type]++;
				break;
			}
		}

		void setup(const std::filesystem::path& target_game_path)
		{
			zonetool::iw9::converter::jup::set_jup_folder(target_game_path);
		}

		void finish(const std::string& zone_name)
		{
			for (const auto& [type, count] : skipped_types)
			{
				ZONETOOL_WARNING("%zu %s assets are not converted to JUP", count, zonetool::iw9::type_to_string(static_cast<zonetool::iw9::XAssetType>(type)));
			}

			skipped_types.clear();
			zonetool::iw9::converter::jup::material::dump_control_techsets();
			zonetool::iw9::converter::jup::write_csv(zone_name);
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
		static const converter iw9_jup
		{
			.source = "iw9",
			.target = "jup",
			.dump_asset = dump_asset,
			.setup = setup,
			.finish = finish,
			.required_zones = required_zones,
		};

		return iw9_jup;
	}
}
