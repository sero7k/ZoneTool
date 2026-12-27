#pragma once

namespace zonetool::t7
{
	namespace converter::iw7
	{
		namespace xanim
		{
			zonetool::iw7::XAnimParts* convert(XAnimParts* asset, utils::memory::allocator& allocator, bool force_loop = false);
			void dump(XAnimParts* asset, bool force_loop = false);
			bool has_root_motion(const XAnimParts* asset);

			struct root_pose
			{
				float origin[3];
				float quat[4];
			};
			root_pose root_at(const XAnimParts* asset, float frame);
		}
	}
}
