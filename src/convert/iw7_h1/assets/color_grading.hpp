#pragma once

#include "vision.hpp"

namespace zonetool::iw7::converter::h1::color_grading
{
	using vision::vec3;

	struct color_table
	{
		std::size_t size;
		std::vector<vec3> texels;

		vec3 sample(const vec3& color) const;
	};

	void dump(const std::string& name, const vision::grading_set& grading);
}
