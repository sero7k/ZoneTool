#pragma once
#include "sight_lines.hpp"

namespace zonetool::iw7::converter::h1::aipaths
{
	struct path_link
	{
		std::uint16_t node;
		bool is_negotiation;
	};

	struct path_node
	{
		zonetool::h1::pathnode_constant_t constant;
		std::vector<path_link> links;
	};

	struct node_zones
	{
		std::vector<std::uint8_t> nodes; // 0xFF without a zone
		std::vector<std::set<std::uint8_t>> neighbors;
	};

	zonetool::h1::PathData* build_path_data(const char* name, const std::vector<path_node>& nodes, const zonetool::h1::clipMap_t& clipmap,
		utils::memory::allocator& allocator, const std::vector<sight_triangle>& blockers = {});
}
