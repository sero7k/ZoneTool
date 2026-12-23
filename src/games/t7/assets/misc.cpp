#include <std_include.hpp>
#include "misc.hpp"

namespace zonetool::t7
{
	namespace
	{
		void read_notify(auto& reader, XAnimNotifyInfo*& field, const std::uint8_t count)
		{
			if (const auto notify = reader.read_array(field, 3, count))
			{
				for (auto i = 0; i < count; i++)
				{
					reader.read_script_string(notify[i].type);
					reader.read_script_string(notify[i].param1);
					reader.read_script_string(notify[i].param2);
				}
			}
		}

		void read_camo_material_sets(auto& reader, WeaponCamoMaterialSet*& field, const std::uint32_t count)
		{
			const auto material_sets = reader.read_array(field, 7, count);
			if (!material_sets)
			{
				return;
			}

			for (auto i = 0u; i < count; i++)
			{
				auto& material_set = material_sets[i];
				if (const auto base_materials = reader.read_array(material_set.baseMaterials, 7, material_set.baseMaterialCount))
				{
					for (auto j = 0u; j < material_set.baseMaterialCount; j++)
					{
						reader.read_asset(ASSET_TYPE_MATERIAL, base_materials[j].material);
						reader.read_asset(ASSET_TYPE_IMAGE, base_materials[j].image);
					}
				}

				for (auto& material : material_set.materials)
				{
					reader.read_asset(ASSET_TYPE_MATERIAL, material.material);
					reader.read_asset(ASSET_TYPE_IMAGE, material.image);
				}
			}
		}

		void read_bundle_kvps(auto& reader, ScriptBundleKVP*& field, const std::uint32_t count)
		{
			const auto kvps = reader.read_array(field, 7, count);
			if (!kvps)
			{
				return;
			}

			for (auto i = 0u; i < count; i++)
			{
				auto& kvp = kvps[i];
				reader.read_script_string(kvp.key);
				reader.read_script_string(kvp.value);
				if (!kvp.value)
				{
					continue;
				}

				switch (kvp.type)
				{
				case SCRIPTBUNDLE_VALUE_IMAGE:
					reader.read_asset(ASSET_TYPE_IMAGE, kvp.asset.image);
					break;
				case SCRIPTBUNDLE_VALUE_XANIM:
				case SCRIPTBUNDLE_VALUE_XANIM_2:
					reader.read_asset(ASSET_TYPE_XANIMPARTS, kvp.asset.anim);
					break;
				case SCRIPTBUNDLE_VALUE_XCAM:
					reader.read_asset(ASSET_TYPE_XCAM, kvp.asset.xcam);
					break;
				case SCRIPTBUNDLE_VALUE_XMODEL:
					reader.read_asset(ASSET_TYPE_XMODEL, kvp.asset.model);
					break;
				case SCRIPTBUNDLE_VALUE_SURFACEFX_TABLE:
					reader.read_asset(ASSET_TYPE_SURFACEFX_TABLE, kvp.asset.surfaceFx);
					break;
				default:
					break;
				}
			}
		}

		void read_glass_def(auto& reader, GlassDef*& field)
		{
			if (const auto def = reader.read_single(field, 7))
			{
				reader.read_string(def->name);
				reader.read_asset(ASSET_TYPE_MATERIAL, def->material);
				reader.read_asset(ASSET_TYPE_MATERIAL, def->materialCracked);
				reader.read_asset(ASSET_TYPE_MATERIAL, def->materialShard);
				reader.read_string(def->crackSound);
				reader.read_string(def->shatterSound);
				reader.read_string(def->string50);
				reader.read_asset(ASSET_TYPE_FX, def->fx58);
				reader.read_asset(ASSET_TYPE_FX, def->fx60);
			}
		}

