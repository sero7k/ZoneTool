#pragma once

namespace zonetool::t9::converter::t7::mapents
{
	struct minimap_frame
	{
		float mins[2];
		float maxs[2];
		float north_yaw;
	};

	std::optional<minimap_frame> find_minimap_frame(const EntityList* entities);
	void dump(const EntityList* entities, const TriggerList* triggers, const std::string& map_name);
}
