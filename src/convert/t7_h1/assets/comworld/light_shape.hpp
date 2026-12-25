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

	struct shape_image // what the H1 formula needs to give BO3's light, up is the first row
	{
		std::vector<float> levels;
		std::array<double, 3> origin;
		std::array<double, 3> forward;
		std::array<double, 3> right;
		std::array<double, 3> up;
		double tangent; // at the edge
		const iw7::light_cookies::slice* cookie{}; // the levels hold it
	};

	struct converted_light
	{
		target::ComPrimaryLight light;
		projection cone;
		std::optional<shape_image> image;
		double error{}; // on the surfaces
		bool has_edges{}; // the image of its shape would, it keeps the round cone
	};

	constexpr auto shape_image_size = 128u;

	double get_level(const shape_image& image, double x, double y); // -1 to 1, up is 1
	double get_level(const shape_image& image, const std::array<double, 3>& position);
	double get_level(const target::ComPrimaryLight& light, const std::array<double, 3>& position, const std::array<double, 3>& normal); // times its color
	converted_light convert(const GfxConfig_Light& source, const iw7::light_fit::fitter& fitter, const iw7::light_cookies::slice* cookie, bool is_projected);
}
