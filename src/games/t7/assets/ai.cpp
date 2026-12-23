#include <std_include.hpp>
#include "ai.hpp"

namespace zonetool::t7
{
	namespace
	{
		void read_models(auto& reader, XModel** models, const std::size_t count)
		{
			for (std::size_t i = 0; i < count; i++)
			{
				reader.read_asset(ASSET_TYPE_XMODEL, models[i]);
			}
		}

		void read_destructible_stage(auto& reader, DestructibleStage& stage)
		{
			reader.read_script_string(stage.showBone);
			reader.read_script_strings(stage.cosmeticBones, 4);
			reader.read_asset(ASSET_TYPE_FX, stage.effect);
			reader.read_script_string(stage.effectTag);
			reader.read_script_string(stage.unknown2C);
			reader.read_asset(ASSET_TYPE_FX, stage.breakEffect);
			reader.read_script_string(stage.breakEffectTag);
			reader.read_string(stage.breakSound);
			reader.read_string(stage.breakNotify);
			reader.read_string(stage.loopSound);
			read_models(reader, stage.spawnModels, 3);
			reader.read_asset(ASSET_TYPE_PHYSPRESET, stage.physPreset);
		}

		void read_model_pair(auto& reader, CharacterModelPair& pair)
		{
			reader.read_asset(ASSET_TYPE_XMODEL, pair.model);
			reader.read_asset(ASSET_TYPE_XMODELALIAS, pair.alias);
		}

		void read_anim_state(auto& reader, AnimState& state)
		{
			reader.read_script_string(state.name);
			reader.read_script_string(state.unknown4);
			reader.read_script_strings(state.unknown14, 7);
			reader.read_array(state.values, 3, state.valueCount);
		}

		void read_behavior_state(auto& reader, BehaviorState& state)
		{
			reader.read_script_strings(state.unknown0, 7);
			if (const auto events = reader.read_array(state.events, 3, state.eventCount))
			{
				for (auto i = 0u; i < state.eventCount; i++)
				{
					reader.read_script_string(events[i].unknown4);
				}
			}
		}

		void read_cosmetic_model(auto& reader, CosmeticVariantModel& model)
		{
			reader.read_asset(ASSET_TYPE_XMODEL, model.model);
			reader.read_asset(ASSET_TYPE_XMODEL, model.model8);
			reader.read_string(model.string10);
		}

		void read_nav_data(auto& reader, HavokBlob& data)
		{
			reader.read_array(data.data, 31, data.size);
		}

		void read_attachment_unique_cosmetic(auto& reader, AttachmentUniqueCosmetic& cosmetic)
		{
			reader.read_asset(ASSET_TYPE_ATTACHMENT_COSMETIC_VARIANT, cosmetic.cosmeticVariant8);
			for (auto& model : cosmetic.models)
			{
				read_cosmetic_model(reader, model);
			}
			for (auto& model : cosmetic.models70)
			{
				read_cosmetic_model(reader, model);
			}
			reader.read_string(cosmetic.stringD0);
			reader.read_string(cosmetic.stringD8);
			reader.read_string(cosmetic.stringE0);
			reader.read_asset(ASSET_TYPE_IMAGE, cosmetic.imageE8);
		}

