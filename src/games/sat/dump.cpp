#include <std_include.hpp>
#include "sat.hpp"
#include "zone/loader.hpp"
#include <zone/reference_zone.hpp>

#include <game.hpp>
#include <io/output_cache.hpp>

namespace zonetool::sat
{
	namespace
	{
		constexpr const char* asset_type_names[]
		{
			"physicssfxeventasset",
			"physicsvfxeventasset",
			"physicsasset",
			"physicsfxpipeline",
			"physicsfxshape",
			"physicsdebugdata",
			"xanim",
			"xmodelsurfs",
			"xmodel",
			"mayhem",
			"material",
			"computeshader",
			"libshader",
			"techset",
			"image",
			"soundglobalvolmod",
			"soundglobalentchannel",
			"soundglobalcontext",
			"soundglobalwhizby",
			"soundglobalbulletcrack",
			"soundglobalocclusion",
			"soundglobalsurfaceinfo",
			"soundglobalcurve",
			"soundglobaldoppler",
			"soundglobalnametable",
			"soundglobalweaponreflect",
			"soundbank",
			"soundbanktransient",
			"col_map",
			"com_map",
			"world_event_data",
			"glass_map",
			"aipaths",
			"navmesh",
			"tacgraph",
			"map_game_objects",
			"map_fx_objects",
			"map_ents",
			"map_ents_trzone",
			"fx_map",
			"gfx_map",
			"gfx_map_trzone",
			"iesprofile",
			"lightdef",
			"gradingclut",
			"fogspline",
			"pbgbloom",
			"pbgcurve",
			"pbgcolor",
			"pbgeffects",
			"atmosphericfog",
			"volumetricfog",
			"pbgpostfxbundle",
			"pbgpostfxbundlenvt",
			"gesture",
			"localize",
			"attachment",
			"weapon",
			"particlesystem",
			"surfacefx",
			"aitype",
			"character",
			"xmodelalias",
			"rawfile",
			"gscobj",
			"gscgdb",
			"stringtable",
			"ddl",
			"tracer",
			"vehicle",
			"netconststrings",
			"luafile",
			"luadebugfile",
			"scriptable",
			"vectorfield",
			"particlesimanimation",
			"streaminginfo",
			"laser",
			"gameprops",
			"materialstandard",
			"ttf",
			"suit",
			"suitanimpackage",
			"camera",
			"hudoutline",
			"rumble",
			"rumblegraph",
			"animpkg",
			"sfxpkg",
			"vfxpkg",
			"footstepvfx",
			"behaviortree",
			"behaviorsequencer",
			"sightconfig",
			"sightconfigtemplate",
			"aiasm",
			"proceduralbones",
			"dynamicbones",
			"reticle",
			"xanimcurve",
			"coverselector",
			"battlechattertree",
			"battlechatterevent",
			"enemyselector",
			"clientcharacter",
			"clothasset",
			"cinematicmotion",
			"accessory",
			"locdmgtable",
			"bullet_penetration",
			"scriptbundle",
			"blendspace2d",
			"xcam",
			"camo",
			"xcompositemodel",
			"xmodeldetailcollision",
			"keyvaluepairs",
			"stterrain",
			"vhmdata",
			"vtmdata",
			"collisiontile",
			"execution",
			"carryobject",
			"soundbanklist",
			"weaponaccuracy",
			"decalvolumematerial",
			"decalvolumemask",
			"dynentitylist",
			"fx_map_trzone",
			"volumetricheightmap",
			"dlogschema",
			"edgelist",
			"standaloneumbratome",
			"xboneset",
			"ragdollasset",
			"physicsbonegraph",
			"curve",
			"skeletonconstraints",
			"triggereffect",
			"weapontrigger",
			"volumetriccloud",
			"codcasterdata",
			"watersystem",
			"waterbuoyancy",
			"keybinds",
			"calloutmarkerping",
			"lightstate",
			"radianttelemetry",
			"aimarkup",
			"aimarkup_generated",
			"scenario",
			"ai_interaction",
			"mapvoxelizedstateformat",
			"watervis",
			"gametype",
			"gametypetable",
			"sndmodifier",
			"weaponblueprint",
			"attachmentblueprint",
			"movingplatform",
			"hwconfig",
			"timelapsesky",
			"hwconfiguratorinfo",
			"objectivedata",
			"font",
			"motionmatchingfeatures",
			"motionmatchingset",
			"gametypestatdata",
			"fonticon",
			"calloutmarkerpingwheel",
			"zivart",
			"movie",
			"mapinfo",
			"maptable",
			"achievement",
			"achievementlist",
			"materialdebugdata",
			"scriptablevariant",
			"leagueplayseasons",
			"settingcontext",
			"ai_eventlist",
			"soundevent",
			"calloutmarkerpingmetadata",
			"project",
			"projecttable",
			"gamemode",
			"sndasset",
			"gfxumbratome",
			"audiovisualizer",
			"materialanimationparams",
			"nameplatesettings",
			"reactiveaudioparams",
			"reactivevfxpackage",
			"materialsfxtable",
			"footstepsfxtable",
			"reactivestageset",
			"impactsfxtable",
			"aiimpactvfxtable",
			"typeinfo",
			"handplantsfxtable",
			"sndtable",
			"equipmentsfx",
			"soundsubmix",
			"storagefile",
			"ecsasset",
			"trackerfootstepfx",
			"playerspawninfluencer",
			"soundspeakermap",
			"reverbpreset",
			"aishootstyleslist",
			"operatorlist",
			"operator",
			"operatorskin",
			"dismemberment",
			"conversation",
			"xanimnode",
			"sndcurve",
			"ttlos",
			"materialtintanimationparams",
			"materialuvanimationparams",
			"materialcamoanimationparams",
			"materialanimation",
			"impactfxtable",
			"impacttypetoimpactfxtable",
			"reactiveoperator",
			"vehicletrick",
			"reactiveaudiopackage",
			"ambientsfxpackage",
			"objectstoreproject",
			"objectstoregamemode",
			"proceduralbonelodsettings",
			"genericblueprint",
			"hwconfigtieredgroup",
			"soundcone",
			"sndmasterpreset",
			"sndfilter",
			"sndfutz",
			"xanimtree",
			"socialplayerprofile",
			"localizeassetentrydev",
			"mldeformer",
			"mldeformerbinding",
			"xanimparammodifier",
			"aispline",
			"emote",
			"emotetransient",
			"worldmodelattachment",
			"materialflipbookparams",
			"materialuvdistortionparams",
			"chroma",
			"vehicletunables",
			"sndweaponreflectiondeltatweaks",
			"sndadsr",
			"sndbreathstate",
			"vehicleblueprint",
			"charcollbounds",
			"weather",
			"weatherstate",
			"weathermap",
			"weathertile",
			"sndtimescale",
			"sndreverb",
			"aiobstacle",
			"spray",
			"sndocclusion",
			"sndadsrzone",
			"xanimset",
			"xanimsetstate",
			"xanimsetalias",
			"xanimsetparameters",
			"grounddeformationvis",
			"aibcsoundaliastable",
			"airoutine",
			"aiactionsettings",
			"sndacoustics",
			"scriptbrushmodel",
			"weathersurfacetypemapping",
			"compassdata",
			"shockwave",
			"bonetoggleparams",
			"playerlookatprofile",
			"weatherenvironmentsfxpackage",
			"ai_token_collections",
			"ai_token_definitions",
			"ai_token_stealing_definitions",
			"ai_token_types",
			"posematchingtransitionset",
			"posematchingasmconfig",
			"deployableweaponconfig",
			"aianimsettings",
			"parachutedata",
			"downloadgroupset",
			"sndambient",
			"sndambientelement",
			"sndfullocclusion",
			"weatherimpactsfxtable",
			"indexedlisttype",
			"footstepsfxoverride",
			"volumetricsmokesettings",
			"timeline",
			"radar",
			"ikparameters",
			"indoorexclusiontile",
			"contraildata",
			"vehleanoutanimcurveset",
			"visionset",
			"objectstoretitleidgroup",
			"sndzoneweather",
			"weatherprecipitationsfxpackage",
			"gobo",
			"footstepsurfacetable",
			"weatherdistantsfxpackage",
			"hyperpose",
			"iktarget",
			"sndmusicset",
			"physicsmateriallibrary",
			"physicsbodyqualitylibrary",
			"physicsmotionpropertieslibrary",
			"impulsemotion",
			"weatherwind",
			"bestplaycam",
			"aidebugdata",
			"bonefollowermappinggraph",
			"soundbankpackage",
			"perlinnoise",
			"botbtconstants",
			"dismembermenttype",
			"deatheffect",
			"weathersoundthresholds",
			"sndocclusionsetting",
			"weaponsndreflectionzone",
			"weaponsndreflections",
			"objectstoreddlconfig",
			"objectstoreddlconfiggroup",
			"grappleweapontunables",
			"unlockfeedconfig",
			"cinematicscene",
			"customdamagepattern",
			"objective",
			"codcasterteamcustomization",
			"hyperposeasmasset",
			"weapontunables",
			"bulletpenetrationset",
			"lensflare",
			"mlmodel",
			"assetstreamcollection",
			"sndvolmod",
			"importsettingconfig",
			"omnvar",
			"whizbysfx",
			"sndcontext",
			"bulletcracksfx",
			"heatmapradar",
			"unlockfeeditem",
			"codcastergameplaystat",
			"sndchannels",
			"omnvarlist",
			"materialfloattable",
			"hyperposegamefeatures",
			"xanimpayload",
			"grenadeutilityspec",
			"spatialcinematics",
			"footstepdecaldescription",
			"vehiclerevsfx",
			"foliagesfxtable",
			"foliagevfxtable",
			"turretshootstyle",
			"foliageimpactfxtable",
			"builddigest",
			"streamtreeasset",
			"perk",
			"gunnyarchetype",
			"weatherlayer",
			"bloodtraildecaldescription",
			"pathdatatools",
			"weatherlayermask",
			"gamemodeinit",
			"projectinit",
			"fastfilemodule",
			"hwconfiggroup",
			"glassmaterialsettings",
			"socullingocclusion",
			"gpudatabuffer",
			"visualscript",
			"gamemodefeatureflags",
			"gamemodescenario",
			"weaponarchetype",
			"notifgroup",
			"operatorvoicepackage",
			"rgblogitechprofile",
			"virtualcutoutmap",
			"indexedlisttypedev",
			"weathersettings",
			"sndbreathsettings",
			"serverculling",
			"hwconfigregistry",
			"xlens",
			"sndhdrsettings",
			"sndhdrloudness",
			"weaponwearable",
			"operatorbonesync",
			"metabonelist",
			"sndtagmanager",
			"playerspawnsettings",
			"shock",
			"spikeprofilerconfig",
			"spikeprofilersettings",
		};

