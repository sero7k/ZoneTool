#pragma once
#include "fog.hpp"
#include "hdr_cube.hpp"

namespace zonetool::h1::converter::t7::sky
{
	struct picture // light of each direction, in the units of MWR
	{
		std::string name;
		hdr_cube::cube cube;
		std::array<float, 2> parameters; // scale, bias
		std::optional<fog::fog_model> fog;

		hdr_cube::vec3 sample(const hdr_cube::vec3& direction) const;
	};

	std::optional<picture> read(const map_source& map, const std::optional<fog::fog_model>& fog);
	bool build(const map_source& map, const picture& source, zonetool::t7::GfxSkyBox& skybox, zonetool::t7::GfxGlobalLightSettings& sun, utils::memory::allocator& allocator);
}