		void read_weapon_def(auto& reader, WeaponDef* asset)
		{
			reader.read_string(asset->name);
			reader.read_asset(ASSET_TYPE_XMODEL, asset->model8);
			reader.read_asset(ASSET_TYPE_XMODEL, asset->model10);
			reader.read_asset(ASSET_TYPE_XMODEL, asset->model18);
			reader.read_asset(ASSET_TYPE_XMODEL, asset->model20);
			reader.read_asset(ASSET_TYPE_XMODEL, asset->model28);
			reader.read_script_string(asset->scr30);
			reader.read_script_string(asset->scr34);
			reader.read_script_string(asset->scr38);
			reader.read_script_string(asset->scr3C);
			reader.read_script_string(asset->scr40);
			reader.read_script_string(asset->scr44);
			reader.read_asset(ASSET_TYPE_XMODEL, asset->model50);
			reader.read_string(asset->string58);
			reader.read_asset_array(ASSET_TYPE_ATTACHMENT_COSMETIC_VARIANT, asset->cosmeticVariants60, 44);
			reader.read_asset(ASSET_TYPE_XCAM, asset->xcam290);
			reader.read_asset(ASSET_TYPE_XCAM, asset->xcam298);
			reader.read_asset(ASSET_TYPE_XCAM, asset->xcam2A0);
			reader.read_string(asset->string2B0);
			reader.read_asset(ASSET_TYPE_FX, asset->fx2E0);
			reader.read_asset(ASSET_TYPE_FX, asset->fx2E8);
			reader.read_asset(ASSET_TYPE_FX, asset->fx2F0);
			reader.read_asset(ASSET_TYPE_FX, asset->fx300);
			reader.read_asset(ASSET_TYPE_TAGFX, asset->tagFx308);
			reader.read_asset(ASSET_TYPE_FX, asset->fx310);
			reader.read_asset(ASSET_TYPE_TAGFX, asset->tagFx318);
			reader.read_asset(ASSET_TYPE_TAGFX, asset->tagFx320);
			reader.read_asset(ASSET_TYPE_SHAREDWEAPONSOUNDS, asset->sounds350);
			reader.read_string(asset->string358);
			reader.read_string(asset->string360);
			reader.read_string(asset->string368);
			reader.read_string(asset->string370);
			reader.read_string(asset->string378);
			reader.read_string(asset->string380);
			reader.read_string(asset->string388);
			reader.read_string(asset->string390);
			reader.read_string(asset->string398);
			reader.read_string(asset->string3A0);
			reader.read_string(asset->string3A8);
			reader.read_string(asset->string3B0);
			reader.read_string(asset->string3B8);
			reader.read_string(asset->string3C0);
			reader.read_string(asset->string3C8);
			reader.read_string(asset->string3D0);
			reader.read_string(asset->string3D8);
			reader.read_string(asset->string3E0);
			reader.read_string(asset->string3E8);
			reader.read_string(asset->string3F0);
			reader.read_string(asset->string3F8);
			reader.read_string(asset->string400);
			reader.read_string(asset->string408);
			reader.read_string(asset->string410);
			reader.read_string(asset->string418);
			reader.read_string(asset->string420);
			reader.read_string(asset->string428);
			reader.read_string(asset->string430);
			reader.read_string(asset->string438);
			reader.read_string(asset->string440);
			reader.read_string(asset->string448);
			reader.read_string(asset->string450);
			reader.read_string(asset->string458);
			reader.read_string(asset->string460);
			for (auto& entry : asset->tagFx4D0)
			{
				reader.read_asset(ASSET_TYPE_TAGFX, entry);
			}
			for (auto& entry : asset->tagFx4F0)
			{
				reader.read_asset(ASSET_TYPE_TAGFX, entry);
			}
			reader.read_asset(ASSET_TYPE_IMAGE, asset->image518);
			reader.read_asset(ASSET_TYPE_IMAGE, asset->image510);
			reader.read_asset(ASSET_TYPE_IMAGE, asset->image520);
			reader.read_string(asset->string528);
			reader.read_string(asset->string530);
			reader.read_string(asset->string538);
			reader.read_string(asset->string540);
			reader.read_string(asset->string548);
			reader.read_string(asset->string550);
			reader.read_string(asset->string558);
			reader.read_string(asset->string560);
			reader.read_string(asset->string568);
			reader.read_string(asset->string570);
			reader.read_string(asset->string578);
			reader.read_string(asset->string580);
			reader.read_string(asset->string588);
			reader.read_string(asset->string590);
			reader.read_string(asset->string598);
			reader.read_string(asset->string5A0);
			reader.read_string(asset->string5A8);
			reader.read_string(asset->string5B0);
			reader.read_string(asset->string5B8);
			reader.read_string(asset->string5C0);
			reader.read_string(asset->string5C8);
			reader.read_string(asset->string5D0);
			reader.read_string(asset->string5D8);
			reader.read_string(asset->string5E0);
			reader.read_string(asset->string5E8);
			reader.read_string(asset->string5F0);
			reader.read_string(asset->string5F8);
			reader.read_string(asset->string600);
			reader.read_string(asset->string608);
			reader.read_string(asset->string610);
			reader.read_string(asset->string618);
			reader.read_string(asset->string620);
			reader.read_string(asset->string628);
			reader.read_string(asset->string630);
			reader.read_string(asset->string638);
			reader.read_string(asset->string640);
			reader.read_string(asset->string648);
			reader.read_string(asset->string650);
			reader.read_string(asset->string658);
			reader.read_string(asset->string660);
			reader.read_asset(ASSET_TYPE_FX, asset->fx678);
			reader.read_asset(ASSET_TYPE_FX, asset->fx680);
			reader.read_asset(ASSET_TYPE_FX, asset->fx688);
			reader.read_asset(ASSET_TYPE_FX, asset->fx690);
			reader.read_asset(ASSET_TYPE_FX, asset->fx698);
			reader.read_asset(ASSET_TYPE_FX, asset->fx6A0);
			reader.read_asset(ASSET_TYPE_IMAGE, asset->image6D8);
			reader.read_asset(ASSET_TYPE_IMAGE, asset->image6E0);
			reader.read_asset(ASSET_TYPE_XMODEL, asset->model878);
			reader.read_asset(ASSET_TYPE_XMODEL, asset->model880);
			reader.read_asset(ASSET_TYPE_XMODEL, asset->model888);
			reader.read_asset(ASSET_TYPE_XMODEL, asset->model890);
			reader.read_asset(ASSET_TYPE_XMODEL, asset->model898);
			reader.read_asset(ASSET_TYPE_XMODEL, asset->model8A0);
			reader.read_asset(ASSET_TYPE_XMODEL, asset->model8A8);
			reader.read_asset(ASSET_TYPE_XMODEL, asset->model8B0);
			reader.read_asset(ASSET_TYPE_XMODEL, asset->model8B8);
			reader.read_asset(ASSET_TYPE_IMAGE, asset->image8C8);
			reader.read_string(asset->string8D0);
			reader.read_asset(ASSET_TYPE_IMAGE, asset->image8D8);
			reader.read_asset(ASSET_TYPE_IMAGE, asset->image8E8);
			reader.read_string(asset->string908);
			reader.read_script_string(asset->scr9B4);
			reader.read_string(asset->string9E8);
			reader.read_string(asset->string9F0);
			reader.read_string(asset->string9F8);
			reader.read_string(asset->stringA00);
			reader.read_string(asset->stringA08);
			reader.read_string(asset->stringA10);
			reader.read_string(asset->stringC78);
			reader.read_asset(ASSET_TYPE_IMAGE, asset->imageC80);
			reader.read_asset(ASSET_TYPE_IMAGE, asset->imageC88);
			reader.read_string(asset->stringCB8);
			reader.read_string(asset->stringCC0);
			reader.read_string(asset->stringCD0);
			reader.read_string(asset->stringCE0);
			reader.read_string(asset->stringCF0);
			reader.read_asset(ASSET_TYPE_IMAGE, asset->imageD18);
			reader.read_script_string(asset->scrD20);
			reader.read_string(asset->stringD40);
			reader.read_asset(ASSET_TYPE_IMAGE, asset->imageF08);
			reader.read_asset(ASSET_TYPE_IMAGE, asset->imageF18);
			reader.read_asset(ASSET_TYPE_IMAGE, asset->imageF20);
			reader.read_asset(ASSET_TYPE_OBJECTIVE, asset->objectiveF30);
			reader.read_asset(ASSET_TYPE_OBJECTIVE, asset->objectiveF38);
			reader.read_string(asset->stringF50);
			reader.read_string(asset->stringF58);
			reader.read_asset(ASSET_TYPE_XMODEL, asset->model1010);
			reader.read_asset(ASSET_TYPE_XMODEL, asset->model1018);
			reader.read_asset(ASSET_TYPE_FX, asset->fx1028);
			reader.read_asset(ASSET_TYPE_FX, asset->fx1030);
			reader.read_asset(ASSET_TYPE_FX, asset->fx1040);
			reader.read_asset(ASSET_TYPE_FX, asset->fx1050);
			reader.read_asset(ASSET_TYPE_FX, asset->fx1060);
			reader.read_asset(ASSET_TYPE_FX, asset->fx1070);
			reader.read_asset(ASSET_TYPE_FX, asset->fx1080);
			reader.read_string(asset->string1088);
			reader.read_string(asset->string1090);
			reader.read_string(asset->string1098);
			reader.read_string(asset->string10A0);
			reader.read_string(asset->string10A8);
			reader.read_string(asset->string10B0);
			reader.read_string(asset->string10B8);
			reader.read_string(asset->string10C0);
			reader.read_string(asset->string1148);
			reader.read_stream(asset->unknown1198, 3, 0xA0);
			reader.read_stream(asset->unknown11A0, 3, 0xA0);
			reader.read_asset(ASSET_TYPE_FX, asset->fx11B8);
			reader.read_asset(ASSET_TYPE_FX, asset->fx11D8);
			reader.read_string(asset->string11E0);
			reader.read_string(asset->string11F0);
			reader.read_string(asset->string12D0);
			reader.read_stream(asset->unknown12E0, 3, 0x8, asset->unknown1300Count);
			reader.read_stream(asset->unknown12F0, 3, 0x8, asset->unknown1300Count);
			reader.read_string(asset->string12D8);
			reader.read_stream(asset->unknown12E8, 3, 0x8, asset->unknown1304Count);
			reader.read_stream(asset->unknown12F8, 3, 0x8, asset->unknown1304Count);
			reader.read_string(asset->string1348);
			reader.read_string(asset->string1350);
			reader.read_string(asset->string1380);
			reader.read_stream(asset->unknown13B0, 3, 0x54);
			reader.read_asset(ASSET_TYPE_RUMBLE, asset->rumble13B8);
			reader.read_asset(ASSET_TYPE_RUMBLE, asset->rumble13C0);
			reader.read_asset(ASSET_TYPE_RUMBLE, asset->rumble13C8);
			reader.read_asset(ASSET_TYPE_RUMBLE, asset->rumble13D0);
			reader.read_asset(ASSET_TYPE_RUMBLE, asset->rumble13D8);
			reader.read_asset(ASSET_TYPE_RUMBLE, asset->rumble13E0);
			reader.read_asset(ASSET_TYPE_RUMBLE, asset->rumble13E8);
			reader.read_asset(ASSET_TYPE_TRACER, asset->tracer13F0);
			reader.read_asset(ASSET_TYPE_TRACER, asset->tracer13F8);
			reader.read_asset(ASSET_TYPE_TRACER, asset->tracer1400);
			reader.read_asset(ASSET_TYPE_LASER, asset->laser1408);
			reader.read_asset(ASSET_TYPE_LASER, asset->laser1410);
			reader.read_asset(ASSET_TYPE_FLAMETABLE, asset->flameTable1438);
			reader.read_asset(ASSET_TYPE_FLAMETABLE, asset->flameTable1440);
			reader.read_asset(ASSET_TYPE_BEAM, asset->beam1448);
			reader.read_asset(ASSET_TYPE_BEAM, asset->beam1450);
			reader.read_asset(ASSET_TYPE_BEAM, asset->beam1458);
			reader.read_asset(ASSET_TYPE_BEAM, asset->beam1460);
			reader.read_asset(ASSET_TYPE_FX, asset->fx1468);
			reader.read_asset(ASSET_TYPE_FX, asset->fx1470);
			for (auto& entry : asset->fx1478)
			{
				reader.read_asset(ASSET_TYPE_FX, entry);
			}
			reader.read_asset(ASSET_TYPE_FX, asset->fx14D0);
			reader.read_asset(ASSET_TYPE_FX, asset->fx14D8);
			reader.read_asset(ASSET_TYPE_FX, asset->fx14E0);
			reader.read_asset(ASSET_TYPE_FX, asset->fx14E8);
			reader.read_asset(ASSET_TYPE_FX, asset->fx14F0);
			reader.read_asset(ASSET_TYPE_FX, asset->fx14F8);
			reader.read_asset(ASSET_TYPE_FX, asset->fx1500);
			reader.read_string(asset->string1508);
			reader.read_asset(ASSET_TYPE_WEAPON_CAMO, asset->camo1510);
			reader.read_asset(ASSET_TYPE_FX, asset->fx1518);
			reader.read_asset(ASSET_TYPE_IMPACT_FX, asset->impactFx1520);
			reader.read_asset(ASSET_TYPE_IMPACT_FX, asset->impactFx1528);
			reader.read_asset(ASSET_TYPE_IMPACT_FX, asset->impactFx1530);
			reader.read_asset(ASSET_TYPE_IMPACT_FX, asset->impactFx1538);
			reader.read_asset(ASSET_TYPE_IMPACT_SOUND, asset->impactSound1540);
			reader.read_asset(ASSET_TYPE_IMPACT_SOUND, asset->impactSound1548);
			reader.read_asset(ASSET_TYPE_IMPACT_SOUND, asset->impactSound1550);
			reader.read_asset(ASSET_TYPE_IMPACT_SOUND, asset->impactSound1558);
			reader.read_string(asset->string1568);
			reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->bundle1578);
			reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->bundle1580);
			reader.read_string(asset->string1588);
			reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->bundle15E8);
		}
	}

	void xmodel_alias::read(auto& reader, XModelAlias* asset)
	{
		reader.read_string(asset->name);
		read_models(reader, asset->models, 50);
	}

	void destructibledef::read(auto& reader, DestructibleDef* asset)
	{
		reader.read_string(asset->name);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->model);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknown10);

		if (const auto pieces = reader.read_array(asset->pieces, 7, asset->pieceCount))
		{
			for (auto i = 0u; i < asset->pieceCount; i++)
			{
				auto& piece = pieces[i];
				for (auto& stage : piece.stages)
				{
					read_destructible_stage(reader, stage);
				}

				reader.read_asset(ASSET_TYPE_PHYSCONSTRAINTS, piece.physConstraints);
				reader.read_string(piece.damageSound);
				reader.read_asset(ASSET_TYPE_FX, piece.burnEffect);
				reader.read_string(piece.burnSound);
				reader.read_script_string(piece.label);
			}
		}
	}

	void character::read(auto& reader, Character* asset)
	{
		reader.read_string(asset->name);
		for (auto& bundle : asset->bundles)
		{
			reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, bundle);
		}

		read_model_pair(reader, asset->pair60);
		read_model_pair(reader, asset->pair70);
		reader.read_asset(ASSET_TYPE_XMODELALIAS, asset->alias80);
		read_model_pair(reader, asset->pair88);
		read_model_pair(reader, asset->pair98);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->modelA8);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->modelB0);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->modelB8);
		reader.read_asset(ASSET_TYPE_XMODELALIAS, asset->aliasC0);
		for (auto& pair : asset->pairsC8)
		{
			read_model_pair(reader, pair);
		}

		for (auto& entry : asset->models148)
		{
			reader.read_asset(ASSET_TYPE_XMODEL, entry.model);
		}

		reader.read_string(asset->string258);
		reader.read_string(asset->string260);
	}

	void aimtable::read(auto& reader, AimTable* asset)
	{
		reader.read_string(asset->name);
		reader.read_script_string(asset->unknown8);
		for (auto& entry : asset->entries)
		{
			reader.read_string(entry.string);
			reader.read_script_string(entry.unknown8);
		}
	}

	void anim_selector_table_set::read(auto& reader, AnimSelectorTableSet* asset)
	{
		reader.read_string(asset->name);
		const auto tables = reader.read_array(asset->tables, 7, asset->tableCount);
		if (!tables)
		{
			return;
		}

		for (auto i = 0u; i < asset->tableCount; i++)
		{
			auto& table = tables[i];
			reader.read_script_string(table.name);

			if (const auto columns = reader.read_array(table.columns, 3, table.columnCount))
			{
				for (auto c = 0u; c < table.columnCount; c++)
				{
					reader.read_script_string(columns[c].unknown0);
					reader.read_script_string(columns[c].unknown4);
				}
			}

			if (const auto rows = reader.read_array(table.rows, 7, table.rowCount))
			{
				for (auto r = 0u; r < table.rowCount; r++)
				{
					if (const auto values = reader.read_array(rows[r].values, 3, rows[r].valueCount))
					{
						for (auto v = 0u; v < rows[r].valueCount; v++)
						{
							reader.read_script_string(values[v].unknown0);
						}
					}
				}
			}
		}
	}

	void anim_mapping_table::read(auto& reader, AnimMappingTable* asset)
	{
		reader.read_string(asset->name);
		if (const auto entries = reader.read_array(asset->entries, 7, asset->entryCount))
		{
			for (auto i = 0u; i < asset->entryCount; i++)
			{
				reader.read_script_string(entries[i].name);
				reader.read_script_string_array(entries[i].animNames, entries[i].animCount);
			}
		}
	}

	void anim_state_machine::read(auto& reader, AnimStateMachine* asset)
	{
		reader.read_string(asset->name);
		if (const auto entries = reader.read_array(asset->unknown8, 7, asset->unknown8Count))
		{
			for (auto i = 0u; i < asset->unknown8Count; i++)
			{
				reader.read_script_string(entries[i].name);
				reader.read_array(entries[i].values, 3, entries[i].valueCount);
			}
		}

		if (const auto states = reader.read_array(asset->states, 7, asset->stateCount))
		{
			for (auto i = 0u; i < asset->stateCount; i++)
			{
				read_anim_state(reader, states[i]);
			}
		}

		if (const auto transitions = reader.read_array(asset->transitions, 3, asset->transitionCount))
		{
			for (auto i = 0u; i < asset->transitionCount; i++)
			{
				reader.read_script_string(transitions[i].name);
				reader.read_script_string(transitions[i].unknown4);
				reader.read_script_strings(transitions[i].unknown14, 7);
			}
		}
	}

	void behavior_state_machine::read(auto& reader, BehaviorStateMachine* asset)
	{
		reader.read_string(asset->name);
		if (const auto states = reader.read_array(asset->states, 7, asset->stateCount))
		{
			for (auto i = 0u; i < asset->stateCount; i++)
			{
				read_behavior_state(reader, states[i]);
			}
		}

		if (const auto state = reader.read_single(asset->unknown18, 7))
		{
			read_behavior_state(reader, *state);
		}
	}

	void behavior_tree::read(auto& reader, BehaviorTree* asset)
	{
		reader.read_string(asset->name);
		if (const auto nodes = reader.read_array(asset->nodes, 7, asset->nodeCount))
		{
			for (auto i = 0u; i < asset->nodeCount; i++)
			{
				auto& node = nodes[i];
				reader.read_script_string(node.name);
				reader.read_array(node.values, 3, node.valueCount);
				reader.read_asset(ASSET_TYPE_BEHAVIORSTATEMACHINE, node.stateMachine);
				reader.read_script_strings(node.unknown28, 6);
			}
		}

		reader.read_array(asset->unknown18, 3, asset->unknown18Count);
	}

	void aitype::read(auto& reader, AIType* asset)
	{
		reader.read_string(asset->name);
		reader.read_string(asset->string8);
		reader.read_string(asset->string10);
		reader.read_script_strings(asset->unknown20, asset->unknown20Count);
		reader.read_script_string(asset->unknown34);
		reader.read_script_strings(asset->unknown158, 100);
		reader.read_script_strings(asset->unknown2E8, 4);
		reader.read_script_string(asset->unknown2FC);
		reader.read_script_string(asset->unknown31C);
		reader.read_script_string(asset->unknown320);
		reader.read_script_string(asset->unknown328);
		reader.read_script_string(asset->unknown32C);
		reader.read_asset(ASSET_TYPE_FOOTSTEP_TABLE, asset->footstepTable);
		reader.read_asset(ASSET_TYPE_SURFACEFX_TABLE, asset->surfaceFxTable);
		reader.read_script_string(asset->unknown3C0);
		for (auto i = 0u; i < asset->characterCount; i++)
		{
			reader.read_asset(ASSET_TYPE_CHARACTER, asset->characters[i]);
		}

		reader.read_asset(ASSET_TYPE_BEHAVIORTREE, asset->behaviorTree);
		reader.read_asset(ASSET_TYPE_ANIMSTATEMACHINE, asset->animStateMachine);
		reader.read_asset(ASSET_TYPE_ANIMSELECTORTABLESET, asset->animSelectorTableSet);
		for (auto& table : asset->animMappingTables)
		{
			reader.read_asset(ASSET_TYPE_ANIMMAPPINGTABLE, table);
		}

		reader.read_asset(ASSET_TYPE_AIMTABLE, asset->aimTable);
		reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->bundle540);
		for (auto& bundle : asset->bundles548)
		{
			reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, bundle);
		}

		reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->bundle570);
		reader.read_script_string(asset->unknown578);
		reader.read_script_string(asset->unknown57C);
		reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->bundle580);
		reader.read_script_strings(asset->unknown588, 128);
		reader.read_script_strings(asset->unknown78C, 32);
		reader.read_script_string(asset->unknown810);
		reader.read_string(asset->string818);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->image);
		reader.read_script_strings(asset->unknown828.names, 64);
	}

	void attachment_cosmetic_variant::read(auto& reader, AttachmentCosmeticVariant* asset)
	{
		reader.read_string(asset->name);
		if (const auto variants = reader.read_array(asset->variants, 7, asset->variantCount))
		{
			for (auto i = 0u; i < asset->variantCount; i++)
			{
				auto& variant = variants[i];
				for (auto& model : variant.models)
				{
					read_cosmetic_model(reader, model);
				}

				for (auto& model : variant.models60)
				{
					read_cosmetic_model(reader, model);
				}

				reader.read_string(variant.stringC0);
				reader.read_string(variant.stringC8);
				reader.read_string(variant.stringD0);
				reader.read_asset(ASSET_TYPE_IMAGE, variant.image);
			}
		}
	}

	void navmesh::read(auto& reader, NavMeshData* asset)
	{
		reader.read_string(asset->name);
		for (auto& blob : asset->blobs)
		{
			read_nav_data(reader, blob);
		}
	}

	void navvolume::read(auto& reader, NavVolume* asset)
	{
		reader.read_string(asset->name);
		for (auto& blob : asset->data)
		{
			read_nav_data(reader, blob);
		}
	}

	void shared_weapon_sounds::read(auto& reader, SharedWeaponSounds* asset)
	{
		reader.read_string(asset->name);
		reader.read_asset(ASSET_TYPE_SURFACESOUNDDEF, asset->surfaceSound8);
		reader.read_asset(ASSET_TYPE_SURFACESOUNDDEF, asset->surfaceSound10);
		for (auto& impacts : asset->impacts)
		{
			reader.read_asset(ASSET_TYPE_ENTITYSOUNDIMPACTS, impacts);
		}
	}

	void tagfx::read(auto& reader, TagFxSet* asset)
	{
		reader.read_string(asset->name);
		if (const auto entries = reader.read_array(asset->entries, 7, asset->entryCount))
		{
			for (auto i = 0u; i < asset->entryCount; i++)
			{
				auto& entry = entries[i];
				reader.read_asset(ASSET_TYPE_FX, entry.fx0);
				for (auto& fx : entry.fx8)
				{
					reader.read_asset(ASSET_TYPE_FX, fx);
				}
				reader.read_script_string(entry.scr60);
			}
		}
	}

	void attachment::read(auto& reader, WeaponAttachment* asset)
	{
		reader.read_string(asset->name);
		reader.read_string(asset->string8);
		reader.read_string(asset->string1D8);
	}

	void attachment_unique::read(auto& reader, WeaponAttachmentUnique* asset)
	{
		reader.read_string(asset->name);
		reader.read_string(asset->string8);
		reader.read_string(asset->string10);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->image18);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->image20);
		reader.read_string(asset->string40);
		reader.read_string(asset->string50);
		reader.read_script_string_array(asset->scr60, 32);
		for (auto& cosmetic : asset->cosmetics)
		{
			read_attachment_unique_cosmetic(reader, cosmetic);
		}
		reader.read_asset_array(ASSET_TYPE_XMODEL, asset->models248, 5);
		reader.read_asset_array(ASSET_TYPE_XMODEL, asset->models250, 5);
		if (const auto strings = reader.read_array(asset->strings258, 7, 5))
		{
			for (auto i = 0; i < 5; i++)
			{
				reader.read_string(strings[i]);
			}
		}
		if (const auto strings = reader.read_array(asset->strings260, 7, 5))
		{
			for (auto i = 0; i < 5; i++)
			{
				reader.read_string(strings[i]);
			}
		}
		reader.read_asset(ASSET_TYPE_WEAPON_CAMO, asset->camo358);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->image380);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->image388);
		if (const auto strings = reader.read_array(asset->strings3B8, 7, 197))
		{
			for (auto i = 0; i < 197; i++)
			{
				reader.read_string(strings[i]);
			}
		}
		reader.read_stream(asset->unknown3E0, 3, 0x54);
		reader.read_string(asset->string420);
		reader.read_string(asset->string428);
		reader.read_string(asset->string430);
		reader.read_string(asset->string438);
		reader.read_string(asset->string440);
		reader.read_string(asset->string448);
		reader.read_string(asset->string450);
		reader.read_string(asset->string458);
		reader.read_string(asset->string460);
		reader.read_string(asset->string468);
		reader.read_string(asset->string470);
		reader.read_string(asset->string478);
		reader.read_string(asset->string480);
		reader.read_string(asset->string488);
		reader.read_string(asset->string490);
		reader.read_string(asset->string498);
		reader.read_string(asset->string4A0);
		reader.read_string(asset->string4A8);
		reader.read_string(asset->string4B0);
		reader.read_string(asset->string4B8);
		reader.read_string(asset->string500);
		reader.read_string(asset->string508);
		reader.read_string(asset->string510);
		reader.read_string(asset->string518);
		reader.read_string(asset->string4C0);
		reader.read_string(asset->string4C8);
		reader.read_string(asset->string4D0);
		reader.read_string(asset->string4D8);
		reader.read_string(asset->string4E0);
		reader.read_string(asset->string4E8);
		reader.read_string(asset->string4F0);
		reader.read_string(asset->string4F8);
		reader.read_asset(ASSET_TYPE_FX, asset->fx528);
		reader.read_asset(ASSET_TYPE_FX, asset->fx530);
		reader.read_asset(ASSET_TYPE_TRACER, asset->tracer550);
		reader.read_asset(ASSET_TYPE_TRACER, asset->tracer558);
		reader.read_asset(ASSET_TYPE_LASER, asset->laser560);
		reader.read_asset(ASSET_TYPE_LASER, asset->laser568);
	}

	void weapon::read(auto& reader, WeaponVariantDef* asset)
	{
		reader.read_string(asset->name);
		reader.read_string(asset->string8);
		if (const auto def = reader.read_single(asset->weapDef, 7))
		{
			read_weapon_def(reader, def);
		}
		reader.read_string(asset->string20);
		reader.read_string(asset->string28);
		reader.read_string(asset->string30);
		reader.read_asset_array(ASSET_TYPE_ATTACHMENT, asset->attachments38, 64);
		reader.read_asset_array(ASSET_TYPE_ATTACHMENT_UNIQUE, asset->attachmentUniques40, 128);
		if (const auto strings = reader.read_array(asset->strings48, 7, 197))
		{
			for (auto i = 0; i < 197; i++)
			{
				reader.read_string(strings[i]);
			}
		}
		reader.read_script_string_array(asset->scr50, 32);
		reader.read_asset_array(ASSET_TYPE_XMODEL, asset->models58, 5);
		reader.read_asset_array(ASSET_TYPE_XMODEL, asset->models60, 5);
		if (const auto strings = reader.read_array(asset->strings68, 7, 5))
		{
			for (auto i = 0; i < 5; i++)
			{
				reader.read_string(strings[i]);
			}
		}
		if (const auto strings = reader.read_array(asset->strings70, 7, 5))
		{
			for (auto i = 0; i < 5; i++)
			{
				reader.read_string(strings[i]);
			}
		}
		reader.read_string(asset->string1D0);
		reader.read_string(asset->string1D8);
		reader.read_string(asset->string1E8);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->image288);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->image290);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->image298);
	}
}