		static_assert(std::size(asset_type_names) == ASSET_TYPE_COUNT);

		template <typename Asset, typename S>
		void dump_if_supported(S* header)
		{
			if constexpr (requires { Asset::dump(header); })
			{
				Asset::dump(header);
			}
		}

		void dump_asset(const loaded_asset& asset)
		{
			switch (asset.type)
			{
#define DUMP_ASSET(type, asset_class, struct_name) \
			case type: \
				dump_if_supported<asset_class>(static_cast<struct_name*>(asset.header)); \
				break;
				SAT_ASSETS(DUMP_ASSET)
				SAT_READ_ONLY_ASSETS(DUMP_ASSET)
#undef DUMP_ASSET
			default:
				break;
			}
		}

		void report_late_assets(const std::vector<late_asset>& assets)
		{
			for (const auto& asset : assets)
			{
				if (asset.type != ASSET_TYPE_SCRIPTABLE) // late in stock zones
				{
					ZONETOOL_WARNING("%s \"%s\" comes after the %s that uses it", type_to_string(asset.type), asset.name.data(), type_to_string(asset.user_type));
				}
			}
		}

		std::string asset_csv(const std::vector<loaded_asset>& assets)
		{
			std::string text;
			for (const auto& asset : assets)
			{
				text += std::format("{},{}{}\n", type_to_string(asset.type),
					asset.referenced ? "," : "", get_asset_name(asset.type, asset.header));
			}

			return text;
		}

