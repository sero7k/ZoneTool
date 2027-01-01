#pragma once
#include "../../include.hpp"

namespace zonetool::h1::converter::t7::comworld::light_shape
{
	constexpr auto bo3_light_scale = 6.572e-4f; // MWR light = BO3 light * scale

	struct shape // what BO3 draws (0x141C4FB90)
	{
		float near_distance;
		float near_ramp;
		float far_distance;
		float far_ramp;
		float tangent; // of the cone
		float inner_scale;
		float strength;
	};

	float get_full_distance(const ComPrimaryLight& light); // the light grows no more inside it
	shape fit(const ComPrimaryLight& light);
}
