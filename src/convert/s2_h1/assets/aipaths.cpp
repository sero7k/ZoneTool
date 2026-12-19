#include <std_include.hpp>

#include "../include.hpp"
#include "aipaths.hpp"

#include <h1/assets/aipaths.hpp>

namespace zonetool::s2::converter::h1::aipaths
{
	namespace
	{
		namespace target = zonetool::h1;

		std::uint16_t convert_node_type(const nodeType type)
		{
			return type >= NODE_COVER_MULTI ? static_cast<std::uint16_t>(type + 2) : static_cast<std::uint16_t>(type);
		}

		void convert_node(const pathnode_t& node, target::pathnode_t& converted, utils::memory::allocator& allocator)
		{
			const auto& source = node.constant;
			auto& constant = converted.constant;
			constant.type = convert_node_type(source.type);
			constant.spawnflags = source.spawnflags;
			constant.targetname = static_cast<target::scr_string_t>(source.targetname);
			constant.script_linkName = static_cast<target::scr_string_t>(source.script_linkName);
			constant.script_noteworthy = static_cast<target::scr_string_t>(source.script_noteworthy);
			constant.target = static_cast<target::scr_string_t>(source.target);
			constant.animscript = static_cast<target::scr_string_t>(source.animscript);
			constant.animscriptfunc = source.animscriptfunc;
			std::memcpy(constant.vLocalOrigin, source.vLocalOrigin, sizeof(constant.vLocalOrigin));
			std::memcpy(constant.___u9.angles, source.orientation.angles, sizeof(constant.___u9.angles));
			std::memcpy(&constant.parent, &source.parent, sizeof(constant.parent));
			constant.___u11.minUseDistSq = source.use.minUseDistSq;
			std::memcpy(constant.wOverlapNode, source.wOverlapNode, sizeof(constant.wOverlapNode));
			constant.totalLinkCount = source.totalLinkCount;
			constant.Links = allocator.allocate_array<target::pathlink_s>(source.totalLinkCount);
			std::memcpy(constant.Links, source.Links, sizeof(pathlink_s) * source.totalLinkCount);
		}

		target::pathnode_tree_t* convert_node_trees(const pathnode_tree_t* trees)
		{
			return reinterpret_cast<target::pathnode_tree_t*>(const_cast<pathnode_tree_t*>(trees)); // same layout in both games
		}

		void convert_path_zones(const PathData* asset, target::PathData* converted, utils::memory::allocator& allocator)
		{
			if (!asset->zoneCount || !asset->pathZones)
			{
				return;
			}

			if (asset->zoneCount > 0xFF)
			{
				ZONETOOL_WARNING("PathData \"%s\": %d path zones do not fit the H1 byte zones, dropping them", asset->name, asset->zoneCount);
				return;
			}

			converted->zoneCount = asset->zoneCount;
			converted->zonesBytes = static_cast<int>(asset->nodeCount);
			converted->pathZones = allocator.allocate_array<unsigned char>(asset->nodeCount);
			for (auto i = 0u; i < asset->nodeCount; i++)
			{
				converted->pathZones[i] = static_cast<unsigned char>(asset->pathZones[i]);
			}
		}

		target::PathData* convert(const PathData* asset, utils::memory::allocator& allocator)
		{
			auto* converted = allocator.allocate<target::PathData>();
			converted->name = asset->name;
			converted->nodeCount = asset->nodeCount;
			converted->nodes = allocator.allocate_array<target::pathnode_t>(asset->nodeCount);
			for (auto i = 0u; i < asset->nodeCount; i++)
			{
				convert_node(asset->nodes[i], converted->nodes[i], allocator);
			}

			converted->parentIndexResolved = asset->parentIndexResolved;
			converted->version = 26;
			converted->visBytes = static_cast<int>(asset->visBytes);
			converted->pathVis = asset->pathVis;
			converted->nodeTreeCount = asset->nodeTreeCount;
			converted->nodeTree = convert_node_trees(asset->nodeTree);
			converted->dynamicNodeGroupCount = asset->dynamicNodeGroupCount;
			converted->dynamicNodeGroups = reinterpret_cast<target::PathDynamicNodeGroup*>(asset->dynamicNodeGroups);
			converted->exposureBytes = asset->exposureBytes;
			converted->pathExposure = asset->pathExposure;
			converted->noPeekVisBytes = asset->noPeekVisBytes;
			converted->pathNoPeekVis = asset->pathNoPeekVis;
			convert_path_zones(asset, converted, allocator);
			converted->dynStatesBytes = asset->dynStatesBytes;
			converted->pathDynStates = asset->pathDynStates;
			return converted;
		}
	}

	void dump(const PathData* asset)
	{
		utils::memory::allocator allocator;
		zonetool::h1::path_data::dump(convert(asset, allocator));
		add_csv_row("aipaths", asset->name);
	}
}
