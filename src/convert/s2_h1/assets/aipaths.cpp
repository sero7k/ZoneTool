#include <std_include.hpp>

#include "../include.hpp"
#include "aipaths.hpp"

#include <h1/assets/aipaths.hpp>

namespace zonetool::s2::converter::h1::aipaths
{
	namespace
	{
		std::uint16_t convert_type(const nodeType type)
		{
			switch (type)
			{
			case NODE_COVER_MULTI:
				return zonetool::h1::NODE_COVER_MULTI;
			case NODE_NEGOTIATION_BEGIN_3D: // S2 navmesh traversals, H1 agents walk 2D negotiation links
				return zonetool::h1::NODE_NEGOTIATION_BEGIN;
			case NODE_NEGOTIATION_END_3D:
				return zonetool::h1::NODE_NEGOTIATION_END;
			default:
				break;
			}

			if (type < NODE_COVER_MULTI)
			{
				return static_cast<std::uint16_t>(type);
			}

			if (type < NODE_NUMTYPES)
			{
				return static_cast<std::uint16_t>(type + 2);
			}

			ZONETOOL_WARNING("Unknown pathnode type %u, using NODE_PATHNODE", type);
			return zonetool::h1::NODE_PATHNODE;
		}

		void convert_node(const pathnode_t& node, zonetool::h1::pathnode_t& result)
		{
			const auto& constant = node.constant;
			auto& dest = result.constant;
			static_assert(sizeof(dest.___u9) == sizeof(constant.orientation));
			static_assert(sizeof(dest.parent) == sizeof(constant.parent));
			static_assert(sizeof(dest.___u11) == sizeof(constant.use));
			static_assert(sizeof(zonetool::h1::pathlink_s) == sizeof(pathlink_s));

			dest.type = convert_type(constant.type);
			dest.spawnflags = constant.spawnflags;
			dest.targetname = static_cast<zonetool::h1::scr_string_t>(constant.targetname);
			dest.script_linkName = static_cast<zonetool::h1::scr_string_t>(constant.script_linkName);
			dest.script_noteworthy = static_cast<zonetool::h1::scr_string_t>(constant.script_noteworthy);
			dest.target = static_cast<zonetool::h1::scr_string_t>(constant.target);
			dest.animscript = static_cast<zonetool::h1::scr_string_t>(constant.animscript);
			dest.animscriptfunc = constant.animscriptfunc;
			std::memcpy(dest.vLocalOrigin, constant.vLocalOrigin, sizeof(dest.vLocalOrigin));
			std::memcpy(&dest.___u9, &constant.orientation, sizeof(dest.___u9));
			std::memcpy(&dest.parent, &constant.parent, sizeof(dest.parent));
			std::memcpy(&dest.___u11, &constant.use, sizeof(dest.___u11));
			std::memcpy(dest.wOverlapNode, constant.wOverlapNode, sizeof(dest.wOverlapNode));
			dest.totalLinkCount = constant.totalLinkCount;
			dest.Links = reinterpret_cast<zonetool::h1::pathlink_s*>(constant.Links);
			dest.customangles = static_cast<zonetool::h1::scr_string_t>(0);
		}

		unsigned char* convert_zones(const PathData* asset, int& zone_count, utils::memory::allocator& allocator)
		{
			if (!asset->zoneCount || !asset->pathZones)
			{
				zone_count = 0;
				return nullptr;
			}

			if (asset->zoneCount > 0xFF)
			{
				ZONETOOL_WARNING("Path data %s has %d zones, H1 holds 255; zones dropped", asset->name, asset->zoneCount);
				zone_count = 0;
				return nullptr;
			}

			zone_count = asset->zoneCount;
			const auto zones = allocator.allocate_array<unsigned char>(asset->nodeCount);
			for (auto i = 0u; i < asset->nodeCount; i++)
			{
				zones[i] = asset->pathZones[i] == 0xFFFF ? 0xFF : static_cast<unsigned char>(asset->pathZones[i]);
			}

			return zones;
		}

		zonetool::h1::PathData* convert(PathData* asset, utils::memory::allocator& allocator)
		{
			const auto new_asset = allocator.allocate<zonetool::h1::PathData>();
			new_asset->name = asset->name;
			new_asset->nodeCount = asset->nodeCount;
			new_asset->nodes = allocator.allocate_array<zonetool::h1::pathnode_t>(asset->nodeCount);
			for (auto i = 0u; i < asset->nodeCount; i++)
			{
				convert_node(asset->nodes[i], new_asset->nodes[i]);
			}

			new_asset->parentIndexResolved = asset->parentIndexResolved;
			new_asset->version = 26;
			new_asset->visBytes = static_cast<int>(asset->visBytes);
			new_asset->pathVis = asset->pathVis;
			new_asset->nodeTreeCount = asset->nodeTreeCount;
			new_asset->nodeTree = reinterpret_cast<zonetool::h1::pathnode_tree_t*>(asset->nodeTree);
			new_asset->dynamicNodeGroupCount = asset->dynamicNodeGroupCount;
			new_asset->dynamicNodeGroups = reinterpret_cast<zonetool::h1::PathDynamicNodeGroup*>(asset->dynamicNodeGroups);
			new_asset->exposureBytes = asset->exposureBytes;
			new_asset->pathExposure = asset->pathExposure;
			new_asset->noPeekVisBytes = asset->noPeekVisBytes;
			new_asset->pathNoPeekVis = asset->pathNoPeekVis;
			new_asset->pathZones = convert_zones(asset, new_asset->zoneCount, allocator);
			new_asset->zonesBytes = new_asset->pathZones ? static_cast<int>(asset->nodeCount) : 0;
			new_asset->dynStatesBytes = asset->dynStatesBytes;
			new_asset->pathDynStates = asset->pathDynStates;
			return new_asset;
		}
	}

	void dump(PathData* asset)
	{
		utils::memory::allocator allocator;
		const auto converted = convert(asset, allocator);
		zonetool::h1::path_data::dump(converted);
		add_csv_row("aipaths", asset->name);
	}
}
