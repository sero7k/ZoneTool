#include <std_include.hpp>
#include "animset.hpp"

namespace zonetool::sat
{
	namespace
	{
		template <typename Walk>
		void walk_param_strings(Walk& walk, ASM_Function_Param* params, const int count)
		{
			for (auto i = 0; i < count; i++)
			{
				if (params[i].m_Type == ParamType_String)
				{
					walk.script_string(params[i].u.m_String);
				}
			}
		}

		template <typename Walk>
		void walk_params(Walk& walk, ASM_Function_Param*& field, const int count)
		{
			if (const auto params = walk.array(field, count, 3))
			{
				walk_param_strings(walk, params, count);
			}
		}

		template <typename Walk>
		void walk_function(Walk& walk, ASM_Function& func)
		{
			if (const auto params = walk.shared_array(func.m_Params, func.m_NumParams, 3))
			{
				walk_param_strings(walk, params, func.m_NumParams);
			}
		}

		template <typename Walk>
		void walk_asm_state(Walk& walk, ASM_State& state, const ASM_Mode mode)
		{
			if (const auto transitions = walk.array(state.m_Transitions, state.m_NumTransitions, 7))
			{
				for (auto i = 0; i < state.m_NumTransitions; i++)
				{
					walk_function(walk, transitions[i].m_FuncName);
				}
			}

			walk.script_string(state.m_Name);
			walk.script_strings(state.m_Subtrees, state.m_NumSubtrees);
			walk_function(walk, state.m_PlayAnim);
			walk_function(walk, state.m_PlayAnimNoteHandler);
			walk_function(walk, state.m_ChooseAnimFunc);
			walk_function(walk, state.m_TerminateFunc);
			walk_function(walk, state.unknownD8);
			walk.script_string(state.unknown54);
			walk.script_string(state.unknownF0);
			for (auto i = 0; i < 7; i++)
			{
				walk_params(walk, state.m_StateParams[i], state.m_StateParamCounts[i].m_NumParams);
			}

			if (mode == ASM_MODE_AI)
			{
				if (const auto ai_state = walk.array(state.u.m_AIState, 1, 7))
				{
					walk.script_string(ai_state->m_AnimMode);
					walk.script_string(ai_state->m_OrientMode);
					walk.script_string(ai_state->m_OrientModeMP);
					walk.array(ai_state->unknown8, ai_state->unknown8Count, 7);
				}
			}
			else if (mode == ASM_MODE_PLAYER)
			{
				if (const auto player_state = walk.array(state.u.m_PlayerState, 1, 7))
				{
					walk_params(walk, player_state->m_ScriptedAnimParams, player_state->m_ScriptedAnimNumParams);
				}
			}
		}

		template <typename Walk>
		void walk_function_list(Walk& walk, AnimsetFunctionList& list)
		{
			if (const auto funcs = walk.shared_array(list.funcs, list.numFuncs, 7))
			{
				for (auto i = 0u; i < list.numFuncs; i++)
				{
					if (const auto params = walk.shared_array(funcs[i].params, funcs[i].numParams, 7))
					{
						for (auto j = 0u; j < funcs[i].numParams; j++)
						{
							if (params[j].type == ANIMSET_FUNCTION_PARAM_STRING)
							{
								walk.script_string(params[j].string);
							}
						}
					}
				}
			}
		}

		template <typename Walk>
		void walk_state_groups(Walk& walk, AnimsetStateGroup*& field, const unsigned int count)
		{
			if (const auto groups = walk.shared_array(field, count, 7))
			{
				for (auto i = 0u; i < count; i++)
				{
					if (const auto entries = walk.shared_array(groups[i].entries, groups[i].entryCount, 7))
					{
						for (auto j = 0u; j < groups[i].entryCount; j++)
						{
							walk.shared_array(entries[j].values, entries[j].valueCount, 3);
						}
					}
				}
			}
		}

		template <typename Walk>
		void walk_state_strings(Walk& walk, AnimsetStateStrings*& field)
		{
			if (const auto strings = walk.array(field, 1, 7))
			{
				walk.array(strings->unknown0, strings->count * 4, 1);
				walk.script_strings(strings->strings, strings->count);
			}
		}

