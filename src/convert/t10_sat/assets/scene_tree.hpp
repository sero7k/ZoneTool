#pragma once

#include "../include.hpp"

namespace zonetool::t10::converter::sat::scene_tree
{
	struct item
	{
		unsigned int id;
		ExtentBounds bounds;
	};

	struct tree
	{
		ExtentBounds bounds;
		std::string data;
	};

	struct scene
	{
		std::map<unsigned int, std::vector<tree>> zones;
		std::vector<unsigned int> items;
		std::vector<unsigned int> tree_ids;
		std::string data;
	};

	void convert(const GfxWorldData* world, target::GfxWorldUnknown6498& result, utils::memory::allocator& allocator);
	target::GfxTransientUnknown188* convert_zone(const GfxWorldData* world, unsigned int zone_offset, utils::memory::allocator& allocator);
}
