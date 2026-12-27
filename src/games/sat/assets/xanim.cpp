#include <std_include.hpp>
#include "xanim.hpp"

namespace zonetool::sat
{
	template <typename Walk>
	void xanim_parts::walk(Walk walk, XAnimParts& asset)
	{
		walk_shared_script_strings(walk, asset.names, asset.nameCount);
		if (const auto notify = walk.array(asset.notify, asset.notifyCount, 7))
		{
			for (auto i = 0u; i < asset.notifyCount; i++)
			{
				walk_xanim_notify(walk, notify[i]);
			}
		}

		if (const auto streams = walk.array(asset.streams, asset.streamCount, 7))
		{
			for (auto i = 0u; i < asset.streamCount; i++)
			{
				add_stream_entry(walk, streams[i].size, streams[i].flags);
				walk.shared_array(streams[i].data, (streams[i].flags & SHADER_LOAD_DEF_RESIDENT) ? streams[i].size : 0, 127);
			}
		}

		walk.asset(ASSET_TYPE_XANIMPAYLOAD, asset.payload);
		walk_xanim_unknown78(walk, asset.unknown78);
	}

	template class walked_asset<xanim_parts, XAnimParts, ASSET_TYPE_XANIMPARTS>;
}
