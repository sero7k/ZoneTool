#pragma once

#include "../include.hpp"

namespace zonetool::t10::converter::sat::streaminginfo
{
	std::optional<Bounds> find_region_bounds(unsigned int file_index);

	void dump(StreamingInfo* asset);
}