		void read_customization_options(auto& reader, CustomizationOption*& field, const std::uint32_t count)
		{
			const auto options = reader.read_array(field, 7, count);
			if (!options)
			{
				return;
			}

			for (auto i = 0u; i < count; i++)
			{
				auto& option = options[i];
				reader.read_string(option.name);
				reader.read_string(option.unknown8);
				reader.read_asset(ASSET_TYPE_IMAGE, option.image);
				for (auto& model : option.models)
				{
					reader.read_asset(ASSET_TYPE_XMODEL, model);
				}
				if (const auto color_sets = reader.read_array(option.colorSets, 7, option.colorSetCount))
				{
					for (auto j = 0u; j < option.colorSetCount; j++)
					{
						reader.read_asset_array(ASSET_TYPE_CUSTOMIZATION_TABLE_COLOR, color_sets[j].colors, color_sets[j].colorCount);
					}
				}
				reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, option.scriptBundle);
				reader.read_asset(ASSET_TYPE_PLAYERFX, option.playerFx);
				read_bundle_kvps(reader, option.kvps, option.kvpCount);
			}
		}
	}

	void xcam::read(auto& reader, XCam* asset)
	{
		reader.read_string(asset->name);
		reader.read_string(asset->unknown8);

		if (const auto entry = reader.read_single(asset->unknown48, 7))
		{
			reader.read_script_string(entry->name);
			reader.read_stream(entry->data, 3, 0x1C, entry->count);
		}

		if (const auto entries = reader.read_array(asset->unknown50, 7, asset->unknown50Count))
		{
			for (auto i = 0u; i < asset->unknown50Count; i++)
			{
				reader.read_script_string(entries[i].name);
				reader.read_stream(entries[i].data, 3, 0x30, entries[i].count);
			}
		}

		reader.read_stream(asset->unknown58, 3, 0x10, asset->unknown58Count);

		if (const auto entries = reader.read_array(asset->unknown60, 3, asset->unknown60Count))
		{
			for (auto i = 0u; i < asset->unknown60Count; i++)
			{
				reader.read_script_string(entries[i].name);
			}
		}

		read_notify(reader, asset->notify, asset->notifyCount);
		read_notify(reader, asset->notify78, asset->notify78Count);
		read_notify(reader, asset->notify88, asset->notify88Count);
	}

	void stringtable::read(auto& reader, StringTable* asset)
	{
		reader.read_string(asset->name);
		const auto count = asset->columnCount * asset->rowCount;
		if (const auto values = reader.read_array(asset->values, 7, count))
		{
			for (auto i = 0; i < count; i++)
			{
				reader.read_string(values[i].string);
			}
		}

		reader.read_array(asset->cellIndex, 1, count);
	}

	void bitfield::read(auto& reader, BitField* asset)
	{
		reader.read_string(asset->name);
		reader.read_array(asset->bits, 7, asset->rowCount * asset->columnCount);
	}

	void shellshock::read(auto& reader, ShellshockParams* asset)
	{
		reader.read_string(asset->name);
		reader.read_string(asset->unknown40);
		reader.read_string(asset->unknown48);
		reader.read_string(asset->unknown90);
	}

	void vehicle_sound_def::read(auto& reader, VehicleSoundDef* asset)
	{
		reader.read_string(asset->name);
		for (auto& sound : asset->engine.unknown50)
		{
			reader.read_string(sound.name);
		}
		for (auto& sound : asset->engine.unknown118)
		{
			reader.read_string(sound.name);
		}
		reader.read_string(asset->engine.unknown268);
		reader.read_string(asset->engine.unknown288);
		reader.read_string(asset->engine.unknown2A8);
		reader.read_string(asset->unknown2C8);
		for (auto& entry : asset->unknown2E0)
		{
			reader.read_string(entry.name);
		}
		for (auto& sound : asset->unknown6A0)
		{
			reader.read_string(sound.name);
		}
		for (auto& surface : asset->unknown9C0)
		{
			reader.read_string(surface.name);
			if (const auto sound = reader.read_single(surface.unknown8, 7))
			{
				reader.read_string(sound->name);
			}
			reader.read_string(surface.unknown10);
			reader.read_string(surface.unknown20);
			reader.read_script_string(surface.unknown28);
		}
		for (auto& ref : asset->unknownD80)
		{
			reader.read_string(ref.name);
		}
	}

	void vehicle_fx_def::read(auto& reader, VehicleFxDef* asset)
	{
		reader.read_string(asset->name);
		reader.read_string(asset->unknown8);
		for (auto* effects : { asset->unknown18, asset->unknown158, asset->unknown298 })
		{
			for (auto i = 0; i < 0x28; i++)
			{
				reader.read_asset(ASSET_TYPE_FX, effects[i]);
			}
		}
	}

	void rumble::read(auto& reader, RumbleInfo* asset)
	{
		reader.read_string(asset->name);
		if (const auto graph = reader.read_single(asset->unknown10, 7))
		{
			reader.read_string(graph->name);
		}
		if (const auto graph = reader.read_single(asset->unknown18, 7))
		{
			reader.read_string(graph->name);
		}
		reader.read_script_string(asset->unknown3C);
	}

	void vehicledef::read(auto& reader, VehicleDef* asset)
	{
		reader.read_string(asset->name);
		reader.read_script_string(asset->unknownC);
		reader.read_script_string(asset->unknown10);
		reader.read_script_string(asset->unknown14);
		reader.read_script_string(asset->unknown18);
		reader.read_script_string(asset->unknownC0);
		reader.read_string(asset->unknown220);
		for (auto& value : asset->unknown258)
		{
			reader.read_string(value);
		}
		for (auto& value : asset->unknown340)
		{
			reader.read_string(value);
		}
		for (auto& value : asset->unknown398)
		{
			reader.read_string(value);
		}
		reader.read_string(asset->unknown3C0);
		reader.read_asset(ASSET_TYPE_VEHICLESOUNDDEF, asset->soundDef);
		reader.read_string(asset->unknown3E0);
		reader.read_script_strings(asset->unknown3FC, 4);
		reader.read_script_strings(asset->unknown40C, 4);
		reader.read_script_string(asset->unknown45C);
		reader.read_script_strings(asset->unknown460, 4);
		for (auto& value : asset->unknown470)
		{
			reader.read_asset(ASSET_TYPE_XMODEL, value);
		}
		reader.read_script_strings(asset->unknown490, 4);
		for (auto& value : asset->unknown4A0)
		{
			reader.read_asset(ASSET_TYPE_XMODEL, value);
		}
		reader.read_script_strings(asset->unknown4C0, 4);
		reader.read_script_strings(asset->unknown4D4, 4);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknown508);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknown510);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknown518);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->unknown520);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown530);
		reader.read_script_string(asset->unknown538);
		reader.read_script_string(asset->unknown53C);
		reader.read_asset(ASSET_TYPE_VEHICLEFXDEF, asset->fxDef);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown548);
		reader.read_script_string(asset->unknown550);
		reader.read_string(asset->unknown558);
		for (auto& value : asset->unknown560)
		{
			reader.read_asset(ASSET_TYPE_FX, value);
		}
		reader.read_script_strings(asset->unknown580, 4);
		reader.read_string(asset->unknown5A0);
		reader.read_string(asset->unknown5B8);
		reader.read_string(asset->unknown600);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown608);
		reader.read_script_string(asset->unknown610);
		reader.read_string(asset->unknown618);
		reader.read_string(asset->unknown628);
		reader.read_string(asset->unknown638);
		reader.read_string(asset->unknown648);
		reader.read_string(asset->unknown658);
		reader.read_string(asset->unknown668);
		reader.read_string(asset->unknown678);
		reader.read_string(asset->unknown688);
		reader.read_string(asset->unknown698);
		reader.read_string(asset->unknown6A8);
		reader.read_string(asset->unknown6B8);
		reader.read_string(asset->unknown6C8);
		reader.read_string(asset->unknown6D8);
		reader.read_asset(ASSET_TYPE_RUMBLE, asset->unknown708);
		reader.read_asset(ASSET_TYPE_RUMBLE, asset->unknown718);
		reader.read_asset(ASSET_TYPE_RUMBLE, asset->unknown720);
		reader.read_string(asset->unknown850.unknownB8);
		reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->unknown9D8);
		reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->unknown9E0);
		reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->unknown9E8);
		reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, asset->unknown9F0);
		reader.read_asset(ASSET_TYPE_ANIMSTATEMACHINE, asset->animStateMachine);
		reader.read_asset(ASSET_TYPE_ANIMSELECTORTABLESET, asset->animSelectorTableSet);
		reader.read_asset(ASSET_TYPE_ANIMMAPPINGTABLE, asset->animMappingTable);
		reader.read_string(asset->unknownA60);
		reader.read_asset(ASSET_TYPE_SURFACESOUNDDEF, asset->surfaceSoundDef);
		reader.read_asset(ASSET_TYPE_SURFACEFX_TABLE, asset->surfaceFxTable);
		reader.read_asset(ASSET_TYPE_DESTRUCTIBLEDEF, asset->destructibleDef);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknownA98);
	}

	void entity_fx_impacts::read(auto& reader, EntityFxImpacts* asset)
	{
		reader.read_string(asset->name);
		for (auto& impact : asset->impacts)
		{
			for (auto& fx : impact.fx)
			{
				reader.read_asset(ASSET_TYPE_FX, fx);
			}
		}
	}

	void scriptbundle_list::read(auto& reader, ScriptBundleList* asset)
	{
		reader.read_string(asset->name);
		reader.read_script_string(asset->unknownC);
		reader.read_asset_array(ASSET_TYPE_SCRIPTBUNDLE, asset->bundles, asset->bundleCount);
	}

	void objective::read(auto& reader, Objective* asset)
	{
		reader.read_string(asset->name);
		if (asset->type != 2 && asset->type != 3)
		{
			reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown30);
			reader.read_string(asset->unknown38);
		}
		reader.read_string(asset->unknown40);
		reader.read_string(asset->unknown48);
		reader.read_asset(ASSET_TYPE_IMAGE, asset->unknown50);
		reader.read_string(asset->unknown58);
		read_bundle_kvps(reader, asset->kvps, asset->kvpCount);
	}

	void objective_list::read(auto& reader, ObjectiveList* asset)
	{
		reader.read_string(asset->name);
		reader.read_asset_array(ASSET_TYPE_OBJECTIVE, asset->objectives, asset->objectiveCount);
	}

	void impact_fx::read(auto& reader, ImpactFx* asset)
	{
		reader.read_string(asset->name);
		reader.read_asset(ASSET_TYPE_SURFACEFX_TABLE, asset->surfaceFxTable);
		reader.read_asset(ASSET_TYPE_ENTITYFXIMPACTS, asset->entityFxImpacts);
	}

	void tracer::read(auto& reader, TracerDef* asset)
	{
		reader.read_string(asset->name);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->material);
	}

	void weapon_camo::read(auto& reader, WeaponCamo* asset)
	{
		reader.read_string(asset->name);
		const auto camo_sets = reader.read_array(asset->camoSets, 7, asset->camoSetCount);
		if (!camo_sets)
		{
			return;
		}

		for (auto i = 0u; i < asset->camoSetCount; i++)
		{
			read_camo_material_sets(reader, camo_sets[i].materialSets, camo_sets[i].materialSetCount);
		}
	}

	void medal::read(auto& reader, Medal* asset)
	{
		reader.read_string(asset->name);
		reader.read_string(asset->unknown8);
		for (auto& image : asset->images)
		{
			reader.read_asset(ASSET_TYPE_IMAGE, image);
		}
	}

	void medal_table::read(auto& reader, MedalTable* asset)
	{
		reader.read_string(asset->name);
		reader.read_asset_array(ASSET_TYPE_MEDAL, asset->medals, asset->medalCount);
	}

	void player_sounds::read(auto& reader, PlayerSounds* asset)
	{
		reader.read_string(asset->name);
		for (auto& sound : asset->unknown8)
		{
			reader.read_asset(ASSET_TYPE_SURFACESOUNDDEF, sound);
		}
		for (auto& sound : asset->unknown48)
		{
			reader.read_asset(ASSET_TYPE_SURFACESOUNDDEF, sound);
		}
		for (auto& sound : asset->unknown1D0)
		{
			reader.read_asset(ASSET_TYPE_SURFACESOUNDDEF, sound);
		}
		for (auto& sound : asset->unknown240)
		{
			reader.read_asset(ASSET_TYPE_SURFACESOUNDDEF, sound);
		}
		reader.read_asset(ASSET_TYPE_SURFACESOUNDDEF, asset->unknown270);
		for (auto& sound : asset->unknown3D8)
		{
			reader.read_asset(ASSET_TYPE_SURFACESOUNDDEF, sound);
		}
	}

	void laser::read(auto& reader, LaserDef* asset)
	{
		reader.read_string(asset->name);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->material);
		reader.read_asset(ASSET_TYPE_FX, asset->effect);
	}

	void player_fx::read(auto& reader, PlayerFx* asset)
	{
		reader.read_string(asset->name);
		reader.read_asset(ASSET_TYPE_FX, asset->unknown8);
		for (auto& table : asset->surfaceFxTables)
		{
			reader.read_asset(ASSET_TYPE_SURFACEFX_TABLE, table);
		}
		for (auto& effect : asset->unknown58)
		{
			reader.read_asset(ASSET_TYPE_FX, effect);
		}
	}

	void flame_table::read(auto& reader, FlameTable* asset)
	{
		reader.read_string(asset->name);
		for (auto& material : asset->materials)
		{
			reader.read_asset(ASSET_TYPE_MATERIAL, material);
		}
		for (auto& value : asset->unknown1F8)
		{
			reader.read_string(value);
		}
	}

	void customization_table_color::read(auto& reader, CustomizationTableColor* asset)
	{
		reader.read_string(asset->name);
		reader.read_string(asset->unknown8);
		read_camo_material_sets(reader, asset->materialSets, asset->materialSetCount);
	}

	void customization_table::read(auto& reader, CustomizationTable* asset)
	{
		reader.read_string(asset->name);
		if (const auto characters = reader.read_array(asset->characters, 7, asset->characterCount))
		{
			for (auto i = 0u; i < asset->characterCount; i++)
			{
				auto& character = characters[i];
				for (auto& value : character.unknown0)
				{
					reader.read_string(value);
				}
				reader.read_asset(ASSET_TYPE_SCRIPTBUNDLE, character.scriptBundle);
				reader.read_asset(ASSET_TYPE_IMAGE, character.unknown38);
				for (auto& value : character.unknown40)
				{
					reader.read_string(value);
				}
				reader.read_asset(ASSET_TYPE_IMAGE, character.unknown70);
				reader.read_asset(ASSET_TYPE_IMAGE, character.unknown78);
				for (auto& value : character.unknown80)
				{
					reader.read_string(value);
				}
				for (auto& value : character.unknown90)
				{
					reader.read_string(value);
				}
				reader.read_asset(ASSET_TYPE_IMAGE, character.unknownA0);
				read_customization_options(reader, character.unknownB0, character.unknownA8Count);
				read_customization_options(reader, character.unknownC0, character.unknownB8Count);
				reader.read_string(character.unknownD0);
				reader.read_asset(ASSET_TYPE_XCAM, character.xcam);
				reader.read_asset(ASSET_TYPE_XANIMPARTS, character.anim);
				reader.read_asset(ASSET_TYPE_XMODEL, character.unknownE8);
				read_bundle_kvps(reader, character.kvps, character.kvpCount);
				reader.read_asset(ASSET_TYPE_PLAYERSOUNDS, character.playerSounds);
				reader.read_asset(ASSET_TYPE_PLAYERFX, character.playerFx);
				for (auto& table : character.footstepTables)
				{
					reader.read_asset(ASSET_TYPE_FOOTSTEP_TABLE, table);
				}
				reader.read_asset(ASSET_TYPE_XMODEL, character.unknown138);
				reader.read_asset(ASSET_TYPE_XMODEL, character.unknown140);
				reader.read_string(character.unknown148);
				reader.read_string(character.unknown150);
				for (auto& value : character.unknown160)
				{
					reader.read_string(value);
				}
			}
		}

		if (const auto heads = reader.read_array(asset->heads, 7, asset->headCount))
		{
			for (auto i = 0u; i < asset->headCount; i++)
			{
				auto& head = heads[i];
				reader.read_string(head.name);
				reader.read_string(head.unknown8);
				reader.read_asset(ASSET_TYPE_IMAGE, head.image);
				reader.read_asset(ASSET_TYPE_XMODEL, head.model);
				read_bundle_kvps(reader, head.kvps, head.kvpCount);
			}
		}
	}

	void customization_table_fe_images::read(auto& reader, CustomizationTableFeImages* asset)
	{
		reader.read_string(asset->name);
		if (const auto sets = reader.read_array(asset->imageSets, 7, asset->imageSetCount))
		{
			for (auto i = 0u; i < asset->imageSetCount; i++)
			{
				for (auto& image : sets[i].unknown0)
				{
					reader.read_asset(ASSET_TYPE_IMAGE, image);
				}
				for (auto& image : sets[i].unknown30)
				{
					reader.read_asset(ASSET_TYPE_IMAGE, image);
				}
				for (auto& image : sets[i].unknown40)
				{
					reader.read_asset(ASSET_TYPE_IMAGE, image);
				}
				for (auto& image : sets[i].unknown50)
				{
					reader.read_asset(ASSET_TYPE_IMAGE, image);
				}
			}
		}
	}

	void beam::read(auto& reader, BeamDef* asset)
	{
		reader.read_string(asset->name);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown8);
		reader.read_asset(ASSET_TYPE_MATERIAL, asset->unknown10);
		for (auto& effect : asset->effects)
		{
			reader.read_asset(ASSET_TYPE_FX, effect);
		}
		reader.read_string(asset->unknown298);
		reader.read_string(asset->unknown2A0);
	}

	void map_table::read(auto& reader, MapTable* asset)
	{
		reader.read_string(asset->name);
		if (const auto entries = reader.read_array(asset->entries, 7, asset->entryCount))
		{
			for (auto i = 0u; i < asset->entryCount; i++)
			{
				auto& entry = entries[i];
				reader.read_string(entry.unknown0);
				reader.read_string(entry.unknown10[0]);
				reader.read_string(entry.unknown10[1]);
				reader.read_string(entry.unknown10[2]);
				reader.read_string(entry.unknown10[5]);
				reader.read_string(entry.unknown10[3]);
				reader.read_string(entry.unknown10[4]);
				reader.read_string(entry.unknown40[0]);
				reader.read_string(entry.unknown40[1]);
				reader.read_string(entry.unknown40[2]);
				reader.read_asset(ASSET_TYPE_IMAGE, entry.unknown58);
				reader.read_string(entry.unknown60);
				reader.read_asset(ASSET_TYPE_IMAGE, entry.unknown68);
				reader.read_asset(ASSET_TYPE_IMAGE, entry.unknown70);
				reader.read_string(entry.unknown80[0]);
				reader.read_string(entry.unknown80[1]);
				reader.read_string(entry.unknown80[2]);
				reader.read_asset(ASSET_TYPE_OBJECTIVE_LIST, entry.objectiveList);
				reader.read_string(entry.unknownA0);
				reader.read_asset(ASSET_TYPE_SCRIPTBUNDLELIST, entry.scriptBundleList);
				reader.read_string(entry.unknownB0);
				reader.read_string(entry.unknownC8);
				reader.read_asset(ASSET_TYPE_IMAGE, entry.unknownD0);
				read_bundle_kvps(reader, entry.kvps, entry.kvpCount);
			}
		}
	}

	void streamer_hint::read(auto& reader, StreamerHint* asset)
	{
		reader.read_string(asset->name);
		if (const auto names = reader.read_array(asset->names, 7, asset->nameCount))
		{
			for (auto i = 0u; i < asset->nameCount; i++)
			{
				reader.read_string(names[i].name);
			}
		}
		if (const auto entries = reader.read_array(asset->entries, 7, asset->entryCount))
		{
			for (auto i = 0u; i < asset->entryCount; i++)
			{
				auto& entry = entries[i];
				reader.read_array(entry.unknown18, 3, entry.unknown18Count);
				reader.read_array(entry.unknown28, 1, entry.unknown28Count);
				reader.read_array(entry.unknown38, 3, entry.unknown38Count);
			}
		}
	}

	void sound_patch::read(auto& reader, SoundPatch* asset)
	{
		reader.read_string(asset->name);
		reader.read_array(asset->elements, 3, asset->elementCount);
	}

	void loc_dmg_table::read(auto& reader, LocDmgTable* asset)
	{
		reader.read_string(asset->name);
	}

	void map_table_loading_images::read(auto& reader, MapTableLoadingImages* asset)
	{
		reader.read_string(asset->name);
		reader.read_asset_array(ASSET_TYPE_IMAGE, asset->images, asset->imageCount);
	}

	void bullet_penetration::read(auto& reader, BulletPenetrationTable* asset)
	{
		reader.read_string(asset->name);
	}

	void ddl::read_def(auto& reader, DDLDef* def)
	{
		for (; def; def = reader.read_single(def->next, 7))
		{
			reader.read_string(def->name);
			if (const auto structs = reader.read_array(def->structs, 7, def->structCount))
			{
				for (auto i = 0u; i < def->structCount; i++)
				{
					auto& ddl_struct = structs[i];
					reader.read_string(ddl_struct.name);
					if (const auto members = reader.read_array(ddl_struct.members, 7, ddl_struct.memberCount))
					{
						for (auto j = 0u; j < ddl_struct.memberCount; j++)
						{
							reader.read_string(members[j].name);
							reader.read_single(members[j].unknown10, 0);
						}
					}
					reader.read_array(ddl_struct.hashTableUpper.list, 3, ddl_struct.hashTableUpper.count);
					reader.read_array(ddl_struct.hashTableLower.list, 3, ddl_struct.hashTableLower.count);
				}
			}

			if (const auto enums = reader.read_array(def->enums, 7, def->enumCount))
			{
				for (auto i = 0u; i < def->enumCount; i++)
				{
					auto& ddl_enum = enums[i];
					reader.read_string(ddl_enum.name);
					if (const auto members = reader.read_array(ddl_enum.members, 7, ddl_enum.memberCount))
					{
						for (auto j = 0u; j < ddl_enum.memberCount; j++)
						{
							reader.read_string(members[j]);
						}
					}
					reader.read_array(ddl_enum.hashTable.list, 3, ddl_enum.hashTable.count);
				}
			}
		}
	}

	void ddl::read(auto& reader, DDLRoot* asset)
	{
		reader.read_string(asset->name);
		read_def(reader, reader.read_single(asset->ddlDef, 7));
	}

	void leaderboard::read(auto& reader, LeaderboardDef* asset)
	{
		reader.read_string(asset->name);
		if (const auto columns = reader.read_array(asset->columns, 7, asset->columnCount))
		{
			for (auto i = 0u; i < asset->columnCount; i++)
			{
				reader.read_string(columns[i].name);
				reader.read_string(columns[i].unknown18);
				reader.read_string(columns[i].unknown30);
			}
		}
	}

	void cg_media::read(auto& reader, CgMediaTable* asset)
	{
		reader.read_string(asset->name);
		for (auto& material : asset->materials8)
		{
			reader.read_asset(ASSET_TYPE_MATERIAL, material);
		}
		for (auto& image : asset->images220)
		{
			reader.read_asset(ASSET_TYPE_IMAGE, image);
		}
		for (auto& material : asset->materials238)
		{
			reader.read_asset(ASSET_TYPE_MATERIAL, material);
		}
		for (auto& image : asset->images248)
		{
			reader.read_asset(ASSET_TYPE_IMAGE, image);
		}
		for (auto& material : asset->materials258)
		{
			reader.read_asset(ASSET_TYPE_MATERIAL, material);
		}
		reader.read_asset(ASSET_TYPE_IMAGE, asset->image280);
		for (auto& material : asset->materials288)
		{
			reader.read_asset(ASSET_TYPE_MATERIAL, material);
		}
		reader.read_asset(ASSET_TYPE_SURFACEFX_TABLE, asset->surfaceFxTable);
		for (auto& effect : asset->effects)
		{
			reader.read_asset(ASSET_TYPE_FX, effect);
		}
	}

	void font_icon::read(auto& reader, FontIcon* asset)
	{
		reader.read_string(asset->name);
		if (const auto entries = reader.read_array(asset->entries, 7, asset->entryCount))
		{
			for (auto i = 0u; i < asset->entryCount; i++)
			{
				reader.read_string(entries[i].name);
				reader.read_asset(ASSET_TYPE_MATERIAL, entries[i].material);
			}
		}
		reader.read_array(asset->aliases, 3, asset->aliasCount);
	}

	void compute_shader_set::read(auto& reader, MaterialComputeShaderSet* asset)
	{
		reader.read_string(asset->name);
		const auto shaders = reader.read_array(asset->shaders, 7, asset->shaderCount);
		if (!shaders)
		{
			return;
		}

		for (auto i = 0u; i < asset->shaderCount; i++)
		{
			const auto shader = reader.read_single(shaders[i], 7);
			if (!shader)
			{
				continue;
			}

			reader.read_string(shader->name);
			reader.read_string(shader->unknown8);
			for (auto& stage : shader->stages)
			{
				reader.read_array(stage.program, 0, stage.programSize);
				if (const auto args = reader.read_array(stage.args, 7, stage.argCount))
				{
					for (auto j = 0u; j < stage.argCount; j++)
					{
						if (!args[j].type)
						{
							reader.read_single(args[j].u.literalConst, 3);
						}
					}
				}
			}
		}
	}

	void snd_driver_globals::read(auto& reader, SndDriverGlobals* asset)
	{
		reader.read_string(asset->name);
		reader.read_stream(asset->unknown10, 3, 0x9C, asset->unknown10Count);
		reader.read_stream(asset->unknown20, 3, 0x84, asset->unknown20Count);
		reader.read_stream(asset->unknown30, 3, 0x60, asset->unknown30Count);
		reader.read_stream(asset->unknown40, 3, 0x44, asset->unknown40Count);
		reader.read_stream(asset->unknown50, 3, 0x498, asset->unknown50Count);
		reader.read_stream(asset->unknown60, 3, 0x14C, asset->unknown60Count);
		reader.read_stream(asset->unknown70, 3, 0x84, asset->unknown70Count);
	}

	void structured_table::read(auto& reader, StructuredTable* asset)
	{
		reader.read_string(asset->name);
		const auto cell_count = asset->rowCount * asset->columnCount;
		if (const auto cells = reader.read_array(asset->cells, 7, cell_count))
		{
			for (auto i = 0u; i < cell_count; i++)
			{
				reader.read_string(cells[i].string);
			}
		}
		reader.read_array(asset->unknown20, 3, cell_count);
		if (const auto headers = reader.read_array(asset->headers, 7, asset->columnCount))
		{
			for (auto i = 0u; i < asset->columnCount; i++)
			{
				reader.read_string(headers[i].name);
			}
		}
		reader.read_array(asset->unknown30, 3, asset->columnCount);
	}

	void surfacefx_table::read(auto& reader, SurfaceFxTable* asset)
	{
		reader.read_string(asset->name);
		for (auto& fx : asset->fx)
		{
			reader.read_asset(ASSET_TYPE_FX, fx);
		}
	}

	void surfacesounddef::read(auto& reader, SurfaceSoundDef* asset)
	{
		reader.read_string(asset->name);
	}

	void footstep_table::read(auto& reader, FootstepTableDef* asset)
	{
		reader.read_string(asset->name);
		for (auto& sound : asset->sounds)
		{
			reader.read_asset(ASSET_TYPE_SURFACESOUNDDEF, sound);
		}
	}

	void entitysoundimpacts::read(auto& reader, EntitySoundImpacts* asset)
	{
		reader.read_string(asset->name);
	}

	void impact_sound::read(auto& reader, SoundsImpactTable* asset)
	{
		reader.read_string(asset->name);
		reader.read_asset(ASSET_TYPE_SURFACESOUNDDEF, asset->surfaceSound);
		reader.read_asset(ASSET_TYPE_ENTITYSOUNDIMPACTS, asset->entitySound10);
		reader.read_asset(ASSET_TYPE_ENTITYSOUNDIMPACTS, asset->entitySound18);
	}

	void zbarrier::read(auto& reader, ZBarrierDef* asset)
	{
		reader.read_string(asset->name);
		reader.read_script_string(asset->zombieTauntAnimState);
		reader.read_script_string(asset->zombieReachThroughAnimState);
		reader.read_asset(ASSET_TYPE_XMODEL, asset->collisionModel);
		for (auto& board : asset->boards)
		{
			reader.read_asset(ASSET_TYPE_XMODEL, board.boardModel);
			reader.read_asset(ASSET_TYPE_XMODEL, board.alternateBoardModel);
			reader.read_asset(ASSET_TYPE_XMODEL, board.upgradedBoardModel);
			reader.read_string(board.tearAnim);
			reader.read_string(board.boardAnim);
			for (auto& effect : board.repairFx)
			{
				reader.read_asset(ASSET_TYPE_FX, effect);
			}
			reader.read_script_string(board.zombieTearAnimState);
			reader.read_script_string(board.zombieTearAnimSubState);
		}
	}

	void scriptbundle::read(auto& reader, ScriptBundle* asset)
	{
		reader.read_string(asset->name);
		reader.read_script_string(asset->type);
		read_bundle_kvps(reader, asset->kvps, asset->kvpCount);

		if (const auto objects = reader.read_array(asset->objects, 7, asset->objectCount))
		{
			for (auto i = 0u; i < asset->objectCount; i++)
			{
				read_bundle_kvps(reader, objects[i].kvps, objects[i].kvpCount);
			}
		}
	}

	void glasses::read(auto& reader, Glasses* asset)
	{
		reader.read_string(asset->name);
		if (const auto glasses = reader.read_array(asset->glasses, 7, asset->glassCount))
		{
			for (auto i = 0u; i < asset->glassCount; i++)
			{
				read_glass_def(reader, glasses[i].def);
				reader.read_array(glasses[i].verts, 3, glasses[i].vertCount);
			}
		}

		reader.push_stream(XFILE_BLOCK_PHYSICAL);
		reader.read_array(asset->unknown18, 31, asset->unknown18Size);
		reader.pop_stream();

		reader.read_array(asset->unknown28, 31, asset->unknown28Size);
	}
}

