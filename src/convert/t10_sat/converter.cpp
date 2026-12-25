#include <std_include.hpp>
#include "converter.hpp"

namespace zonetool::t10::converter::sat
{
	namespace
	{
		std::vector<std::pair<target::XAssetType, std::string>> csv_rows;
		std::unordered_set<std::string> csv_row_names;
		std::filesystem::path target_folder;
		std::string current_map;

		const std::vector<target::XAssetType> stock_type_order
		{
			target::ASSET_TYPE_NET_CONST_STRINGS, target::ASSET_TYPE_RAWFILE, target::ASSET_TYPE_KEY_VALUE_PAIRS,
			target::ASSET_TYPE_PATHDATA, target::ASSET_TYPE_NAVMESH, target::ASSET_TYPE_PHYSICS_FX_PIPELINE, target::ASSET_TYPE_TACGRAPH,
			target::ASSET_TYPE_GSCOBJ, target::ASSET_TYPE_AIMARKUP_GENERATED, target::ASSET_TYPE_TTLOS, target::ASSET_TYPE_XMODEL_SURFS,
			target::ASSET_TYPE_IMAGE, target::ASSET_TYPE_WORLD_EVENT_DATA, target::ASSET_TYPE_GLASSWORLD, target::ASSET_TYPE_IESPROFILE,
			target::ASSET_TYPE_LIGHT_DEF, target::ASSET_TYPE_GRADING_CLUT, target::ASSET_TYPE_FOG_SPLINE,
			target::ASSET_TYPE_PBGPOSTFXBUNDLE, target::ASSET_TYPE_XMODELALIAS, target::ASSET_TYPE_STRINGTABLE,
			target::ASSET_TYPE_LUA_FILE, target::ASSET_TYPE_VECTORFIELD, target::ASSET_TYPE_CAMERA, target::ASSET_TYPE_RUMBLE_GRAPH,
			target::ASSET_TYPE_RUMBLE, target::ASSET_TYPE_BEHAVIOR_TREE, target::ASSET_TYPE_SIGHTCONFIG,
			target::ASSET_TYPE_SIGHTCONFIGTEMPLATE, target::ASSET_TYPE_AI_ASM, target::ASSET_TYPE_XANIMCURVE,
			target::ASSET_TYPE_COVER_SELECTOR, target::ASSET_TYPE_ENEMY_SELECTOR, target::ASSET_TYPE_CLOTH_ASSET,
			target::ASSET_TYPE_SCRIPT_BUNDLE, target::ASSET_TYPE_RETICLE, target::ASSET_TYPE_XMODEL_DETAIL_COLLISION,
			target::ASSET_TYPE_VHMDATA, target::ASSET_TYPE_VTMDATA, target::ASSET_TYPE_DECAL_VOLUME_MATERIAL,
			target::ASSET_TYPE_DECAL_VOLUME_MASK, target::ASSET_TYPE_VOLUMETRICHEIGHTMAP, target::ASSET_TYPE_EDGE_LIST,
			target::ASSET_TYPE_CURVE, target::ASSET_TYPE_VOLUMETRICCLOUD, target::ASSET_TYPE_CALLOUTMARKERPING,
			target::ASSET_TYPE_SNDMODIFIER, target::ASSET_TYPE_HWCONFIG, target::ASSET_TYPE_MOVIE, target::ASSET_TYPE_MATERIAL,
			target::ASSET_TYPE_FXWORLD_TRANSIENT_ZONE, target::ASSET_TYPE_ST_TERRAIN, target::ASSET_TYPE_AI_EVENTLIST,
			target::ASSET_TYPE_SOUNDEVENT, target::ASSET_TYPE_SNDASSET, target::ASSET_TYPE_GFXUMBRATOME,
			target::ASSET_TYPE_MATERIALANIMATIONPARAMS, target::ASSET_TYPE_MATERIALSFXTABLE, target::ASSET_TYPE_PHYSICS_FX_SHAPE,
			target::ASSET_TYPE_PHYSICS_SFX_EVENT_ASSET, target::ASSET_TYPE_FOOTSTEPSFXTABLE,
			target::ASSET_TYPE_MATERIALTINTANIMATIONPARAMS, target::ASSET_TYPE_SOUNDSPEAKERMAP, target::ASSET_TYPE_REVERBPRESET,
			target::ASSET_TYPE_SOUNDCONE, target::ASSET_TYPE_SNDFILTER, target::ASSET_TYPE_SOUNDSUBMIX, target::ASSET_TYPE_MLDEFORMER,
			target::ASSET_TYPE_MLDEFORMERBINDING, target::ASSET_TYPE_SNDBREATHSTATE, target::ASSET_TYPE_VEHICLETUNABLES,
			target::ASSET_TYPE_CHARCOLLBOUNDS, target::ASSET_TYPE_WEATHERTILE, target::ASSET_TYPE_SNDREVERB, target::ASSET_TYPE_AIOBSTACLE,
			target::ASSET_TYPE_SNDOCCLUSION, target::ASSET_TYPE_XANIMSETALIAS, target::ASSET_TYPE_SNDACOUSTICS,
			target::ASSET_TYPE_XANIM_DYNAMICBONES, target::ASSET_TYPE_SNDAMBIENTELEMENT, target::ASSET_TYPE_SNDAMBIENT,
			target::ASSET_TYPE_FOOTSTEPSFXOVERRIDE, target::ASSET_TYPE_IKPARAMETERS, target::ASSET_TYPE_INDOOREXCLUSIONTILE,
			target::ASSET_TYPE_VISIONSET, target::ASSET_TYPE_GOBO, target::ASSET_TYPE_COMWORLD, target::ASSET_TYPE_SNDMUSICSET,
			target::ASSET_TYPE_WEATHERWIND, target::ASSET_TYPE_XANIM_PROCEDURALBONES, target::ASSET_TYPE_CINEMATIC_MOTION,
			target::ASSET_TYPE_MOVINGPLATFORM, target::ASSET_TYPE_XCAM, target::ASSET_TYPE_SNDOCCLUSIONSETTING,
			target::ASSET_TYPE_SOUND_BANK, target::ASSET_TYPE_SOUND_BANK_TRANSIENT, target::ASSET_TYPE_MAP_ENTS_TRZONE,
			target::ASSET_TYPE_SNDTABLE, target::ASSET_TYPE_CUSTOMDAMAGEPATTERN, target::ASSET_TYPE_WEAPONTUNABLES,
			target::ASSET_TYPE_SFX_PACKAGE, target::ASSET_TYPE_XANIMPARTS, target::ASSET_TYPE_XANIMSETPARAMETERS,
			target::ASSET_TYPE_XANIMSETSTATE, target::ASSET_TYPE_XANIMSET, target::ASSET_TYPE_AIANIMSETTINGS, target::ASSET_TYPE_XANIMNODE,
			target::ASSET_TYPE_XANIMTREE, target::ASSET_TYPE_AIMARKUP, target::ASSET_TYPE_GESTURE, target::ASSET_TYPE_ANIM_PACKAGE,
			target::ASSET_TYPE_SPATIALCINEMATICS, target::ASSET_TYPE_SOCULLINGOCCLUSION, target::ASSET_TYPE_GFXWORLD_TRANSIENT_ZONE,
			target::ASSET_TYPE_VIRTUALCUTOUTMAP, target::ASSET_TYPE_SHOCK, target::ASSET_TYPE_PHYSICSASSET, target::ASSET_TYPE_XMODEL,
			target::ASSET_TYPE_ATTACHMENTBLUEPRINT, target::ASSET_TYPE_HUDOUTLINE, target::ASSET_TYPE_STREAMTREEASSET,
			target::ASSET_TYPE_SCRIPTBRUSHMODEL, target::ASSET_TYPE_GROUNDDEFORMATIONVIS, target::ASSET_TYPE_WEATHER,
			target::ASSET_TYPE_WEATHERSTATE, target::ASSET_TYPE_WEATHERMAP, target::ASSET_TYPE_IMPACTTYPETOIMPACTFXTABLE,
			target::ASSET_TYPE_DISMEMBERMENT, target::ASSET_TYPE_AIIMPACTVFXTABLE, target::ASSET_TYPE_WATERVIS,
			target::ASSET_TYPE_MAPVOXELIZEDSTATEFORMAT, target::ASSET_TYPE_LIGHTSTATE, target::ASSET_TYPE_WATERSYSTEM,
			target::ASSET_TYPE_DYN_ENTITY_LIST, target::ASSET_TYPE_SUIT, target::ASSET_TYPE_GAMEPROPS, target::ASSET_TYPE_VEHICLE,
			target::ASSET_TYPE_CHARACTER, target::ASSET_TYPE_AITYPE, target::ASSET_TYPE_SURFACE_FX, target::ASSET_TYPE_GFXWORLD,
			target::ASSET_TYPE_FXWORLD, target::ASSET_TYPE_MAP_ENTS, target::ASSET_TYPE_MAP_FX_OBJECTS,
			target::ASSET_TYPE_MAP_GAME_OBJECTS, target::ASSET_TYPE_CLIPMAP, target::ASSET_TYPE_COLLISION_TILE,
			target::ASSET_TYPE_STREAMING_INFO,
		};