		template <typename Walk>
		void walk_value(Walk& walk, AnimsetValue& value)
		{
			switch (value.type)
			{
			case ANIMSET_VALUE_TYPE_0:
				walk.shared_array(value.data.raw, 0x18, 3);
				break;
			case ANIMSET_VALUE_TYPE_1:
				walk.shared_array(value.data.raw, 0x1C, 3);
				break;
			case ANIMSET_VALUE_TYPE_2:
				walk.shared_array(value.data.raw, 9, 0);
				break;
			case ANIMSET_VALUE_STRING:
				if (const auto string = walk.array(value.data.string, 1, 3))
				{
					walk.script_string(string->name);
				}
				break;
			case ANIMSET_VALUE_TYPE_6:
			case ANIMSET_VALUE_TYPE_7:
			case ANIMSET_VALUE_TYPE_11:
				if (const auto list = walk.shared_array(value.data.list, 1, 7))
				{
					walk.shared_array(list->unknown8, list->count, 7);
					walk.shared_array(list->unknown10, list->count, 7);
				}
				break;
			case ANIMSET_VALUE_TYPE_9:
			case ANIMSET_VALUE_TYPE_13:
				if (const auto groups = walk.array(value.data.groups, 1, 7))
				{
					if (const auto entries = walk.array(groups->entries, groups->entryCount, 7))
					{
						for (auto i = 0u; i < groups->entryCount; i++)
						{
							walk_function_list(walk, entries[i].functions);
							walk.array(entries[i].unknown20, entries[i].unknown20Count, 7);
						}
					}
					walk_state_groups(walk, groups->groups, groups->groupCount);
				}
				break;
			case ANIMSET_VALUE_TYPE_14:
			case ANIMSET_VALUE_TYPE_15:
				if (const auto list = walk.shared_array(value.data.stringList, 1, 7))
				{
					walk.shared_array(list->unknown8, list->count, 7);
					walk.shared_array(list->unknown10, list->count, 7);
					walk_shared_script_strings(walk, list->strings, list->count);
					walk_state_strings(walk, list->unknown28);
				}
				break;
			case ANIMSET_VALUE_TYPE_16:
				walk.shared_array(value.data.raw, 0x28, 7);
				break;
			case ANIMSET_VALUE_TYPE_19:
				walk.shared_array(value.data.raw, 0x20, 7);
				break;
			default:
				break;
			}
		}

		template <typename Walk>
		void walk_values(Walk& walk, AnimsetValue*& field, const unsigned int count)
		{
			if (const auto values = walk.array(field, count, 7))
			{
				for (auto i = 0u; i < count; i++)
				{
					walk_value(walk, values[i]);
				}
			}
		}

		template <typename Walk>
		void walk_alias_entries(Walk& walk, AnimsetAliasEntry*& field, const unsigned int count)
		{
			if (const auto entries = walk.shared_array(field, count, 7))
			{
				for (auto i = 0u; i < count; i++)
				{
					walk_function_list(walk, entries[i].functions);
					walk.asset(ASSET_TYPE_XANIMSETPARAMETERS, entries[i].parameters);
					walk.asset(ASSET_TYPE_XANIMSETALIAS, entries[i].alias);
					walk_values(walk, entries[i].values, entries[i].valueCount);
				}
			}
		}

		template <typename Walk>
		void walk_aliases(Walk& walk, AnimsetAlias*& field, const unsigned int count)
		{
			if (const auto aliases = walk.shared_array(field, count, 7))
			{
				for (auto i = 0u; i < count; i++)
				{
					walk_function_list(walk, aliases[i].functions);
					walk_alias_entries(walk, aliases[i].entries, aliases[i].numEntries);
					walk_values(walk, aliases[i].values, aliases[i].valueCount);
					walk.script_string(aliases[i].name);
				}
			}
		}

		template <typename Walk>
		void walk_state_refs(Walk& walk, AnimsetStateRefs*& field)
		{
			const auto data = walk.shared_array(field, 1, 7);
			if (!data)
			{
				return;
			}

			walk.shared_array(data->unknown0, data->unknown0Count, 7);
			if (const auto lists = walk.shared_array(data->refLists, data->refListCount, 7))
			{
				for (auto i = 0u; i < data->refListCount; i++)
				{
					if (const auto refs = walk.shared_array(lists[i].refs, lists[i].refCount, 3))
					{
						for (auto j = 0; j < lists[i].refCount; j++)
						{
							walk.script_string(refs[j].name);
						}
					}
				}
			}
		}

		template <typename Walk>
		void walk_player_animset(Walk& walk, PlayerAnimset*& field)
		{
			const auto player = walk.array(field, 1, 7);
			if (!player)
			{
				return;
			}

			for (auto& table : player->animTables)
			{
				if (const auto groups = walk.shared_array(table.groups, table.groupCount, 7))
				{
					for (auto i = 0; i < table.groupCount; i++)
					{
						walk.shared_array(groups[i].unknown8, groups[i].count, 7);
					}
				}
			}

			walk.shared_array(player->packMap, player->numPackMapEntries, 3);
			walk.shared_array(player->unpackMap, player->numUnpackMapEntries, 3);
			walk.shared_array(player->unknown40, player->unknown40Count, 3);
			walk.shared_array(player->unknown48, player->unknown48Count, 3);
			walk.shared_array(player->unknown50, player->unknown50Count, 3);
			walk.script_string(player->patchName);
			walk.asset(ASSET_TYPE_POSEMATCHINGASMCONFIG, player->poseMatchingConfig);
		}
	}

