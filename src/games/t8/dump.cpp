#include <std_include.hpp>
#include "t8.hpp"
#include "zone/loader.hpp"

#include <game.hpp>
#include <io/game_files.hpp>
#include <io/output_cache.hpp>

namespace zonetool::t8
{
	namespace
	{
		constexpr const char* asset_type_names[]
		{
			"physpreset",
			"physconstraints",
			"destructibledef",
			"xanim",
			"xmodel",
			"xmodelmesh",
			"material",
			"computeshaderset",
			"techset",
			"image",
			"sound",
			"col_map",
			"com_map",
			"game_map",
			"gfx_map",
			"fonticon",
			"localizeentry",
			"localizelist",
			"gesture",
			"gesturetable",
			"weapon",
			"weaponfull",
			"weapontunables",
			"cgmediatable",
			"playersoundstable",
			"playerfxtable",
			"sharedweaponsounds",
			"attachment",
			"attachmentunique",
			"weaponcamo",
			"customizationtable",
			"customizationtable_feimages",
			"snddriverglobals",
			"fx",
			"tagfx",
			"klf",
			"impactsfxtable",
			"impactsoundstable",
			"aitype",
			"character",
			"xmodelalias",
			"rawfile",
			"animtree",
			"stringtable",
			"structuredtable",
			"leaderboarddef",
			"ddl",
			"glasses",
			"scriptparsetree",
			"scriptparsetreedbg",
			"scriptparsetreeforced",
			"keyvaluepairs",
			"vehicle",
			"tracer",
			"surfacefxtable",
			"surfacesounddef",
			"footsteptable",
			"entityfximpacts",
			"entitysoundimpacts",
			"zbarrier",
			"vehiclefxdef",
			"vehiclesounddef",
			"typeinfo",
			"scriptbundle",
			"scriptbundlelist",
			"rumble",
			"bulletpenetration",
			"locdmgtable",
			"aimtable",
			"shoottable",
			"playerglobaltunables",
			"animselectortable",
			"animmappingtable",
			"animstatemachine",
			"behaviortree",
			"behaviorstatemachine",
			"ttf",
			"sanim",
			"lightdescription",
			"shellshock",
			"statuseffect",
			"cinematic_camera",
			"cinematic_sequence",
			"spectate_camera",
			"xcam",
			"bgcache",
			"texturecombo",
			"flametable",
			"bitfield",
			"maptable",
			"maptablelist",
			"maptableloadingimages",
			"maptablepreviewimages",
			"maptableentrylevelassets",
			"objective",
			"objectivelist",
			"navmesh",
			"navvolume",
			"laser",
			"beam",
			"streamerhint",
			"flowgraph",
			"postfxbundle",
			"luafile",
			"luafiledebug",
			"renderoverridebundle",
			"staticlevelfxlist",
			"triggerlist",
			"playerroletemplate",
			"playerrolecategorytable",
			"playerrolecategory",
			"characterbodytype",
			"playeroutfit",
			"gametypetable",
			"feature",
			"featuretable",
			"unlockableitem",
			"unlockableitemtable",
			"entitylist",
			"playlists",
			"playlistglobalsettings",
			"playlistschedule",
			"motionmatchinginput",
			"blackboard",
			"tacticalquery",
			"playermovementtunables",
			"hierarchicaltasknetwork",
			"ragdoll",
			"storagefile",
			"storagefilelist",
			"charmixer",
			"storeproduct",
			"storecategory",
			"storecategorylist",
			"rank",
			"ranktable",
			"prestige",
			"prestigetable",
			"firstpartyentitlement",
			"firstpartyentitlementlist",
			"entitlement",
			"entitlementlist",
			"sku",
			"labelstore",
			"labelstorelist",
			"cpu_occlusion_data",
			"lighting",
			"streamerworld",
			"talent",
			"playertalenttemplate",
			"playeranimation",
			"<unused>",
			"terraingfx",
			"highlightreelinfodefines",
			"highlightreelprofileweighting",
			"highlightreelstarlevels",
			"dlogevent",
			"rawstring",
			"ballisticdesc",
			"streamkey",
			"rendertargets",
			"drawnodes",
			"grouplodmodel",
			"fxlibraryvolume",
			"arenaseasons",
			"sprayorgestureitem",
			"sprayorgesturelist",
			"hwplatform",
		};

		static_assert(std::size(asset_type_names) == ASSET_TYPE_COUNT);

		std::string asset_csv(const std::vector<loaded_asset>& assets)
		{
			std::string text;
			for (const auto& asset : assets)
			{
				text += std::format("{},{}\n", type_to_string(asset.type), get_asset_name(asset.type, asset.header));
			}

			return text;
		}

