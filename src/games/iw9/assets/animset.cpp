#include <std_include.hpp>
#include "animset.hpp"

namespace zonetool::iw9
{
	namespace
	{
		template <typename Walk>
		void walk_params(Walk& walk, ASM_Function_Param*& field, const int count)
		{
			if (const auto params = walk.array(field, count, 3))
			{
				for (auto i = 0; i < count; i++)
				{
					if (params[i].m_Type == ParamType_String)
					{
						walk.script_string(params[i].u.m_String);
					}
				}
			}
		}

		template <typename Walk>
		void walk_function(Walk& walk, ASM_Function& func)
		{
			walk_params(walk, func.m_Params, func.m_NumParams);
		}

		template <typename Walk>
		void walk_functions(Walk& walk, ASM_Function*& field, const unsigned int count)
		{
			if (const auto funcs = walk.array(field, count, 7))
			{
				for (auto i = 0u; i < count; i++)
				{
					walk_function(walk, funcs[i]);
				}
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
			walk.script_string(state.m_ExitNotify);
			walk.script_string(state.m_FacialState);
			walk_params(walk, state.m_DeathParams, state.m_DeathNumParams);
			walk_params(walk, state.m_PainParams, state.m_PainNumParams);
			walk_params(walk, state.m_ExecutionParams, state.m_ExecutionNumParams);

			if (mode == ASM_MODE_PLAYER)
			{
				if (const auto player_state = walk.array(state.u.m_PlayerState, 1, 7))
				{
					walk_function(walk, player_state->m_UpdateFunc);
					walk_params(walk, player_state->m_ScriptedAnimParams, player_state->m_ScriptedAnimNumParams);
				}
			}
			else if (mode == ASM_MODE_AI)
			{
				if (const auto ai_state = walk.array(state.u.m_AIState, 1, 7))
				{
					walk_params(walk, ai_state->m_PowerDownParams, ai_state->m_PowerDownNumParams);
					walk.script_string(ai_state->m_AnimMode);
					walk.script_string(ai_state->m_OrientMode);
					walk.script_string(ai_state->m_AnimModeMP);
					walk.script_string(ai_state->m_OrientModeMP);
				}
			}
		}

		template <typename Walk>
		void walk_player_alias(Walk& walk, PlayerAnimsetAlias& alias)
		{
			walk.script_string(alias.aimState);
			walk.script_string(alias.aimAlias);
			walk.script_string(alias.moveTurnState);
			walk.script_string(alias.moveTurnAlias);

			if (const auto addons = walk.array(alias.aliasAddons, alias.numAliasAddons, 3))
			{
				for (auto i = 0u; i < alias.numAliasAddons; i++)
				{
					walk.script_string(addons[i].stateName);
					walk.script_string(addons[i].aliasName);
					walk.script_string(addons[i].addonType);
				}
			}

			walk.script_string(alias.patchInfo.name);
			walk.script_strings(alias.patchInfo.strings, alias.patchInfo.numStrings);
		}

		template <typename Walk>
		void walk_alias(Walk& walk, AnimsetAlias& alias, const ASM_Mode mode)
		{
			walk.script_string(alias.name);
			if (const auto anims = walk.array(alias.anims, alias.numAnims, 7))
			{
				for (auto i = 0u; i < alias.numAnims; i++)
				{
					walk.script_string(anims[i].name);
				}
			}

			walk_functions(walk, alias.funcs, alias.numFuncs);
			walk.script_strings(alias.addons, alias.numAddons);
			walk.script_string(alias.animAlias);
			walk.script_string(alias.curveName);

			if (const auto entries = walk.array(alias.unknown48, alias.unknown48Count, 3))
			{
				for (auto i = 0u; i < alias.unknown48Count; i++)
				{
					walk.script_string(entries[i].unknown0);
					walk.script_string(entries[i].unknownC);
				}
			}

			if (mode == ASM_MODE_AI)
			{
				if (const auto ai_alias = walk.array(alias.u.m_AIAnimsetAlias, 1, 7))
				{
					walk.array(ai_alias->redAnims, ai_alias->numRedAnims, 3);
				}
			}
			else if (mode == ASM_MODE_PLAYER)
			{
				if (const auto player_alias = walk.array(alias.u.m_PlayerAnimsetAlias, 1, 7))
				{
					walk_player_alias(walk, *player_alias);
				}
			}
		}

		template <typename Walk>
		void walk_state_groups(Walk& walk, AnimsetStateGroup*& field, const unsigned int count)
		{
			if (const auto groups = walk.array(field, count, 7))
			{
				for (auto i = 0u; i < count; i++)
				{
					if (const auto entries = walk.array(groups[i].entries, groups[i].entryCount, 7))
					{
						for (auto j = 0u; j < groups[i].entryCount; j++)
						{
							walk.array(entries[j].values, entries[j].valueCount, 3);
						}
					}
				}
			}
		}

		template <typename Walk>
		void walk_state_unknown38(Walk& walk, AnimsetStateUnknown38*& field)
		{
			const auto data = walk.array(field, 1, 7);
			if (!data)
			{
				return;
			}

			walk.array(data->unknown0, data->unknown0Count, 7);
			if (const auto lists = walk.array(data->refLists, data->refListCount, 7))
			{
				for (auto i = 0u; i < data->refListCount; i++)
				{
					if (const auto refs = walk.array(lists[i].refs, lists[i].refCount, 3))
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
		void walk_state(Walk& walk, AnimsetState& state, const ASM_Mode mode)
		{
			walk.script_string(state.name);

			if (const auto aliases = walk.array(state.animAliases, state.numAnimAliases, 7))
			{
				for (auto i = 0u; i < state.numAnimAliases; i++)
				{
					walk_alias(walk, aliases[i], mode);
				}
			}

			if (const auto aliases = walk.array(state.blendtreeAliases, state.numBlendtreeAliases, 7))
			{
				for (auto i = 0u; i < state.numBlendtreeAliases; i++)
				{
					walk.script_string(aliases[i].name);
					walk.script_string(aliases[i].graftNode);
					walk.script_string(aliases[i].blendtreeName);
					walk_functions(walk, aliases[i].funcs, aliases[i].numFuncs);
				}
			}

			walk.script_string(state.notify);
			walk.array(state.animEntryMap, state.numAnims, 1);
			walk_state_unknown38(walk, state.unknown38);
			walk.script_string(state.aimsetTarget);
			walk.script_string(state.aimsetRoot);

			if (mode == ASM_MODE_AI)
			{
				if (const auto ai_state = walk.array(state.u.m_AIAnimsetState, 1, 7))
				{
					walk_state_groups(walk, ai_state->groups, ai_state->groupCount);
				}
			}
			else if (mode == ASM_MODE_PLAYER)
			{
				if (const auto player_state = walk.array(state.u.m_PlayerAnimsetState, 1, 7))
				{
					walk_state_groups(walk, player_state->groups, player_state->groupCount);
				}
			}
		}
	}

	template <typename Walk>
	void animset::walk(Walk walk, Animset& asset)
	{
		walk.script_string(asset.constName);
		walk.script_string(asset.animTree);

		if (const auto states = walk.array(asset.states, asset.numStates, 7))
		{
			for (auto i = 0u; i < asset.numStates; i++)
			{
				walk_state(walk, states[i], asset.mode);
			}
		}

		walk.script_string(asset.startStateName);
		walk.script_string(asset.startAliasName);
		walk.script_string(asset.clearStateName);
		walk.script_string(asset.clearAliasName);
		walk.script_string(asset.alwaysOnStateName);
		walk.script_string(asset.unknown40);
		walk.inline_script_strings(asset.unknown44, 3);

		if (asset.mode == ASM_MODE_AI)
		{
			if (const auto ai = walk.array(asset.u.m_AIAnimset, 1, 7))
			{
				walk_asset_array(walk, ASSET_TYPE_XANIMPARTS, ai->anims, ai->animCount);
			}
		}
		else if (asset.mode == ASM_MODE_PLAYER)
		{
			if (const auto player = walk.array(asset.u.m_PlayerAnimset, 1, 7))
			{
				for (auto& table : player->animTables)
				{
					if (const auto groups = walk.array(table.groups, table.groupCount, 7))
					{
						for (auto i = 0; i < table.groupCount; i++)
						{
							walk_asset_array(walk, ASSET_TYPE_XANIMPARTS, groups[i].anims, groups[i].animCount);
						}
					}
				}

				walk.array(player->packMap, player->numPackMapEntries, 1);
				walk.array(player->unpackMap, player->numUnpackMapEntries, 1);
				walk.array(player->unknown40, player->unknown40Count, 1);
				walk.script_string(player->patchName);
			}
		}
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

		walk.array(asset.m_FuncIDs, asset.m_NumFuncIDs, 3);

		if (asset.m_Mode == ASM_MODE_AI)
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

	template class walked_asset<animset, Animset, ASSET_TYPE_AI_ANIM_SET>;
	template class walked_asset<ai_asm, ASM, ASSET_TYPE_AI_ASM>;
}
