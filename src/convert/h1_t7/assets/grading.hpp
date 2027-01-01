#pragma once
#include "../include.hpp"

namespace zonetool::h1::converter::t7::grading
{
	struct meter_law // stops of the exposure = (1 - slope) x stops of the light in the picture over 0.18 + offset
	{
		float slope;
		float offset;
	};

	std::optional<meter_law> read_meter_law(const std::string& map_name);
	void dump(const map_source& map);
}
