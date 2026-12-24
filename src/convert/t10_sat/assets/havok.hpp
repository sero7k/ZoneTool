#pragma once

#include "../include.hpp"

namespace zonetool::t10::converter::sat::havok
{
	struct converted_tagfile
	{
		char* data;
		std::size_t size;
	};

	converted_tagfile convert_tagfile(const char* data, std::size_t size, utils::memory::allocator& allocator);
}