namespace zonetool::t7
{
	template void xmodel_alias::read(zone_reader&, XModelAlias*);
	template void xmodel_alias::read(zone_script_writer&, XModelAlias*);
	template void destructibledef::read(zone_reader&, DestructibleDef*);
	template void destructibledef::read(zone_script_writer&, DestructibleDef*);
	template void character::read(zone_reader&, Character*);
	template void character::read(zone_script_writer&, Character*);
	template void aimtable::read(zone_reader&, AimTable*);
	template void aimtable::read(zone_script_writer&, AimTable*);
	template void anim_selector_table_set::read(zone_reader&, AnimSelectorTableSet*);
	template void anim_selector_table_set::read(zone_script_writer&, AnimSelectorTableSet*);
	template void anim_mapping_table::read(zone_reader&, AnimMappingTable*);
	template void anim_mapping_table::read(zone_script_writer&, AnimMappingTable*);
	template void anim_state_machine::read(zone_reader&, AnimStateMachine*);
	template void anim_state_machine::read(zone_script_writer&, AnimStateMachine*);
	template void behavior_state_machine::read(zone_reader&, BehaviorStateMachine*);
	template void behavior_state_machine::read(zone_script_writer&, BehaviorStateMachine*);
	template void behavior_tree::read(zone_reader&, BehaviorTree*);
	template void behavior_tree::read(zone_script_writer&, BehaviorTree*);
	template void aitype::read(zone_reader&, AIType*);
	template void aitype::read(zone_script_writer&, AIType*);
	template void attachment_cosmetic_variant::read(zone_reader&, AttachmentCosmeticVariant*);
	template void attachment_cosmetic_variant::read(zone_script_writer&, AttachmentCosmeticVariant*);
	template void navmesh::read(zone_reader&, NavMeshData*);
	template void navmesh::read(zone_script_writer&, NavMeshData*);
	template void navvolume::read(zone_reader&, NavVolume*);
	template void navvolume::read(zone_script_writer&, NavVolume*);
	template void shared_weapon_sounds::read(zone_reader&, SharedWeaponSounds*);
	template void shared_weapon_sounds::read(zone_script_writer&, SharedWeaponSounds*);
	template void tagfx::read(zone_reader&, TagFxSet*);
	template void tagfx::read(zone_script_writer&, TagFxSet*);
	template void attachment::read(zone_reader&, WeaponAttachment*);
	template void attachment::read(zone_script_writer&, WeaponAttachment*);
	template void attachment_unique::read(zone_reader&, WeaponAttachmentUnique*);
	template void attachment_unique::read(zone_script_writer&, WeaponAttachmentUnique*);
	template void weapon::read(zone_reader&, WeaponVariantDef*);
	template void weapon::read(zone_script_writer&, WeaponVariantDef*);
}
