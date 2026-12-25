#include <std_include.hpp>
#include "behaviortree.hpp"

namespace zonetool::t10
{
	template <typename Walk>
	void behavior_tree::walk(Walk walk, BehaviorTree& asset) // sub_2860EF0
	{
		if (const auto nodes = walk.array(asset.nodes, asset.nodeCount, 7))
		{
			for (auto i = 0u; i < asset.nodeCount; i++)
			{
				walk.keyed_string(nodes[i].name);
				if (nodes[i].type == 7 && nodes[i].unknown1E == 2)
				{
					walk.script_string(nodes[i].unknown10);
				}
			}
		}

		walk.array(asset.funcIDs, asset.funcCount, 3);
		walk_bytes(walk, asset.unknown18, 0x10 * asset.funcCount, 7);

		if (const auto decorators = walk.array(asset.decorators, asset.decoratorCount, 3))
		{
			for (auto i = 0u; i < asset.decoratorCount; i++)
			{
				auto& decorator = decorators[i]; // sub_2861330
				if (decorator.type <= 2 && decorator.u.string.type == 2)
				{
					walk.script_string(decorator.u.string.value);
				}
				else if (decorator.type == 8 && decorator.u.compare.type == 2)
				{
					walk.script_string(decorator.u.compare.value);
				}
			}
		}
	}

	namespace
	{
		template <typename Walk>
		void walk_values(Walk& walk, BehaviorSequencerValue*& field, const unsigned int count)
		{
			if (const auto values = walk.array(field, count, 7))
			{
				for (auto i = 0u; i < count; i++)
				{
					if (values[i].type == 1)
					{
						walk.script_string(values[i].value);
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

		template <typename Walk>
		void walk_param(Walk& walk, BehaviorSequencerParam& param)
		{
			walk.script_string(param.name);
			walk_values(walk, param.values, param.valueCount);
		}

		template <typename Walk>
		void walk_param_list(Walk& walk, BehaviorSequencerParamList& list)
		{
			for (auto& param : list.params)
			{
				walk_param(walk, param);
			}
		}

		template <typename Walk>
		void walk_step(Walk& walk, BehaviorSequencerStep& step)
		{
			walk.array(step.unknown0, step.numUnknown0, 3);
			walk.array(step.unknown8, step.numUnknown8, 3);

			if (step.dataType == 1)
			{
				for (auto& list : step.data.params.lists)
				{
					walk_value_list(walk, list);
				}
			}
			else if (step.dataType == 2)
			{
				for (auto& branch : step.data.branches)
				{
					walk_values(walk, branch.values, branch.valueCount);
					walk.script_string(branch.unknown10);
				}
			}
			else if (step.dataType == 3)
			{
				walk_param_list(walk, step.data.paramList);
			}
			else if (step.dataType == 5)
			{
				walk.script_string(step.data.strings[1]);
			}

			walk.script_string(step.unknown4C0);
			walk.script_string(step.unknown4C4);
			walk.script_string(step.unknown528);
			walk.script_string(step.unknown52C);

			for (auto& list : step.unknown1A0)
			{
				walk_param_list(walk, list);
			}
		}
	}

	template <typename Walk>
	void behavior_sequencer::walk(Walk walk, BehaviorSequencer& asset) // sub_28601F0
	{
		walk.script_string(asset.unknown8);

		if (const auto entries = walk.array(asset.unknown10, asset.numUnknown10, 7))
		{
			for (auto i = 0u; i < asset.numUnknown10; i++)
			{
				walk.script_string(entries[i].unknown0);
				if (entries[i].type == 1)
				{
					walk.script_string(entries[i].unknown10);
				}
			}
		}

		if (const auto entries = walk.array(asset.unknown18, asset.numUnknown18, 3))
		{
			for (auto i = 0u; i < asset.numUnknown18; i++)
			{
				walk.script_string(entries[i].unknown0);
			}
		}

		if (const auto steps = walk.array(asset.steps, asset.stepCount, 7))
		{
			for (auto i = 0u; i < asset.stepCount; i++)
			{
				walk_step(walk, steps[i]);
			}
		}

		walk.array(asset.unknown28, asset.numUnknown28, 3);

		if (const auto entries = walk.array(asset.unknown30, asset.numUnknown30, 7))
		{
			for (auto i = 0u; i < asset.numUnknown30; i++)
			{
				if (entries[i].type == 2)
				{
					walk.script_string(entries[i].unknown0);
					if (entries[i].valueType == 1)
					{
						walk.script_string(entries[i].value);
					}
				}
			}
		}

		if (const auto entries = walk.array(asset.unknown38, asset.numUnknown38, 7))
		{
			for (auto i = 0u; i < asset.numUnknown38; i++)
			{
				auto& data = entries[i].data;
				switch (entries[i].type)
				{
				case 0:
				case 1:
					walk_param(walk, data.param);
					break;
				case 2:
				case 4:
					walk.script_string(data.string);
					break;
				case 9:
					walk_value_list(walk, data.list);
					break;
				case 10:
					walk_values(walk, data.list.values, data.list.valueCount);
					break;
				}
			}
		}

		if (const auto entries = walk.array(asset.unknown40, asset.numUnknown40, 3))
		{
			for (auto i = 0u; i < asset.numUnknown40; i++)
			{
				walk.script_string(entries[i].unknown0);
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
