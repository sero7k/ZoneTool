#pragma once
#include "../iw9.hpp"

namespace zonetool::iw9
{
	class tactical_graph : public walked_asset<tactical_graph, TacticalGraphData, ASSET_TYPE_TACGRAPH>
	{
	public:
		static constexpr auto folder = "tacticalgraph";
		static constexpr auto extension = ".tacticalgraphb";

		template <typename Walk>
		static void walk(Walk walk, TacticalGraphData& asset);
	};

	class ai_region_graphs : public walked_asset<ai_region_graphs, AIRegionGraphs, ASSET_TYPE_AIREGIONGRAPHS>
	{
	public:
		static constexpr auto folder = "airegiongraphs";
		static constexpr auto extension = ".airegiongraphsb";

		template <typename Walk>
		static void walk(Walk walk, AIRegionGraphs& asset);
	};

	extern template class walked_asset<tactical_graph, TacticalGraphData, ASSET_TYPE_TACGRAPH>;
	extern template class walked_asset<ai_region_graphs, AIRegionGraphs, ASSET_TYPE_AIREGIONGRAPHS>;
}