		void write_asset_list(const loaded_zone& zone)
		{
			filesystem::file file(std::format("{}.csv", zone.name));
			file.open("wb");
			file.write(asset_csv(zone.assets));
			file.close();
		}

		std::vector<std::unique_ptr<loaded_zone>> load_required_zones(const converter* converter, const std::string& zone_name)
		{
			std::vector<std::unique_ptr<loaded_zone>> zones;
			if (!converter || !converter->required_zones)
			{
				return zones;
			}

			for (const auto& name : converter->required_zones(zone_name))
			{
				const auto path = game_files::find_zone(name);
				if (!path)
				{
					ZONETOOL_WARNING("Required zone \"%s\" not found", name.data());
					continue;
				}

				ZONETOOL_INFO("Loading required zone \"%s\"...", name.data());
				read_assets(*zones.emplace_back(open_zone(*path)));
			}

			return zones;
		}
	}

	const char* type_to_string(const XAssetType type)
	{
		return type < ASSET_TYPE_COUNT ? asset_type_names[type] : "unknown";
	}

	void dump_zone(const std::filesystem::path& zone_folder, const std::filesystem::path& zone_path, const converter* converter)
	{
		filesystem::set_zone_folder(zone_folder);
		filesystem::set_fastfile(zone_path.stem().string());
		filesystem::set_language("english", "eng");
		const auto _ = gsl::finally(db_clear);
		const dump_cache_scope cache(filesystem::get_dump_path());
		const auto required_zones = load_required_zones(converter, zone_path.stem().string());
		const auto zone = open_zone(zone_path);

		std::string error;
		try
		{
			read_assets(*zone);
		}
		catch (const std::exception& e)
		{
			error = e.what();
		}

		write_asset_list(*zone);
		if (converter && !error.empty())
		{
			throw std::runtime_error(error);
		}

		for (const auto& asset : zone->assets)
		{
			const auto& loader = get_asset_loader(asset.type);
			if (converter)
			{
				converter->dump_asset(asset.type, asset.header);
			}
			else if (loader.dump)
			{
				loader.dump(asset.header);
			}
		}

		if (converter && converter->finish)
		{
			converter->finish(zone->name);
		}

		if (!error.empty())
		{
			throw std::runtime_error(std::format("dumped {} assets, stopped at {}", zone->assets.size(), error));
		}
	}

	void verify_zone([[maybe_unused]] const std::filesystem::path& zone_folder, const std::filesystem::path& zone_path)
	{
		const auto _ = gsl::finally(db_clear);
		const auto zone = open_zone(zone_path);
		read_assets(*zone);

		for (auto block = static_cast<std::uint8_t>(XFILE_BLOCK_VIRTUAL); block < XFILE_BLOCK_MEMMAPPED; block++)
		{
			const auto position = zone->reader->block_position(block);
			if (position != zone->file.block_sizes[block])
			{
				throw std::runtime_error(std::format("block {} holds 0x{:X} of 0x{:X} bytes", block, position, zone->file.block_sizes[block]));
			}
		}
	}

	std::string list_zone([[maybe_unused]] const std::filesystem::path& zone_folder, const std::filesystem::path& zone_path)
	{
		const auto _ = gsl::finally(db_clear);
		const auto zone = open_zone(zone_path);
		try
		{
			read_assets(*zone);
			return asset_csv(zone->assets);
		}
		catch (const std::exception& e)
		{
			ZONETOOL_WARNING("Zone \"%s\": the list has no asset names, %s", zone->name.data(), e.what());
		}

		std::string text;
		for (auto i = 0; i < zone->list.assetCount; i++)
		{
			text += std::format("{},\n", type_to_string(zone->list.assets[i].type));
		}

		return text;
	}

	std::string inspect_zone([[maybe_unused]] const std::filesystem::path& zone_folder, const std::filesystem::path& zone_path)
	{
		const auto zone = open_zone(zone_path);

		std::array<std::size_t, ASSET_TYPE_COUNT> counts{};
		for (auto i = 0; i < zone->list.assetCount; i++)
		{
			const auto type = zone->list.assets[i].type;
			if (type >= ASSET_TYPE_COUNT)
			{
				throw std::runtime_error(std::format("asset {} has type {}", i, static_cast<int>(type)));
			}

			counts[type]++;
		}

		auto text = std::format("strings: {}\nassets: {}\n", zone->list.stringCount, zone->list.assetCount);
		for (std::size_t type = 0; type < counts.size(); type++)
		{
			if (counts[type])
			{
				text += std::format("  {:>3} {}: {}\n", type, asset_type_names[type], counts[type]);
			}
		}

		return text;
	}
}
