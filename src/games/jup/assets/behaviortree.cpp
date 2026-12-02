#include <std_include.hpp>
#include "behaviortree.hpp"

namespace zonetool::jup
{
	template <typename Walk>
	void behavior_tree::walk(Walk walk, BehaviorTree& asset)
	{
		walk.script_string(asset.unknown8);

		if (const auto nodes = walk.array(asset.nodes, asset.nodeCount, 7))
		{
			for (auto i = 0u; i < asset.nodeCount; i++)
			{
				walk.string(nodes[i].name);
				if (nodes[i].type == 7 && nodes[i].unknown1A == 2)
				{
					walk.script_string(nodes[i].unknown1C);
				}
			}
		}

		walk.array(asset.funcIDs, asset.funcCount, 3);
		walk_bytes(walk, asset.unknown28, 0x10 * asset.funcCount, 7);

		if (const auto decorators = walk.array(asset.decorators, asset.decoratorCount, 3))
		{
			for (auto i = 0u; i < asset.decoratorCount; i++)
			{
				if (decorators[i].type <= 2 && decorators[i].unknown6 == 2)
				{
					walk.script_string(decorators[i].unknown8);
				}
			}
		}
	}

	namespace
	{
		template <typename Walk>
		void walk_values(Walk& walk, BehaviorSequencerValue*& values, const int count)
		{
			if (const auto entries = walk.array(values, count, 3))
			{
				for (auto i = 0; i < count; i++)
				{
					if (entries[i].type == 1)
					{
						walk.script_string(entries[i].value);
					}
				}
			}
		}

		template <typename Walk>
		void walk_value_list(Walk& walk, BehaviorSequencerValueList& list)
		{
			walk.script_string(list.name);
			walk_values(walk, list.values, list.valueCount);
		}
	}

	template <typename Walk>
	void behavior_sequencer::walk(Walk walk, BehaviorSequencer& asset)
	{
		walk.script_string(asset.unknown8);

		if (const auto entries = walk.array(asset.unknown10, asset.numUnknown10, 3))
		{
			for (auto i = 0; i < asset.numUnknown10; i++)
			{
				walk.script_string(entries[i].unknown0);
				if (entries[i].hasUnknown8 == 1)
				{
					walk.script_string(entries[i].unknown8);
				}
			}
		}

		walk.script_strings(asset.unknown20, asset.numUnknown20);

		if (const auto steps = walk.array(asset.steps, asset.stepCount, 7))
		{
			for (auto i = 0; i < asset.stepCount; i++)
			{
				auto& step = steps[i];
				walk.array(step.unknown8, step.numUnknown8, 3);
				walk.array(step.unknown18, step.numUnknown18, 3);

				if (step.dataType == 1)
				{
					for (auto& list : step.data.params.lists)
					{
						walk_value_list(walk, list);
					}
				}
				else if (step.dataType == 2)
				{
					walk_values(walk, step.data.branch.unknown8, step.data.branch.numUnknown8);
					walk.script_string(step.data.branch.unknown18);
					walk_values(walk, step.data.branch.unknown28, step.data.branch.numUnknown28);
					walk.script_string(step.data.branch.unknown38);
				}

				walk.script_string(step.unknownB8);
				walk.script_string(step.unknownBC);
				walk.script_string(step.unknownC0);
				walk.script_string(step.unknownC4);
			}
		}

		walk.array(asset.unknown40, asset.numUnknown40, 3);

		if (const auto entries = walk.array(asset.unknown50, asset.numUnknown50, 3))
		{
			for (auto i = 0; i < asset.numUnknown50; i++)
			{
				if (entries[i].type == 2)
				{
					walk.script_string(entries[i].unknown0);
					if (entries[i].hasUnknown8 == 1)
					{
						walk.script_string(entries[i].unknown8);
					}
				}
			}
		}

		if (const auto entries = walk.array(asset.unknown60, asset.numUnknown60, 7))
		{
			for (auto i = 0; i < asset.numUnknown60; i++)
			{
				const auto type = entries[i].type;
				if (type < 3 || type == 4)
				{
					walk.script_string(entries[i].list.name);
				}
				else if (type == 9)
				{
					walk_value_list(walk, entries[i].list);
				}
			}
		}

		walk.script_string(asset.unknown68);
		walk.script_string(asset.unknown6C);
		walk.script_string(asset.unknown70);
	}

	template <typename Walk>
	void ai_event_list::walk(Walk walk, AIEventList& asset)
	{
		walk.array(asset.events, asset.eventCount, 7);
	}

	template class walked_asset<ai_event_list, AIEventList, ASSET_TYPE_AI_EVENTLIST>;
	template class walked_asset<behavior_sequencer, BehaviorSequencer, ASSET_TYPE_BEHAVIORSEQUENCER>;
	template class walked_asset<behavior_tree, BehaviorTree, ASSET_TYPE_BEHAVIOR_TREE>;
}
