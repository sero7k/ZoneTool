#include <std_include.hpp>
#include "animclass.hpp"

namespace zonetool::jup
{
	namespace
	{
		template <typename Walk>
		void walk_state(Walk& walk, AnimationState* state)
		{
			walk.script_string(state->name);
			walk.script_string(state->notify);
			if (const auto entries = walk.array(state->animEntries, state->entryCount, 3))
			{
				for (auto i = 0u; i < state->entryCount; i++)
				{
					walk.script_string(entries[i].animName);
				}
			}

			walk.push_stream(XFILE_BLOCK_RUNTIME);
			walk.array(state->animIndices, state->entryCount, 7);
			walk.pop_stream();

			if (const auto aliases = walk.array(state->aliasList, state->aliasCount, 7))
			{
				for (auto i = 0u; i < state->aliasCount; i++)
				{
					walk.script_string(aliases[i].aliasName);
					walk.array(aliases[i].aliasInfo, aliases[i].animCount, 3);
				}
			}
		}

		template <typename Walk>
		void walk_aim_set(Walk& walk, AnimationAimSet* aim_set)
		{
			walk.script_string(aim_set->name);
			walk.script_string(aim_set->rootName);
			walk.script_strings(aim_set->animName, aim_set->animCount);

			walk.push_stream(XFILE_BLOCK_RUNTIME);
			walk.array(aim_set->animIndices, aim_set->animCount, 7);
			walk.pop_stream();

			walk.push_stream(XFILE_BLOCK_RUNTIME);
			walk.array(aim_set->aimNodeIndices, aim_set->animCount, 7);
			walk.pop_stream();
		}

		template <typename Walk>
		void walk_state_machine(Walk& walk, AnimationStateMachine* state_machine)
		{
			walk.script_string(state_machine->name);
			if (const auto states = walk.array(state_machine->states, state_machine->stateCount, 7))
			{
				for (auto i = 0u; i < state_machine->stateCount; i++)
				{
					walk_state(walk, &states[i]);
				}
			}

			if (const auto aim_sets = walk.array(state_machine->aimSets, state_machine->aimSetCount, 7))
			{
				for (auto i = 0u; i < state_machine->aimSetCount; i++)
				{
					walk_aim_set(walk, &aim_sets[i]);
				}
			}
		}
	}

	template <typename Walk>
	void anim_class::walk(Walk walk, AnimationClass& asset)
	{
		if (const auto state_machine = walk.array(asset.stateMachine, 1, 7))
		{
			walk_state_machine(walk, state_machine);
		}

		walk.script_string(asset.animTree);
		walk.script_strings(asset.soundNotes, asset.soundCount);
		walk.script_strings(asset.soundNames, asset.soundCount);
		walk.script_strings(asset.soundOptions, asset.soundCount);
		walk.script_strings(asset.effectNotes, asset.effectCount);
		if (const auto effects = walk.array(asset.effectDefs, asset.effectCount, 7))
		{
			for (auto i = 0u; i < asset.effectCount; i++)
			{
				walk.asset(ASSET_TYPE_VFX, effects[i].particleSystemDef);
			}
		}

		walk.script_strings(asset.effectTags, asset.effectCount);
	}

	template class walked_asset<anim_class, AnimationClass, ASSET_TYPE_ANIMCLASS>;
}