		auto type_position(const target::XAssetType type)
		{
			const auto position = std::ranges::find(stock_type_order, type);
			return position != stock_type_order.end() ? position : std::ranges::find(stock_type_order, target::ASSET_TYPE_XMODEL);
		}

		void write_csv(const std::string& zone_name)
		{
			std::ranges::stable_sort(csv_rows, {}, [](const auto& row)
			{
				return type_position(row.first);
			});

			std::string text;
			for (const auto& [type, row] : csv_rows)
			{
				text += row + "\n";
			}

			filesystem::file file(zone_name + ".csv");
			file.open("wb");
			file.write(text);
			file.close();
			csv_rows.clear();
			csv_row_names.clear();
		}
	}

	const std::filesystem::path& sat_folder()
	{
		return target_folder;
	}

	const std::string& map_name()
	{
		return current_map;
	}

	void add_csv_row(const target::XAssetType type, const std::string_view name)
	{
		if (auto row = std::format("{},{}", target::type_to_string(type), name); csv_row_names.emplace(row).second)
		{
			csv_rows.emplace_back(type, std::move(row));
		}
	}
}

namespace zonetool::convert::t10_sat
{
	namespace
	{
		namespace converters = zonetool::t10::converter::sat;

		std::map<std::int32_t, std::size_t> skipped_types;
		std::set<std::int32_t> converted_types;