	template <typename Walk>
	void animset::walk(Walk walk, Animset& asset)
	{
		walk_asset_array(walk, ASSET_TYPE_XANIMSETSTATE, asset.states, asset.numStates);
		walk_alias_entries(walk, asset.aliases, asset.numAliases);
		walk_values(walk, asset.values, asset.valueCount);

		if (const auto names = walk.array(asset.stateNames, asset.numStates, 3))
		{
			for (auto i = 0u; i < asset.numStates; i++)
			{
				walk.script_string(names[i].name);
			}
		}

		if (const auto ai = walk.array(asset.aiAnimset, 1, 7))
		{
			walk.array(ai->unknown8, ai->count, 7);
		}

		walk_player_animset(walk, asset.playerAnimset);
		walk.asset(ASSET_TYPE_XANIMSETSTATE, asset.unknown58);
		walk_aliases(walk, asset.unknown60, 1);
		walk.asset(ASSET_TYPE_XANIMSETSTATE, asset.unknown68);
		walk_aliases(walk, asset.unknown70, 1);
		walk.script_string(asset.unknown78);
	}

	template <typename Walk>
	void animset_state::walk(Walk walk, XAnimSetState& asset)
	{
		walk.script_string(asset.unknown8);
		walk.script_string(asset.unknownC);
		walk_aliases(walk, asset.aliases, asset.numAliases);
		walk_alias_entries(walk, asset.entries, asset.numEntries);
		if (const auto values = walk.shared_array(asset.values, asset.valueCount, 7))
		{
			for (auto i = 0u; i < asset.valueCount; i++)
			{
				walk_value(walk, values[i]);
			}
		}
		walk_state_refs(walk, asset.refs);
		walk_state_strings(walk, asset.unknown30);

		if (const auto map = walk.shared_array(asset.unknown38, 1, 7))
		{
			walk.shared_array(map->entries, map->count * 2, 1);
		}

		walk_state_groups(walk, asset.playerState.groups, asset.playerState.groupCount);
	}

	template <typename Walk>
	void animset_alias::walk(Walk walk, XAnimSetAlias& asset)
	{
		walk.array(asset.anims, asset.numAnims, 7);
		walk_values(walk, asset.values, asset.valueCount);
	}

	template <typename Walk>
	void ai_asm::walk(Walk walk, ASM& asset)
	{
		walk.script_string(asset.m_Name);

		if (const auto states = walk.array(asset.m_States, asset.m_NumStates, 7))
		{
			for (auto i = 0; i < asset.m_NumStates; i++)
			{
				walk_asm_state(walk, states[i], asset.m_Mode);
			}
		}

		if (const auto groups = walk.array(asset.m_LogicGroups, asset.m_NumLogicGroups, 7))
		{
			for (auto i = 0; i < asset.m_NumLogicGroups; i++)
			{
				walk_function(walk, groups[i].m_InitFunc);
				walk_function(walk, groups[i].m_TerminateFunc);
			}
		}

		walk.array(asset.unknown18, asset.m_NumFuncIDs, 7);
		walk.array(asset.m_FuncIDs, asset.m_NumFuncIDs, 3);

		if (asset.m_Mode == ASM_MODE_AI || asset.m_Mode == ASM_MODE_UNKNOWN_2)
		{
			if (const auto ai = walk.array(asset.u.m_AIASM, 1, 7))
			{
				walk.array(ai->m_Services, ai->m_NumServices, 3);
			}
		}
		else if (asset.m_Mode == ASM_MODE_PLAYER)
		{
			walk.array(asset.u.m_PlayerASM, 1, 0);
		}
	}

	template class walked_asset<animset, Animset, ASSET_TYPE_XANIMSET>;
	template class walked_asset<animset_state, XAnimSetState, ASSET_TYPE_XANIMSETSTATE>;
	template class walked_asset<animset_alias, XAnimSetAlias, ASSET_TYPE_XANIMSETALIAS>;
	template class walked_asset<ai_asm, ASM, ASSET_TYPE_AI_ASM>;

	template <typename Walk>
	void ai_anim_settings::walk(Walk walk, AIAnimSettings& asset)
	{
		walk.asset(ASSET_TYPE_XANIMSET, asset.animset);
		for (auto& entry : asset.entries)
		{
			walk.script_string(entry.name);
		}

		if (const auto aliases = walk.array(asset.aliases, asset.aliasCount, 3))
		{
			for (auto i = 0; i < asset.aliasCount; i++)
			{
				walk.script_string(aliases[i].name);
			}
		}

		if (const auto entries = walk.array(asset.unknownF0, asset.unknownF0Count, 3))
		{
			for (auto i = 0; i < asset.unknownF0Count; i++)
			{
				walk.script_string(entries[i].name);
			}
		}

		walk.script_string(asset.unknown194);
		for (auto& pair : asset.pairs)
		{
			walk.script_string(pair.first);
			walk.script_string(pair.second);
		}
	}

	template class walked_asset<ai_anim_settings, AIAnimSettings, ASSET_TYPE_AIANIMSETTINGS>;
}
