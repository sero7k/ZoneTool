#pragma once

#include "../../include.hpp"

namespace zonetool::t7::converter::h1::atmosphere::sky
{
	struct sky_source
	{
		const GfxSkyBox* box;
		const GfxGlobalLightSettings* sun;
	};

	struct converted_sky
	{
		std::string material;
		std::string image;
		unsigned char sampler_state;
	};

	const std::optional<converted_sky>& get(const map_source& source);
	void clear();
}
