#pragma once

#include "light_shape.hpp"

#include <t7_iw7/assets/light_cookies.hpp>

namespace zonetool::t7::converter::h1::comworld::light_projector
{
	struct shaped_light
	{
		target::ComPrimaryLight* light;
		const light_shape::shape_image* image;
	};

	const iw7::light_cookies::slice* get_cookie(const GfxWorld* world, const ComPrimaryLight& source);
	bool can_project(const GfxWorld* world, const ComPrimaryLight& source);
	bool is_still(const GfxWorld* world, const ComPrimaryLight& source); // and grey
	float get_level(const GfxWorld* world, const ComPrimaryLight& source, const std::array<double, 3>& position);
	void project(const GfxWorld* world, const ComPrimaryLight& source, light_shape::converted_light& converted);
	void project_shapes(std::span<const shaped_light> lights);
	void keep_strongest_cones(const std::vector<const ComPrimaryLight*>& sources, std::vector<light_shape::converted_light>& lights, std::vector<light_shape::converted_light>& cones);
	void clear();
}
