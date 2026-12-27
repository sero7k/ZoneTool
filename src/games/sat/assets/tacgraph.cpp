#include <std_include.hpp>
#include "tacgraph.hpp"

namespace zonetool::sat
{
	namespace
	{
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
				if (const auto chunks = walk.array(rows[i].chunks, rows[i].chunkCount, 7))
				{
					for (auto j = 0; j < rows[i].chunkCount; j++)
					{
						walk.array(chunks[j].m_Vis, ((chunks[j].m_End - chunks[j].m_Start) >> 3) + 1, 0);
					}
				}
			}
		}

		template <typename Walk>
		void walk_graph(Walk& walk, TacticalGraph& graph)
		{
			walk.array(graph.m_Points, graph.m_NumPoints, 3);
			if (const auto vis = walk.shared_array(graph.m_VisGraph, 1, 7))
			{
				walk_vis_rows(walk, vis->rows, vis->rowCount);
				if (const auto sets = walk.array(vis->sets, vis->setCount, 7))
				{
					for (auto i = 0u; i < vis->setCount; i++)
					{
						walk_vis_rows(walk, sets[i].rows, sets[i].rowCount);
					}
				}
			}

			if (const auto vis = walk.shared_array(graph.m_VisGraphCompressed, 1, 7))
			{
				walk.array(vis->unknown8, vis->rowCount, 3);
				walk.array(vis->unknown18, vis->unknown18Size, 0);
				walk.array(vis->unknown20, (vis->rowCount + 7) >> 3, 0);
				walk.array(vis->unknown28, vis->rowCount, 3);
				walk.array(vis->unknown38, vis->unknown38Count, 3);
				walk.array(vis->unknown40, vis->rowCount, 3);
			}

			walk.array(graph.m_SearchNodes, graph.m_NumSearchNodes, 3);
			walk.script_string(graph.name);
			walk.array(graph.unknown40, graph.unknown40Size, 0);
			if (const auto lists = walk.array(graph.m_ExposureLists, graph.m_NumExposureLists, 7))
			{
				for (auto i = 0u; i < graph.m_NumExposureLists; i++)
				{
					if (const auto chunks = walk.array(lists[i].chunks, lists[i].chunkCount, 7))
					{
						for (auto j = 0u; j < lists[i].chunkCount; j++)
						{
							walk.array(chunks[j].data, chunks[j].end - chunks[j].start + 1, 0);
						}
					}
				}
			}

			walk.array(graph.unknown68, graph.unknown68Count, 3);
			walk.array(graph.unknown70, graph.unknown64 * graph.m_NumPoints, 1);
			walk.array(graph.unknown78, graph.unknown3A * graph.unknown64 * graph.m_NumPoints, 1);
			walk.array(graph.unknown80, graph.unknown64 * graph.m_NumPoints, 1);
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
	}

	template class walked_asset<tactical_graph, TacticalGraphData, ASSET_TYPE_TACGRAPH>;
}