		void write_asset_csv(const loaded_zone& zone, const converter* converter)
		{
			const auto text = asset_csv(zone.assets);

			const auto write = [&](const std::string& file_name)
			{
				filesystem::file csv(file_name);
				csv.open("wb");
				csv.write(text);
				csv.close();
			};

			write(zone.name + ".csv");
			if (converter)
			{
				write(std::format("{}.{}.csv", zone.name, converter->source));
			}
		}

		void write_encrypted_script_strings(const loaded_zone& zone)
		{
			if (zone.encrypted_script_strings.empty())
			{
				return;
			}

			std::string text;
			for (const auto& string : zone.encrypted_script_strings)
			{
				for (const auto value : string)
				{
					text += std::format("{:02x}", static_cast<std::uint8_t>(value));
				}

				text += '\n';
			}

			filesystem::file file("scriptstrings\\" + zone.name + ".txt");
			file.open("wb");
			file.write(text);
			file.close();
		}

		void prepare_paths(const std::filesystem::path& zone_folder, const std::filesystem::path& zone_path)
		{
			filesystem::set_zone_folder(zone_folder);
			filesystem::set_fastfile(zone_path.stem().string());
		}

		std::vector<std::unique_ptr<loaded_zone>> load_required_zones(const converter* converter, const std::filesystem::path& zone_path)
		{
			std::vector<std::unique_ptr<loaded_zone>> zones;
			if (!converter)
			{
				return zones;
			}

			const auto zone_name = zone_path.stem().string();
			const auto names = converter->required_zones ? converter->required_zones(zone_name) : std::vector<std::string>{};
			for (const auto& name : names)
			{
				if (name == zone_name)
				{
					continue;
				}

				const auto path = game_files::find_zone(name);
				if (!path)
				{
					ZONETOOL_WARNING("Required zone \"%s\" not found", name.data());
					continue;
				}

				ZONETOOL_INFO("Loading required zone \"%s\"...", name.data());
				zones.emplace_back(load_zone(*path));
			}

			reference_zone::load(zones, zone_name, [](const std::string& name) { return game_files::find_zone(name); },
				[](const std::filesystem::path& path) { return load_zone(path); });

			return zones;
		}
	}

