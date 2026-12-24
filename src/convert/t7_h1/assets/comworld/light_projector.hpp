#pragma once

#include "light_shape.hpp"

namespace zonetool::t7::converter::h1::comworld::light_projector
{
	bool can_project(const GfxWorld* world, const ComPrimaryLight& source);
	float get_mean_brightness(const GfxWorld* world, const ComPrimaryLight& source);
	void project(const GfxWorld* world, const ComPrimaryLight& source, light_shape::converted_light& converted);
	void clear();
}
