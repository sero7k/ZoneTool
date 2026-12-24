#pragma once

namespace zonetool::h1
{
	namespace converter::iw7
	{
		namespace com_world
		{
			struct light_info
			{
				zonetool::iw7::GfxLightType type;
				float origin[3];
				float dir[3];
				float bulb_length[3];
				float radius;
				float cos_half_fov_outer;
				bool can_use_shadow_map;
				bool needs_dynamic_shadows;
			};

			zonetool::iw7::ComWorld* convert(zonetool::h1::ComWorld* asset, utils::memory::allocator& allocator);
			void dump(zonetool::h1::ComWorld* asset);
			const std::vector<light_info>& last_primary_lights();
		}
	}
}
