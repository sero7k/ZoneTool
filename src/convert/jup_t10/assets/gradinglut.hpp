#pragma once

namespace zonetool::jup::converter::t10::grading_lut
{
	using color = std::array<double, 3>;
	using matrix = std::array<color, 3>;

	std::vector<std::uint32_t> convert(const char* clut);
	std::vector<std::uint32_t> identity();
}