	const char* type_to_string(const XAssetType type)
	{
		return asset_type_names[type];
	}

	std::int32_t type_to_int(const std::string& type)
	{
		for (std::int32_t i = 0; i < ASSET_TYPE_COUNT; i++)
		{
			if (asset_type_names[i] == type)
			{
				return i;
			}
		}

		return -1;
	}

	std::uint32_t text_hash(const std::string_view text)
	{
		auto hash = 0x811C9DC5u;
		for (const auto c : text)
		{
			hash = (hash ^ static_cast<std::uint8_t>(c)) * 0x1000193u;
		}

		return hash;
	}

	std::uint32_t type_hash(const XAssetType type)
	{
		return text_hash(asset_type_names[type]);
	}

	std::int32_t type_from_hash(const std::uint32_t hash)
	{
		static const auto types = []
		{
			std::unordered_map<std::uint32_t, std::int32_t> map;
			for (std::int32_t i = 0; i < ASSET_TYPE_COUNT; i++)
			{
				map.emplace(type_hash(static_cast<XAssetType>(i)), i);
			}

			return map;
		}();

		const auto type = types.find(hash);
		return type != types.end() ? type->second : -1;
	}

	bool is_valid_asset_type(const std::string& type)
	{
		return type_to_int(type) >= 0;
	}

