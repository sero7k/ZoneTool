#include <std_include.hpp>
#include "glassworld.hpp"

namespace zonetool::t10::converter::sat::glassworld
{
	void dump(GlassWorld* asset)
	{
		target::GlassWorld result{};
		copy_field(result.name, asset->name);
		result.g_glassData = same_layout<target::G_GlassData>(asset->g_glassData);
		dump_target<target::glass_world>(target::ASSET_TYPE_GLASSWORLD, &result);
	}
}
