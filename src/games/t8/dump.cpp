#include <std_include.hpp>
#include "t8.hpp"
#include "zone/loader.hpp"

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

		std::size_t count_encrypted_strings(const XAssetList& list)
		{
			std::size_t count{};
			for (auto i = 0; i < list.stringCount; i++)
			{
				const auto text = list.strings[i];
				count += text && (text[0] & 0xC0) == 0x80;
			}

			return count;
		}
	}

	const char* type_to_string(const XAssetType type)
	{
		return type < ASSET_TYPE_COUNT ? asset_type_names[type] : "unknown";
	}

	std::string list_zone([[maybe_unused]] const std::filesystem::path& zone_folder, const std::filesystem::path& zone_path)
	{
		const auto zone = open_zone(zone_path);
		ZONETOOL_WARNING("Zone \"%s\": T8 has no asset readers, the list has no asset names", zone->name.data());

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

		auto text = std::format("strings: {} ({} encrypted)\nassets: {}\n", zone->list.stringCount,
			count_encrypted_strings(zone->list), zone->list.assetCount);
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
