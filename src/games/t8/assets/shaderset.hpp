#pragma once
#include "../t8.hpp"

namespace zonetool::t8
{
	class compute_shader_set
	{
	public:
		static void read(zone_reader& reader, ComputeShaderSet* asset);
	};

	class hw_platform
	{
	public:
		static void read(zone_reader& reader, HwPlatform* asset);
	};

	class render_targets
	{
	public:
		static void read(zone_reader& reader, RenderTargets* asset);
	};
}
