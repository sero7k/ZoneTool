#pragma once

namespace zonetool::t8
{
	bool has_inline_pointers(const zone_reader& reader, const void* data, std::size_t size);
	std::string describe_pointers(const zone_reader& reader, const void* data, std::size_t size);
}
