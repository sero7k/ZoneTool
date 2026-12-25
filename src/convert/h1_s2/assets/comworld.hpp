#pragma once

namespace zonetool::h1::converter::s2::comworld
{
	void dump(ComWorld* asset);
	const ComWorld* source_world();
	float light_intensity(const ComPrimaryLight& light);
	unsigned char find_first_equal_sun(unsigned char sun_index);
	std::vector<std::uint16_t> env_light_indices(const ComWorld& com_world, const ComPrimaryLightEnv& env);
	void finish();
	void clear();
}
