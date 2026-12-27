#pragma once

namespace zonetool::t7
{
	namespace converter::iw7
	{
		namespace clipmap
		{
			std::unordered_set<const XModel*> collision_models(const clipMap_t* asset, const std::unordered_set<const XModel*>& split_models);
			void dump(clipMap_t* asset, const std::unordered_set<const XModel*>& split_models,
				const std::unordered_set<const XModel*>& collision_only);
		}
	}
}
