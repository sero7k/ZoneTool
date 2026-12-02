#include <std_include.hpp>

#include "../include.hpp"
#include "rumble.hpp"

namespace zonetool::iw8::converter::iw9::rumble
{
	namespace
	{
		zonetool::iw9::RumbleGraph* convert_graph_reference(const RumbleGraph* graph, utils::memory::allocator& allocator)
		{
			if (!graph)
			{
				return nullptr;
			}

			const auto converted = allocator.allocate<zonetool::iw9::RumbleGraph>();
			converted->name = zonetool::iw9::xhash_named(graph->name);
			return converted;
		}
	}

	zonetool::iw9::RumbleGraph* convert(RumbleGraph* asset, utils::memory::allocator& allocator)
	{
		const auto converted = allocator.allocate<zonetool::iw9::RumbleGraph>();
		converted->name = zonetool::iw9::xhash_named(asset->name);
		std::memcpy(converted->knots, asset->knots, sizeof(converted->knots));
		converted->knotCount = asset->knotCount;
		return converted;
	}

	zonetool::iw9::RumbleInfo* convert(RumbleInfo* asset, utils::memory::allocator& allocator)
	{
		const auto converted = allocator.allocate<zonetool::iw9::RumbleInfo>();
		converted->name = zonetool::iw9::xhash_named(asset->name);
		converted->duration = asset->duration;
		converted->range = asset->range;
		converted->highRumbleGraph = convert_graph_reference(asset->highRumbleGraph, allocator);
		converted->lowRumbleGraph = convert_graph_reference(asset->lowRumbleGraph, allocator);
		converted->leftTriggerRumbleGraph = convert_graph_reference(asset->leftTriggerRumbleGraph, allocator);
		converted->rightTriggerRumbleGraph = convert_graph_reference(asset->rightTriggerRumbleGraph, allocator);
		converted->swapTriggerRumblesOnLefty = asset->swapTriggerRumblesOnLefty;
		converted->panTriggerRumbles = asset->panTriggerRumbles;
		converted->fadeWithDistance = asset->fadeWithDistance;
		converted->broadcast = asset->broadcast;
		return converted;
	}

	void dump(RumbleGraph* asset)
	{
		utils::memory::allocator allocator;
		zonetool::iw9::rumble_graph::dump(convert(asset, allocator));
		add_csv_row("rumblegraph", asset->name);
	}

	void dump(RumbleInfo* asset)
	{
		utils::memory::allocator allocator;
		zonetool::iw9::rumble::dump(convert(asset, allocator));
		add_csv_row("rumble", asset->name);
	}
}
