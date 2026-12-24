#pragma once

#include <array>
#include <cfloat>

namespace zonetool::t7
{
	namespace converter::iw7
	{
		namespace gfxworld
		{
			struct play_area
			{
				std::array<float, 2> mins = { FLT_MAX, FLT_MAX };
				std::array<float, 2> maxs = { -FLT_MAX, -FLT_MAX };

				bool touches(const play_area& other) const
				{
					return this->mins[0] <= other.maxs[0] && this->maxs[0] >= other.mins[0]
						&& this->mins[1] <= other.maxs[1] && this->maxs[1] >= other.mins[1];
				}
			};

			zonetool::iw7::GfxWorld* convert(GfxWorld* asset, utils::memory::allocator& allocator);
			void split_large_surfaces(GfxWorld* asset, utils::memory::allocator& allocator);
			void dump(GfxWorld* asset);

			void set_umbra_smallest_hole(float units);
			void set_play_areas(std::vector<play_area> areas);
		}
	}
}
