#pragma once

#include "../gfxworld.hpp"

namespace zonetool::t7::converter::h1::gfxworld
{
	struct tree_item
	{
		target::Bounds bounds;
		unsigned int index;
		bool model;
	};

	struct world_tree
	{
		std::vector<target::GfxAabbTree> nodes;
		std::vector<unsigned int> surfaces; // order of sortedSurfIndex
	};

	world_tree build_tree(std::vector<tree_item> items, const std::vector<tree_item>& skies, utils::memory::allocator& allocator);
}
