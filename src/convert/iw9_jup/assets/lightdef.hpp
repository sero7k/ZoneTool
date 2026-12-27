#pragma once

namespace zonetool::iw9::converter::jup::lightdef
{
	struct ies_profile_range
	{
		float min_angle;
		float max_angle;
		unsigned int width;
	};

	void dump(GfxLightDef* asset);
}
