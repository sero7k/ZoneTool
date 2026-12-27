#pragma once
#include "../include.hpp"

namespace zonetool::t10::converter::sat::vfx
{
	using converted_arrays = std::map<std::tuple<const void*, std::size_t, std::size_t>, void*>;

	void dump(ParticleSystemDef* asset);
}
