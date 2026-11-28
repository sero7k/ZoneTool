#pragma once

namespace zonetool::iw7
{
	namespace converter::h1
	{
		namespace gfximage
		{
			zonetool::h1::GfxImage* convert(zonetool::iw7::GfxImage* asset, utils::memory::allocator& allocator);
			void dump(zonetool::iw7::GfxImage* asset);
			bool is_lightmap_secondary(const zonetool::iw7::GfxImage* asset);
			void dump_lightmap_secondary(const zonetool::iw7::GfxImage* asset);
		}
	}
}