	void dump_zone(const std::filesystem::path& zone_folder, const std::filesystem::path& zone_path, const converter* converter)
	{
		const auto _ = gsl::finally(db_clear);

		prepare_paths(zone_folder, zone_path);
		const dump_cache_scope cache(filesystem::get_dump_path());
		const auto required_zones = load_required_zones(converter, zone_path);
		ZONETOOL_INFO("Loading zone \"%s\"...", zone_path.stem().string().data());
		const auto zone = load_zone(zone_path);

		ZONETOOL_INFO("Dumping %zu assets...", zone->assets.size());
		for (const auto& asset : zone->assets)
		{
			if (asset.referenced)
			{
				continue;
			}

			try
			{
				if (converter)
				{
					converter->dump_asset(asset.type, asset.header);
				}
				else
				{
					dump_asset(asset);
				}
			}
			catch (const std::exception& e)
			{
				ZONETOOL_ERROR("Failed to dump %s \"%s\": %s", type_to_string(asset.type),
					get_asset_name(asset.type, asset.header).data(), e.what());
			}
		}

		reference_zone::dump(*zone, required_zones, [&](const loaded_asset& asset)
		{
			try
			{
				converter->dump_asset(asset.type, asset.header);
			}
			catch (const std::exception& e)
			{
				ZONETOOL_ERROR("Failed to dump %s \"%s\": %s", type_to_string(asset.type), get_asset_name(asset.type, asset.header).data(), e.what());
			}
		});

		write_asset_csv(*zone, converter);
		write_encrypted_script_strings(*zone);
		if (converter && converter->finish)
		{
			converter->finish(zone->name);
		}
		ZONETOOL_INFO("Zone \"%s\" dumped to %s", zone->name.data(), filesystem::get_dump_path().data());
	}

	void dump_asset(const std::filesystem::path& zone_folder, const std::filesystem::path& zone_path, const std::string& type_name,
		const std::string& name, const converter* converter)
	{
		const auto type = type_to_int(type_name);
		if (type < 0)
		{
			throw std::runtime_error(std::format("unknown asset type \"{}\"", type_name));
		}

		const auto _ = gsl::finally(db_clear);

		prepare_paths(zone_folder, zone_path);
		const auto required_zones = load_required_zones(converter, zone_path);
		const auto is_wanted = [&](const loaded_asset& entry)
		{
			return entry.type == type && !entry.referenced && (name == "*" || name == get_asset_name(entry.type, entry.header));
		};

		const auto zone = name == "*" ? load_zone(zone_path) : load_zone(zone_path, is_wanted);

		std::vector<const loaded_asset*> assets;
		for (const auto& entry : zone->assets)
		{
			if (is_wanted(entry))
			{
				assets.emplace_back(&entry);
			}
		}

		if (assets.empty())
		{
			throw std::runtime_error(std::format("{} \"{}\" is not in zone \"{}\"", type_name, name, zone->name));
		}

		filesystem::set_dump_folder("assets");
		for (const auto* asset : assets)
		{
			if (converter)
			{
				converter->dump_asset(asset->type, asset->header);
			}
			else
			{
				dump_asset(*asset);
			}
		}

		if (converter && converter->finish)
		{
			converter->finish(zone->name);
		}

		ZONETOOL_INFO("%s \"%s\" dumped to %s", type_name.data(), name.data(), filesystem::get_dump_path().data());
	}

	void verify_zone(const std::filesystem::path& zone_folder, const std::filesystem::path& zone_path)
	{
		const auto _ = gsl::finally(db_clear);

		prepare_paths(zone_folder, zone_path);
		std::vector<std::string> failures;
		const auto zone = load_zone(zone_path, {}, &failures);
		if (!failures.empty())
		{
			for (const auto& failure : failures)
			{
				ZONETOOL_ERROR("%s", failure.data());
			}

			throw std::runtime_error(std::format("{} of {} assets failed", failures.size(), zone->assets.size() + failures.size()));
		}

		for (std::uint8_t block = 0; block < zone->file.block_sizes.size(); block++)
		{
			const auto size = block == XFILE_BLOCK_TEMP_PRELOAD ? zone->preload_block_size : zone->reader->block_extent(block);
			if (size != zone->file.block_sizes[block])
			{
				throw std::runtime_error(std::format("block {} position 0x{:X} is not 0x{:X}", block, size, zone->file.block_sizes[block]));
			}
		}

		if (zone->preload_walk_size != zone->file.jup_header.preload_walk_size)
		{
			throw std::runtime_error(std::format("preload walk size 0x{:X} is not 0x{:X}", zone->preload_walk_size, zone->file.jup_header.preload_walk_size));
		}

		report_late_assets(zone->late_assets);
	}

	std::string list_zone(const std::filesystem::path& zone_folder, const std::filesystem::path& zone_path)
	{
		const auto _ = gsl::finally(db_clear);

		prepare_paths(zone_folder, zone_path);
		return asset_csv(load_zone(zone_path)->assets);
	}
}