		void dump_asset(const std::int32_t type, void* header)
		{
			namespace source = zonetool::t10;
			namespace target = zonetool::sat;

			converted_types.emplace(type);
			switch (type)
			{
#define CONVERT_SAME_LAYOUT(type_, class_, struct_) \
			case source::type_: \
				converters::same_layout_assets::dump<target::class_, target::struct_>(static_cast<source::struct_*>(header), target::type_); \
				break;
			T10_SAT_SAME_LAYOUT_ASSETS(CONVERT_SAME_LAYOUT)
#undef CONVERT_SAME_LAYOUT
#define CONVERT(type_, namespace_, struct_) \
			case source::type_: \
				converters::namespace_::dump(static_cast<source::struct_*>(header)); \
				break;
			T10_SAT_CONVERTED_ASSETS(CONVERT)
#undef CONVERT
			default:
				skipped_types[type]++;
				break;
			}
		}

		void setup(const std::filesystem::path& target_game_path)
		{
			converters::target_folder = target_game_path;
		}

		template <typename Asset, typename T>
		void dump_empty(const zonetool::t10::XAssetType source_type, const zonetool::sat::XAssetType target_type, const std::string& zone_name)
		{
			if (converted_types.contains(source_type))
			{
				return;
			}

			T result{};
			result.name = zonetool::sat::xhash(zone_name);
			converters::dump_target<Asset>(target_type, &result);
		}

		void dump_required_assets(const std::string& zone_name)
		{
			namespace source = zonetool::t10;
			namespace target = zonetool::sat;

			if (!converted_types.contains(source::ASSET_TYPE_GFXWORLD))
			{
				return;
			}

			dump_empty<target::vtm_data, target::VtmData>(source::ASSET_TYPE_VTMDATA, target::ASSET_TYPE_VTMDATA, zone_name);
			dump_empty<target::vhm_data, target::VHMData>(source::ASSET_TYPE_VHMDATA, target::ASSET_TYPE_VHMDATA, zone_name);
			dump_empty<target::world_event_data, target::WorldEventData>(source::ASSET_TYPE_WORLD_EVENT_DATA, target::ASSET_TYPE_WORLD_EVENT_DATA, zone_name);
			converters::navmesh::dump_missing(zone_name);
		}

		void finish(const std::string& zone_name)
		{
			dump_required_assets(zone_name);
			converters::shared_assets::dump_missing(zone_name, dump_asset);
			for (const auto& [type, count] : skipped_types)
			{
				ZONETOOL_WARNING("%zu %s assets are not converted to SAT", count, zonetool::t10::type_to_string(static_cast<zonetool::t10::XAssetType>(type)));
			}

			skipped_types.clear();
			converted_types.clear();
			converters::techset_catalog::dump_techsets(zone_name);
			converters::write_csv(zone_name);
		}

		std::vector<std::string> required_zones(const std::string& zone_name)
		{
			converters::current_map = zone_name;

			if (zone_name.starts_with("techsets_"))
			{
				return {};
			}

			return {"techsets_" + zone_name, "ww_" + zone_name, "eng_" + zone_name};
		}
	}

	const converter& definition()
	{
		static const converter t10_sat
		{
			.source = "t10",
			.target = "sat",
			.dump_asset = dump_asset,
			.setup = setup,
			.finish = finish,
			.required_zones = required_zones,
		};

		return t10_sat;
	}
}
