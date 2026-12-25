#pragma once

#include "../../include.hpp"

#include <t7_iw7/assets/light_fit.hpp>

namespace zonetool::t7::converter::h1::comworld::light_shape
{
	struct sample
	{
		double weight;
		double target;
		double distance_sq;
		double depth;
		double cone_cos;
		double facing; // 0 in the shadow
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
		double offset; // from the source light
		std::array<double, 3> direction;
	};

	struct projection // of a spot light
	{
		std::array<double, 3> forward;
		std::array<double, 3> axis[2];
		double slope[2]; // tangent at the edge of the image, seen from the H1 light
	};

	struct converted_light
	{
		target::ComPrimaryLight light;
		projection cone;
	};

	double get_level(const target::ComPrimaryLight& light, const std::array<double, 3>& position, const std::array<double, 3>& normal); // times its color
	converted_light convert(const GfxConfig_Light& source, const iw7::light_fit::fitter& fitter, const iw7::light_cookies::slice* cookie);
}
