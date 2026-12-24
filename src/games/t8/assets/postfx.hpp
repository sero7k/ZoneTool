#pragma once
#include "../t8.hpp"

namespace zonetool::t8
{
	class post_fx_bundle
	{
	public:
		static void read(zone_reader& reader, PostFxBundle* asset);
	};

	class render_override_bundle
	{
	public:
		static void read(zone_reader& reader, RenderOverrideBundle* asset);
	};
}