namespace zonetool::t7
{
	template void xcam::read(zone_reader&, XCam*);
	template void xcam::read(zone_script_writer&, XCam*);
	template void stringtable::read(zone_reader&, StringTable*);
	template void stringtable::read(zone_script_writer&, StringTable*);
	template void bitfield::read(zone_reader&, BitField*);
	template void bitfield::read(zone_script_writer&, BitField*);
	template void shellshock::read(zone_reader&, ShellshockParams*);
	template void shellshock::read(zone_script_writer&, ShellshockParams*);
	template void vehicle_sound_def::read(zone_reader&, VehicleSoundDef*);
	template void vehicle_sound_def::read(zone_script_writer&, VehicleSoundDef*);
	template void vehicle_fx_def::read(zone_reader&, VehicleFxDef*);
	template void vehicle_fx_def::read(zone_script_writer&, VehicleFxDef*);
	template void rumble::read(zone_reader&, RumbleInfo*);
	template void rumble::read(zone_script_writer&, RumbleInfo*);
	template void vehicledef::read(zone_reader&, VehicleDef*);
	template void vehicledef::read(zone_script_writer&, VehicleDef*);
	template void entity_fx_impacts::read(zone_reader&, EntityFxImpacts*);
	template void entity_fx_impacts::read(zone_script_writer&, EntityFxImpacts*);
	template void scriptbundle_list::read(zone_reader&, ScriptBundleList*);
	template void scriptbundle_list::read(zone_script_writer&, ScriptBundleList*);
	template void objective::read(zone_reader&, Objective*);
	template void objective::read(zone_script_writer&, Objective*);
	template void objective_list::read(zone_reader&, ObjectiveList*);
	template void objective_list::read(zone_script_writer&, ObjectiveList*);
	template void impact_fx::read(zone_reader&, ImpactFx*);
	template void impact_fx::read(zone_script_writer&, ImpactFx*);
	template void tracer::read(zone_reader&, TracerDef*);
	template void tracer::read(zone_script_writer&, TracerDef*);
	template void weapon_camo::read(zone_reader&, WeaponCamo*);
	template void weapon_camo::read(zone_script_writer&, WeaponCamo*);
	template void medal::read(zone_reader&, Medal*);
	template void medal::read(zone_script_writer&, Medal*);
	template void medal_table::read(zone_reader&, MedalTable*);
	template void medal_table::read(zone_script_writer&, MedalTable*);
	template void player_sounds::read(zone_reader&, PlayerSounds*);
	template void player_sounds::read(zone_script_writer&, PlayerSounds*);
	template void laser::read(zone_reader&, LaserDef*);
	template void laser::read(zone_script_writer&, LaserDef*);
	template void player_fx::read(zone_reader&, PlayerFx*);
	template void player_fx::read(zone_script_writer&, PlayerFx*);
	template void flame_table::read(zone_reader&, FlameTable*);
	template void flame_table::read(zone_script_writer&, FlameTable*);
	template void customization_table_color::read(zone_reader&, CustomizationTableColor*);
	template void customization_table_color::read(zone_script_writer&, CustomizationTableColor*);
	template void customization_table::read(zone_reader&, CustomizationTable*);
	template void customization_table::read(zone_script_writer&, CustomizationTable*);
	template void customization_table_fe_images::read(zone_reader&, CustomizationTableFeImages*);
	template void customization_table_fe_images::read(zone_script_writer&, CustomizationTableFeImages*);
	template void beam::read(zone_reader&, BeamDef*);
	template void beam::read(zone_script_writer&, BeamDef*);
	template void map_table::read(zone_reader&, MapTable*);
	template void map_table::read(zone_script_writer&, MapTable*);
	template void streamer_hint::read(zone_reader&, StreamerHint*);
	template void streamer_hint::read(zone_script_writer&, StreamerHint*);
	template void sound_patch::read(zone_reader&, SoundPatch*);
	template void sound_patch::read(zone_script_writer&, SoundPatch*);
	template void loc_dmg_table::read(zone_reader&, LocDmgTable*);
	template void loc_dmg_table::read(zone_script_writer&, LocDmgTable*);
	template void map_table_loading_images::read(zone_reader&, MapTableLoadingImages*);
	template void map_table_loading_images::read(zone_script_writer&, MapTableLoadingImages*);
	template void bullet_penetration::read(zone_reader&, BulletPenetrationTable*);
	template void bullet_penetration::read(zone_script_writer&, BulletPenetrationTable*);
	template void ddl::read(zone_reader&, DDLRoot*);
	template void ddl::read(zone_script_writer&, DDLRoot*);
	template void leaderboard::read(zone_reader&, LeaderboardDef*);
	template void leaderboard::read(zone_script_writer&, LeaderboardDef*);
	template void cg_media::read(zone_reader&, CgMediaTable*);
	template void cg_media::read(zone_script_writer&, CgMediaTable*);
	template void font_icon::read(zone_reader&, FontIcon*);
	template void font_icon::read(zone_script_writer&, FontIcon*);
	template void compute_shader_set::read(zone_reader&, MaterialComputeShaderSet*);
	template void compute_shader_set::read(zone_script_writer&, MaterialComputeShaderSet*);
	template void snd_driver_globals::read(zone_reader&, SndDriverGlobals*);
	template void snd_driver_globals::read(zone_script_writer&, SndDriverGlobals*);
	template void structured_table::read(zone_reader&, StructuredTable*);
	template void structured_table::read(zone_script_writer&, StructuredTable*);
	template void surfacefx_table::read(zone_reader&, SurfaceFxTable*);
	template void surfacefx_table::read(zone_script_writer&, SurfaceFxTable*);
	template void surfacesounddef::read(zone_reader&, SurfaceSoundDef*);
	template void surfacesounddef::read(zone_script_writer&, SurfaceSoundDef*);
	template void footstep_table::read(zone_reader&, FootstepTableDef*);
	template void footstep_table::read(zone_script_writer&, FootstepTableDef*);
	template void entitysoundimpacts::read(zone_reader&, EntitySoundImpacts*);
	template void entitysoundimpacts::read(zone_script_writer&, EntitySoundImpacts*);
	template void impact_sound::read(zone_reader&, SoundsImpactTable*);
	template void impact_sound::read(zone_script_writer&, SoundsImpactTable*);
	template void zbarrier::read(zone_reader&, ZBarrierDef*);
	template void zbarrier::read(zone_script_writer&, ZBarrierDef*);
	template void scriptbundle::read(zone_reader&, ScriptBundle*);
	template void scriptbundle::read(zone_script_writer&, ScriptBundle*);
	template void glasses::read(zone_reader&, Glasses*);
	template void glasses::read(zone_script_writer&, Glasses*);
}
