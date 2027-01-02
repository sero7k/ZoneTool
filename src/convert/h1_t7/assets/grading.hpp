#pragma once
#include "../include.hpp"

namespace zonetool::h1::converter::t7::grading
{
	struct meter_law // MWR's table: brightness of the picture over its light
	{
		static constexpr auto to_ev = 0.9f; // with to_level: 18 views each of mp_shipment and mp_crash, 0.15 stops off in the mean

		std::array<float, 3> evs; // dark, mid, light
		std::array<float, 3> levels;

		float get_exposure(float light) const; // both in stops over 0.18
		float get_usual_light() const;
	};

	std::optional<meter_law> read_meter_law(const std::string& map_name);
	void set_veil(const std::string& map_name, zonetool::t7::GfxVBLOOMGPU& bloom); // the wide glow over the whole picture
	void dump(const map_source& map);
}
