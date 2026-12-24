#pragma once

#include "../../include.hpp"

namespace zonetool::t7::converter::h1::comworld::light_shape
{
	struct sample
	{
		double weight;
		double target;
		double distance_sq;
		double depth;
		double cone_cos;
	};

	struct shape
	{
		double radius;
		double fade_begin;
		double fade_end;
		double cos_outer;
		double cos_inner;
		int exponent;
		double power;
	};

	struct projection // of a spot light
	{
		std::array<double, 3> forward;
		std::array<double, 3> axis[2];
		double slope[2]; // tangent at the edge of the image
		double inner[2];
		double outer[2];
	};

	struct converted_light
	{
		target::ComPrimaryLight light;
		projection cone;
	};

	converted_light convert(const GfxConfig_Light& source, float brightness_scale);
}
