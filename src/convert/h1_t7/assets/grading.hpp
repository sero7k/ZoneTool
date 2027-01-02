#pragma once
#include "../include.hpp"

namespace zonetool::h1::converter::t7::grading
{
	struct meter_law // stops of the exposure = (1 - slope) x stops of the light in the picture over 0.18 + offset
	{
		float slope;
		float offset;
		float middle; // BO3 stays one stop around it
	};

	std::optional<meter_law> read_meter_law(const std::string& map_name);
	void set_veil(const std::string& map_name, zonetool::t7::GfxVBLOOMGPU& bloom); // the wide glow over the whole picture
	void dump(const map_source& map);
}
