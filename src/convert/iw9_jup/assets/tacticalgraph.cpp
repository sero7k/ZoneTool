#include <std_include.hpp>

#include "../include.hpp"
#include "tacticalgraph.hpp"

namespace zonetool::iw9::converter::jup::tacticalgraph
{
	namespace
	{
		namespace target = zonetool::jup;

		constexpr auto point_exposure_bits = 194u;

		struct height_range
		{
			float min = 0.0f;
			float max = 0.0f;

			void add(const height_range& other)
			{
				this->min = std::min(this->min, other.min);
				this->max = std::max(this->max, other.max);
			}
		};

		height_range convert_node(const TacticalGraph& graph, const tacpoint_search_node_t& source, target::tacpoint_search_node_t& result,
			utils::memory::allocator& allocator)
		{
			height_range range;
			auto index = source.m_PointListRoot;
			for (auto i = 0u; i < graph.m_NumPoints && index >= 0 && static_cast<unsigned int>(index) < graph.m_NumPoints; i++)
			{
				const auto height = graph.m_Points[index].m_Pos[2];
				range.add({height, height});
				index = graph.m_Points[index].m_NextPoint;
			}

			result.m_PointListRoot = source.m_PointListRoot;
			if (source.m_ChildNodes)
			{
				result.m_ChildNodes = allocator.allocate_array<target::tacpoint_search_node_t*>(4);
				for (auto i = 0; i < 4; i++)
				{
					if (source.m_ChildNodes[i])
					{
						result.m_ChildNodes[i] = allocator.allocate<target::tacpoint_search_node_t>();
						range.add(convert_node(graph, *source.m_ChildNodes[i], *result.m_ChildNodes[i], allocator));
					}
				}
			}

			result.m_MidPoint[0] = source.m_MidPoint[0];
			result.m_MidPoint[1] = source.m_MidPoint[1];
			result.m_MidPoint[2] = (range.max + range.min) * 0.5f;
			result.m_HalfSize[0] = source.m_HalfSize[0];
			result.m_HalfSize[1] = source.m_HalfSize[1];
			result.m_HalfSize[2] = (range.max - range.min) * 0.5f;
			return range;
		}

		void convert_graph(const TacticalGraph& source, target::TacticalGraph& result, utils::memory::allocator& allocator)
		{
			static_assert(sizeof(target::tacpoint_t) == sizeof(tacpoint_t));
			static_assert(sizeof(target::TacVisGraphRow) == sizeof(TacVisGraphRow));
			static_assert(sizeof(target::TacVisGraphEntry) == sizeof(TacVisGraphEntry));
			static_assert(sizeof(target::TacVisGraphSet) == sizeof(TacVisGraphSet));
			static_assert(sizeof(target::TacticalGraphUnknown98) == sizeof(TacticalGraphUnknown90));
			static_assert(offsetof(target::TacticalGraph, m_SearchRoot) == offsetof(TacticalGraph, m_SearchRoot));

			std::memcpy(&result, &source, offsetof(TacticalGraph, m_SearchRoot));
			convert_node(source, source.m_SearchRoot, result.m_SearchRoot, allocator);
			result.unknown98 = reinterpret_cast<target::TacticalGraphUnknown98*>(source.unknown90);
			result.unknownA0 = source.unknown98;
			std::memcpy(result.unknownA4, source.unknown9C, sizeof(result.unknownA4));

			if (!source.unknown90 && source.m_NumPoints)
			{
				result.unknownB0Size = (source.m_NumPoints * point_exposure_bits + 7) >> 3;
				result.unknownB8 = allocator.allocate_array<char>(result.unknownB0Size); // TODO: JUP point exposure bits, IW9 has no source
			}
		}
	}

	void dump(TacticalGraphData* asset)
	{
		static_assert(sizeof(target::TacticalGraphData) == sizeof(TacticalGraphData));

		utils::memory::allocator allocator;
		target::TacticalGraphData converted;
		std::memcpy(&converted, asset, sizeof(converted));
		converted.m_TacGraphs = allocator.allocate_array<target::TacticalGraph>(asset->m_NumTacGraphs);
		for (auto i = 0; i < asset->m_NumTacGraphs; i++)
		{
			convert_graph(asset->m_TacGraphs[i], converted.m_TacGraphs[i], allocator);
		}

		target::tactical_graph::dump(&converted);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_TACGRAPH), target::get_asset_name(target::ASSET_TYPE_TACGRAPH, &converted));
	}
}
