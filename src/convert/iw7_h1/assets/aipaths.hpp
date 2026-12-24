#pragma once

namespace zonetool::iw7::converter::h1::aipaths
{
	struct node_order
	{
		std::vector<std::uint32_t> sources;
		std::vector<std::uint16_t> converted;
	};

	struct tree_context
	{
		const node_order& order;
		std::unordered_map<const pathnode_tree_t*, zonetool::h1::pathnode_tree_t*> trees;
		utils::memory::allocator& allocator;
	};

	void dump(PathData* asset);
	void dump_navmesh(NavMeshData* asset);
	std::vector<std::array<float, 3>> finish(const zonetool::h1::clipMap_t* clipmap); // origins of new nodes
}
