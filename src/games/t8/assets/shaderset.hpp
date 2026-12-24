#pragma once
#include "../t8.hpp"

namespace zonetool::t8
{
	class compute_shader_set
	{
	public:
		static void read(zone_reader& reader, ComputeShaderSet* asset);
	};
}
