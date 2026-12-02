#include <std_include.hpp>
#include "edgelist.hpp"

namespace zonetool::jup
{
	namespace
	{
		template <typename Walk>
		void walk_edge_list(Walk walk, MapEdgeList& asset)
		{
			walk.array(asset.edges, asset.numEdges, 31);
			walk.array(asset.edgeMetadata, asset.numEdges, 3);
			walk.array(asset.edgeOctrees, asset.numEdgeOctrees, 15);
			walk.array(asset.edgeOctreeNodeSets, asset.numEdgeOctreeNodeSet, 127);
			walk.array(asset.edgeIndices, asset.numEdgeIndices, 3);
			walk.array(asset.edgeAdjacencyMetadata, asset.numEdgeAdjacencyMetadata, 3);
			walk.array(asset.edgeAdjacency, asset.numEdgeAdjacency, 3);
		}
	}

	template <typename Walk>
	void map_edge_list::walk(Walk walk, MapEdgeList& asset)
	{
		walk_edge_list(walk, asset);
	}

	template class walked_asset<map_edge_list, MapEdgeList, ASSET_TYPE_EDGE_LIST>;
}
