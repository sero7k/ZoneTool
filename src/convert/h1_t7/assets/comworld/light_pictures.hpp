#pragma once
#include "../../include.hpp"

namespace zonetool::h1::converter::t7::comworld::light_pictures
{
	struct picture
	{
		int index; // 1 is the first layer
		float peak; // MWR pictures can be brighter than 1
	};

	std::optional<picture> add(const ComPrimaryLight& light);
	zonetool::t7::GfxImage* dump(utils::memory::allocator& allocator);
}
