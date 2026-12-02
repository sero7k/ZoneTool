#include <std_include.hpp>

#include "../include.hpp"
#include "edgelist.hpp"

namespace zonetool::iw8::converter::iw9::edgelist
{
	namespace
	{
		template <typename T, typename S>
		T* same_layout(S* data)
		{
			static_assert(sizeof(T) == sizeof(S));
			return reinterpret_cast<T*>(data);
		}
	}

	zonetool::iw9::MapEdgeList* convert(MapEdgeList* asset, utils::memory::allocator& allocator)
	{
		const auto converted = allocator.allocate<zonetool::iw9::MapEdgeList>();
		converted->name = zonetool::iw9::xhash_named(asset->name);
		std::memcpy(converted->mins, asset->mins, sizeof(vec3_t));
		std::memcpy(converted->maxs, asset->maxs, sizeof(vec3_t));
		converted->transientIndex = asset->transientIndex;
		converted->dynamicQueryTypes = asset->dynamicQueryTypes;
		converted->staticQueryTypes = asset->staticQueryTypes;
		converted->numDynamicEdges = asset->numDynamicEdges;
		converted->numStaticEdges = asset->numStaticEdges;
		converted->valid = asset->valid;
		converted->numEdges = asset->numEdges;
		converted->edges = reinterpret_cast<zonetool::iw9::float4(*)[2]>(asset->edges);
		converted->edgeMetadata = same_layout<zonetool::iw9::FlaggedEdgeMetadata>(asset->edgeMetadata);
		converted->numEdgeOctrees = asset->numEdgeOctrees;
		converted->edgeOctrees = same_layout<zonetool::iw9::PMROctreeMetadata>(asset->edgeOctrees);
		converted->numEdgeOctreeNodeSet = asset->numEdgeOctreeNodeSet;
		converted->edgeOctreeNodeSets = same_layout<zonetool::iw9::PMROctreeNodeSet>(asset->edgeOctreeNodeSets);
		converted->numEdgeIndices = asset->numEdgeIndices;
		converted->edgeIndices = asset->edgeIndices;
		converted->numEdgeAdjacencyMetadata = asset->numEdgeAdjacencyMetadata;
		converted->edgeAdjacencyMetadata = same_layout<zonetool::iw9::EdgeAdjacencyMetadata>(asset->edgeAdjacencyMetadata);
		converted->numEdgeAdjacency = asset->numEdgeAdjacency;
		converted->edgeAdjacency = same_layout<zonetool::iw9::EdgeAdjacency>(asset->edgeAdjacency);
		return converted;
	}

	void dump(MapEdgeList* asset)
	{
		utils::memory::allocator allocator;
		const auto converted = convert(asset, allocator);
		zonetool::iw9::map_edge_list::dump(converted);
		add_csv_row("edgelist", asset->name);
	}
}
