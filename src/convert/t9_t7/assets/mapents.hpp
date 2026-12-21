#pragma once

namespace zonetool::t9::converter::t7::clipmap
{
	class ground_query;
}

namespace zonetool::t9::converter::t7::mapents
{
	struct minimap_frame
	{
		float mins[2];
		float maxs[2];
		float north_yaw;
	};

	std::optional<minimap_frame> find_minimap_frame(const EntityList* entities);
	void dump(const EntityList* entities, const TriggerList* triggers, const clipmap::ground_query* ground, const std::string& map_name);
}
