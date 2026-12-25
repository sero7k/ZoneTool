#pragma once

namespace zonetool::t7
{
	namespace converter::iw7
	{
		namespace comworld
		{
			struct drawn_light
			{
				const GfxConfig_Light* config = nullptr;
				float brightness = 0.0f;
			};

			zonetool::iw7::ComPrimaryLight convert_sun(const GfxWorld* world);
			zonetool::iw7::ComWorld* convert(ComWorld* asset, const GfxWorld* world, utils::memory::allocator& allocator);
			void dump(ComWorld* asset, const GfxWorld* world);
			void export_flicker(const GfxWorld* world);

			const zonetool::iw7::ComWorld* converted();
			const ComWorld* source();
			const std::vector<drawn_light>& drawn_lights();
			unsigned int remap_light(unsigned int t7_index);
		}
	}
}
