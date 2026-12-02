#include <std_include.hpp>
#include "converter.hpp"

#include <game.hpp>

namespace zonetool::iw8::converter::iw9
{
	namespace
	{
		std::vector<std::string> csv_rows;
		std::filesystem::path target_folder;
	}

	const std::filesystem::path& iw9_folder()
	{
		return target_folder;
	}

	void set_iw9_folder(const std::filesystem::path& folder)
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

	bool has_csv_row(const std::string_view type, const std::string_view name)
	{
		return std::ranges::find(csv_rows, std::format("{},{}", type, name)) != csv_rows.end();
	}

	std::string map_name(const std::string_view bsp_name)
	{
		auto name = bsp_name;
		if (const auto slash = name.find_last_of('/'); slash != std::string_view::npos)
		{
			name.remove_prefix(slash + 1);
		}

		if (name.ends_with(".d3dbsp"))
		{
			name.remove_suffix(7);
		}

		return std::string(name);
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

namespace zonetool::convert::iw8_iw9
{
	namespace
	{
		std::unordered_set<zonetool::iw8::XModel*> dumped_models;
		std::unordered_set<zonetool::iw8::XModelSurfs*> dumped_model_surfs;
		std::unordered_set<zonetool::iw8::XModelDetailCollision*> dumped_detail_collisions;
		std::unordered_set<zonetool::iw8::PhysicsAsset*> dumped_physics_assets;
		std::vector<zonetool::iw8::XModel*> used_models;
		std::vector<zonetool::iw8::XModel*> dumped_model_list;

		template <typename S>
		S* header_as(void* header)
		{
			return static_cast<S*>(header);
		}

		void add_used_models(const zonetool::iw8::ScriptableDef* def)
		{
			for (auto i = 0u; def->models && i < def->numXModels; i++)
			{
				if (def->models[i])
				{
					used_models.emplace_back(def->models[i]);
				}
			}
		}

		void dump_used_model_assets(zonetool::iw8::XModel* model)
		{
			for (auto i = 0; i < model->numLods; i++)
			{
				const auto surfs = model->lodInfo[i].modelSurfsStaging;
				if (surfs && surfs->surfs && surfs->numsurfs && dumped_model_surfs.insert(surfs).second)
				{
					zonetool::iw8::converter::iw9::xsurface::dump(surfs);
				}
			}

			const auto collision = model->detailCollision;
			if (collision && collision->physicsLODData && dumped_detail_collisions.insert(collision).second)
			{
				zonetool::iw8::converter::iw9::xmodeldetailcollision::dump(collision);
			}

			const auto physics = model->physicsAsset;
			if (physics && physics->havokData && dumped_physics_assets.insert(physics).second)
			{
				zonetool::iw8::converter::iw9::havok::dump_physics_asset(physics);
			}
		}

		void dump_used_assets()
		{
			for (const auto model : used_models)
			{
				if (model->numLods && model->lodInfo[0].modelSurfsStaging && dumped_models.insert(model).second)
				{
					zonetool::iw8::converter::iw9::xmodel::dump(model);
					dumped_model_list.emplace_back(model);
				}
			}

			for (const auto model : dumped_model_list)
			{
				dump_used_model_assets(model);
			}

			dumped_models.clear();
			dumped_model_surfs.clear();
			dumped_detail_collisions.clear();
			dumped_physics_assets.clear();
			used_models.clear();
			dumped_model_list.clear();
		}

		void dump_asset(const std::int32_t type, void* header)
		{
			namespace source = zonetool::iw8;
			namespace target = zonetool::iw8::converter::iw9;

			switch (type)
			{
			case source::ASSET_TYPE_RAWFILE:
				target::rawfile::dump(header_as<source::RawFile>(header));
				break;
			case source::ASSET_TYPE_NET_CONST_STRINGS:
				target::netconststrings::dump(header_as<source::NetConstStrings>(header));
				break;
			case source::ASSET_TYPE_EDGE_LIST:
				target::edgelist::dump(header_as<source::MapEdgeList>(header));
				break;
			case source::ASSET_TYPE_RUMBLE:
				target::rumble::dump(header_as<source::RumbleInfo>(header));
				break;
			case source::ASSET_TYPE_RUMBLE_GRAPH:
				target::rumble::dump(header_as<source::RumbleGraph>(header));
				break;
			case source::ASSET_TYPE_IMAGE:
				target::gfximage::dump(header_as<source::GfxImage>(header));
				break;
			case source::ASSET_TYPE_MATERIAL:
				target::material::dump(header_as<source::Material>(header));
				break;
			case source::ASSET_TYPE_GRADING_CLUT:
				target::gradingclut::dump(header_as<source::GfxGradingClut>(header));
				break;
			case source::ASSET_TYPE_GLASSWORLD:
				target::glassworld::dump(header_as<source::GlassWorld>(header));
				break;
			case source::ASSET_TYPE_COMWORLD:
				target::comworld::dump(header_as<source::ComWorld>(header));
				break;
			case source::ASSET_TYPE_FXWORLD:
				target::fxworld::dump(header_as<source::FxWorld>(header));
				break;
			case source::ASSET_TYPE_FXWORLD_TRANSIENT_ZONE:
				target::fxworld::dump(header_as<source::FxWorldTransientZone>(header));
				break;
			case source::ASSET_TYPE_NAVMESH:
				target::navmesh::dump(header_as<source::NavMeshData>(header));
				break;
			case source::ASSET_TYPE_PATHDATA:
				target::pathdata::dump(header_as<source::PathData>(header));
				break;
			case source::ASSET_TYPE_STREAMING_INFO:
				target::streaminginfo::dump(header_as<source::StreamingInfo>(header));
				break;
			case source::ASSET_TYPE_SCRIPTABLE:
				target::scriptable::dump(header_as<source::ScriptableDef>(header));
				add_used_models(header_as<source::ScriptableDef>(header));
				break;
			case source::ASSET_TYPE_MAP_ENTS:
				target::mapents::dump(header_as<source::MapEnts>(header));
				break;
			case source::ASSET_TYPE_CLIPMAP:
				target::colmap::dump(header_as<source::clipMap_t>(header));
				break;
			case source::ASSET_TYPE_PHYSICSASSET:
				if (dumped_physics_assets.insert(header_as<source::PhysicsAsset>(header)).second)
				{
					target::havok::dump_physics_asset(header_as<source::PhysicsAsset>(header));
				}
				break;
			case source::ASSET_TYPE_XMODEL_DETAIL_COLLISION:
				target::xmodeldetailcollision::dump(header_as<source::XModelDetailCollision>(header));
				dumped_detail_collisions.insert(header_as<source::XModelDetailCollision>(header));
				break;
			case source::ASSET_TYPE_XMODEL_SURFS:
				target::xsurface::dump(header_as<source::XModelSurfs>(header));
				dumped_model_surfs.insert(header_as<source::XModelSurfs>(header));
				break;
			case source::ASSET_TYPE_XMODEL:
				target::xmodel::dump(header_as<source::XModel>(header));
				dumped_models.insert(header_as<source::XModel>(header));
				dumped_model_list.emplace_back(header_as<source::XModel>(header));
				break;
			case source::ASSET_TYPE_XANIMPARTS:
				target::xanim::dump(header_as<source::XAnimParts>(header));
				break;
			case source::ASSET_TYPE_VFX:
				target::vfx::dump(header_as<source::ParticleSystemDef>(header));
				break;
			case source::ASSET_TYPE_GFXWORLD:
				target::gfxworld::dump(header_as<source::GfxWorld>(header));
				break;
			case source::ASSET_TYPE_GFXWORLD_TRANSIENT_ZONE:
				target::gfxworldtransientzone::dump(header_as<source::GfxWorldTransientZone>(header));
				break;
			case source::ASSET_TYPE_SCRIPTFILE:
				target::scriptfile::dump(header_as<source::ScriptFile>(header));
				break;
			case source::ASSET_TYPE_SOUND_BANK:
				target::sound::dump(header_as<source::SndBankResident>(header));
				break;
			default:
				break;
			}
		}

		void setup(const std::filesystem::path& target_game_path)
		{
			zonetool::iw8::converter::iw9::set_iw9_folder(target_game_path);
		}

		void finish(const std::string& zone_name)
		{
			dump_used_assets();
			zonetool::iw8::converter::iw9::material::dump_donor_techsets();
			zonetool::iw8::converter::iw9::netconststrings::dump_level_strings();
			zonetool::iw8::converter::iw9::scriptfile::dump_generated_map_script();
			zonetool::iw8::converter::iw9::sound::finish(zone_name);
			zonetool::iw8::converter::iw9::write_csv(zone_name);
		}

		std::vector<std::string> required_zones(const std::string& zone_name)
		{
			std::vector<std::string> zones{"global_mp", "global_stream_mp", "common", "common_core_mp", "common_base_mp", "common_mp", "techsets_common",
				"techsets_common_core_mp", "techsets_common_base_mp", "techsets_common_mp", "techsets_common_stream_mp", "techsets_global",
				"techsets_global_core_mp", "techsets_global_mp", "techsets_global_stream_mp"};
			if (!zone_name.starts_with("techsets_"))
			{
				zones.emplace_back("techsets_" + zone_name);
				zones.emplace_back("worldwide/ww_" + zone_name);
				zones.emplace_back("english/eng_" + zone_name);
			}

			return zones;
		}
	}

	const converter& definition()
	{
		static const converter iw8_iw9
		{
			.source = "iw8",
			.target = "iw9",
			.dump_asset = dump_asset,
			.setup = setup,
			.finish = finish,
			.required_zones = required_zones,
		};

		return iw8_iw9;
	}
}
