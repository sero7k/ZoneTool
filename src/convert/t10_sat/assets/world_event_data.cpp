#include <std_include.hpp>
#include "world_event_data.hpp"

namespace zonetool::t10::converter::sat::world_event_data
{
	void dump(WorldEventData* asset)
	{
		target::WorldEventData result{};
		copy_field(result.name, asset->name);
		result.entities = asset->entities;
		result.events = same_layout<target::WorldEventEvent>(asset->events);
		result.eventCount = asset->eventCount;
		result.entityCount = asset->entityCount;
		dump_target<target::world_event_data>(target::ASSET_TYPE_WORLD_EVENT_DATA, &result);
	}
}
