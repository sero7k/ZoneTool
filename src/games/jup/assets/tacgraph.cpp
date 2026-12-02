#include <std_include.hpp>
#include "tacgraph.hpp"

namespace zonetool::jup
{
	namespace
	{
		template <typename Walk>
		void walk_search_node(Walk& walk, tacpoint_search_node_t& node)
		{
			if (const auto children = walk.array(node.m_ChildNodes, 4, 7))
			{
				for (auto i = 0; i < 4; i++)
				{
					if (const auto child = walk.array(children[i], 1, 7))
					{
						walk_search_node(walk, *child);
					}
				}
			}
		}

		template <typename Walk>
		void walk_vis_rows(Walk& walk, TacVisGraphRow*& field, const unsigned int count)
		{
			const auto rows = walk.array(field, count, 7);
			if (!rows)
			{
				return;
			}

			for (auto i = 0u; i < count; i++)
			{
				if (const auto entries = walk.array(rows[i].entries, rows[i].entryCount, 7))
				{
					for (auto j = 0; j < rows[i].entryCount; j++)
					{
						walk.array(entries[j].m_Vis, ((entries[j].m_End - entries[j].m_Start) >> 3) + 1, 0);
					}
				}
			}
		}

		template <typename Walk>
		void walk_graph(Walk& walk, TacticalGraph& graph)
		{
			walk.array(graph.m_Points, graph.m_NumPoints, 3);
			walk_vis_rows(walk, graph.m_VisGraph, graph.unknownCount);
			if (const auto sets = walk.array(graph.visGraphSets, graph.visGraphSetCount, 7))
			{
				for (auto i = 0u; i < graph.visGraphSetCount; i++)
				{
					walk_vis_rows(walk, sets[i].rows, sets[i].rowCount);
				}
			}

			walk.array(graph.unknown30, graph.unknownCount, 3);
			walk.array(graph.unknown40, graph.unknown40Size, 0);
			walk.array(graph.unknown48, (graph.unknownCount + 7) >> 3, 0);
			walk.array(graph.unknown50, graph.unknownCount, 3);
			walk.array(graph.unknown60, graph.unknown60Count, 3);
			walk.array(graph.unknown68, graph.unknownCount, 3);
			walk_search_node(walk, graph.m_SearchRoot);
			if (const auto unknown = walk.array(graph.unknown98, 1, 7))
			{
				walk.array(unknown->values, unknown->valueCount, 3);
			}
			walk.script_string(graph.unknownA0);
			walk.array(graph.unknownB8, graph.unknownB0Size, 0);
			if (const auto lists = walk.array(graph.unknownC8, graph.unknownC0Count, 7))
			{
				for (auto i = 0u; i < graph.unknownC0Count; i++)
				{
					if (const auto entries = walk.array(lists[i].entries, lists[i].entryCount, 7))
					{
						for (auto j = 0u; j < lists[i].entryCount; j++)
						{
							walk.array(entries[j].data, (entries[j].end - entries[j].start + 1) * 0x18, 0);
						}
					}
				}
			}
		}

		template <typename Walk>
		void walk_region(Walk& walk, AIRegion*& field)
		{
			const auto region = walk.array(field, 1, 7);
			if (!region)
			{
				return;
			}

			walk.script_string(region->name);
			if (const auto links = walk.array(region->links, region->linkCount, 7))
			{
				for (auto i = 0; i < region->linkCount; i++)
				{
					walk.array(links[i].entries, links[i].entryCount, 3);
				}
			}
		}

		template <typename Walk>
		void walk_region_graph(Walk& walk, AIRegionGraph& graph)
		{
			walk.script_string(graph.name);
			if (const auto nodes = walk.array(graph.nodes, graph.nodeCount, 7))
			{
				for (auto i = 0; i < graph.nodeCount; i++)
				{
					walk_region(walk, nodes[i].region);
					walk.array(nodes[i].entries, nodes[i].entryCount, 3);
				}
			}
		}
	}

	template <typename Walk>
	void tactical_graph::walk(Walk walk, TacticalGraphData& asset)
	{
		if (const auto graphs = walk.array(asset.m_TacGraphs, asset.m_NumTacGraphs, 7))
		{
			for (auto i = 0; i < asset.m_NumTacGraphs; i++)
			{
				walk_graph(walk, graphs[i]);
			}
		}

		walk.array(asset.unknown18, asset.unknown18Count, 1);
		walk.script_strings(asset.unknown28, asset.unknown28Count);
	}

	template <typename Walk>
	void ai_region_graphs::walk(Walk walk, AIRegionGraphs& asset)
	{
		if (const auto regions = walk.array(asset.regions, asset.regionCount, 7))
		{
			for (auto i = 0; i < asset.regionCount; i++)
			{
				walk_region(walk, regions[i]);
			}
		}

		if (const auto graphs = walk.array(asset.graphs, asset.graphCount, 7))
		{
			for (auto i = 0; i < asset.graphCount; i++)
			{
				walk_region_graph(walk, graphs[i]);
			}
		}
	}

	template class walked_asset<tactical_graph, TacticalGraphData, ASSET_TYPE_TACGRAPH>;
	template class walked_asset<ai_region_graphs, AIRegionGraphs, ASSET_TYPE_AIREGIONGRAPHS>;
}
