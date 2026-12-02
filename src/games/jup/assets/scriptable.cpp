#include <std_include.hpp>
#include "scriptable.hpp"

namespace zonetool::jup
{
	namespace
	{
		template <typename Walk>
		void walk_events(Walk& walk, ScriptableEventDef*& field, unsigned int count);

		template <typename Walk>
		void walk_params(Walk& walk, ScriptableEventParam*& field, unsigned int count)
		{
			if (const auto params = walk.array(field, count, 7))
			{
				for (auto i = 0u; i < count; i++)
				{
					if (params[i].type == 2)
					{
						walk_params(walk, params[i].list.params, params[i].list.numParams);
					}
					else if (params[i].type == 3)
					{
						walk.string(params[i].string);
					}
				}
			}
		}

		template <typename Walk>
		void walk_entries_0e(Walk& walk, ScriptableEventEntry0E*& field, unsigned int count)
		{
			if (const auto entries = walk.array(field, count, 7))
			{
				for (auto i = 0u; i < count; i++)
				{
					walk.string(entries[i].unknown8);
					walk.script_string(entries[i].unknown10);
					walk_events(walk, entries[i].unknown18, entries[i].numUnknown18);
				}
			}
		}

		template <typename Walk>
		void walk_entries_38(Walk& walk, ScriptableEventEntry38*& field, unsigned int count)
		{
			if (const auto entries = walk.array(field, count, 7))
			{
				for (auto i = 0u; i < count; i++)
				{
					walk.asset(ASSET_TYPE_MATERIAL, entries[i].unknown0);
					walk.asset(ASSET_TYPE_MATERIAL, entries[i].unknown8);
				}
			}
		}

		template <typename Walk>
		void walk_event_data(Walk& walk, ScriptableEventDef& event)
		{
			walk.array(event.data.base, 1, 7);

			switch (event.type)
			{
				case 0x02:
				{
					auto& data = event.data.type02;
					walk_params(walk, data.unknown10, data.numUnknown10);
					break;
				}
				case 0x03:
				{
					auto& data = event.data.type03;
					walk_params(walk, data.unknown10, data.numUnknown10);
					walk_events(walk, data.unknown20, data.numUnknown20);
					walk_events(walk, data.unknown30, data.numUnknown30);
					break;
				}
				case 0x04:
				{
					auto& data = event.data.random;
					walk_events(walk, data.eventsA, data.eventACount);
					walk_events(walk, data.eventsB, data.eventBCount);
					break;
				}
				case 0x05:
				{
					auto& data = event.data.script;
					walk.string(data.notification);
					walk.script_string(data.scrNotification);
					break;
				}
				case 0x06:
				{
					auto& data = event.data.model;
					if (data.dataType == SCRIPTABLE_MODEL_DATA_COMPOSITE_MODEL)
					{
						walk.asset(ASSET_TYPE_XCOMPOSITEMODEL, data.compositeModel);
					}
					else if (data.dataType == SCRIPTABLE_MODEL_DATA_MODEL)
					{
						walk.asset(ASSET_TYPE_XMODEL, data.model);
					}
					walk.asset(ASSET_TYPE_HUDOUTLINE, data.hudOutline);
					break;
				}
				case SCRIPTABLE_EVENT_COLLISION:
				{
					auto& data = event.data.collision;
					walk.string(data.collmapName);
					walk.asset(ASSET_TYPE_XMODEL, data.model);
					break;
				}
				case 0x08:
				{
					auto& data = event.data.type08;
					walk.string(data.unknown10);
					break;
				}
				case 0x09:
				{
					auto& data = event.data.type09;
					walk.asset(ASSET_TYPE_XMODEL, data.unknown10);
					break;
				}
				case 0x0A:
				{
					auto& data = event.data.animation;
					walk.asset(ASSET_TYPE_XANIMPARTS, data.animation);
					walk_events(walk, data.eventsAtEnd, data.eventAtEndCount);
					break;
				}
				case SCRIPTABLE_EVENT_HIDE_SHOW_BONE:
				{
					auto& data = event.data.hideShowBone;
					walk.string(data.tagName);
					walk.script_string(data.scrTagName);
					walk.string(data.unknown18);
					walk.script_string(data.unknown20);
					break;
				}
				case 0x0C:
				{
					walk.script_string(event.data.type0C.unknown8);
					break;
				}
				case 0x0D:
				{
					walk.string(event.data.type0D.unknown8);
					break;
				}
				case 0x0E:
				{
					auto& data = event.data.type0E;
					walk_entries_0e(walk, data.unknown10, data.numUnknown10);
					break;
				}
				case SCRIPTABLE_EVENT_SPAWN_DYNENT:
				{
					auto& data = event.data.spawnDynent;
					walk.asset(ASSET_TYPE_XMODEL, data.model);
					walk.string(data.tagName);
					walk.string(data.unknown30);
					walk.string(data.effectAlias);
					walk.asset(ASSET_TYPE_VFX, data.effectDef.particleSystemDef);
					break;
				}
				case SCRIPTABLE_EVENT_PFX:
				{
					auto& data = event.data.particleFX;
					walk.array(data.unknown20, data.numUnknown20, 3);
					walk.array(data.unknown30, data.numUnknown30, 3);
					walk.string(data.unknown40);
					walk.string(data.effectAlias);
					walk.asset(ASSET_TYPE_VFX, data.effectDef.particleSystemDef);
					break;
				}
				case SCRIPTABLE_EVENT_SOUND:
				{
					walk.asset(ASSET_TYPE_MATERIALSFXTABLE, event.data.sound.materialSfxTable);
					break;
				}
				case SCRIPTABLE_EVENT_EXPLOSION:
				{
					auto& data = event.data.explosion;
					walk.string(data.tagName);
					walk.asset(ASSET_TYPE_WEAPON, data.weapon);
					break;
				}
				case SCRIPTABLE_EVENT_LIGHT:
				{
					auto& data = event.data.light;
					walk.asset(ASSET_TYPE_CURVE, data.intensityCurve);
					walk.asset(ASSET_TYPE_CURVE, data.radiusCurve);
					walk.asset(ASSET_TYPE_CURVE, data.colorCurve);
					walk.asset(ASSET_TYPE_CURVE, data.transitionCurve);
					break;
				}
				case 0x14:
				{
					auto& data = event.data.type14;
					walk.asset(ASSET_TYPE_CURVE, data.unknown18);
					walk.asset(ASSET_TYPE_CURVE, data.unknown38);
					walk.asset(ASSET_TYPE_CURVE, data.unknown50);
					break;
				}
				case 0x15:
				{
					auto& data = event.data.type15;
					walk.string(data.unknown10);
					walk.string(data.unknown20);
					walk.asset(ASSET_TYPE_RUMBLE, data.unknown28);
					break;
				}
				case SCRIPTABLE_EVENT_SCREENSHAKE:
				{
					walk.string(event.data.screenshake.tagName);
					break;
				}
				case 0x18:
				{
					walk.asset(ASSET_TYPE_MAYHEM, event.data.type18.unknown8);
					break;
				}
				case 0x1C:
				{
					auto& data = event.data.type1C;
					walk_events(walk, data.unknown10, data.numUnknown10);
					walk_events(walk, data.unknown20, data.numUnknown20);
					break;
				}
				case 0x1D:
				{
					auto& data = event.data.type1D;
					walk_events(walk, data.unknown18, data.numUnknown18);
					walk_events(walk, data.unknown28, data.numUnknown28);
					break;
				}
				case 0x1E:
				{
					auto& data = event.data.type1E;
					walk.string(data.unknown18);
					walk_events(walk, data.unknown28, data.numUnknown28);
					walk_events(walk, data.unknown38, data.numUnknown38);
					break;
				}
				case 0x1F:
				{
					walk.string(event.data.type1F.unknown10);
					break;
				}
				case 0x20:
				{
					auto& data = event.data.type20;
					walk.string(data.unknown8);
					walk.script_string(data.unknown10);
					walk.asset(ASSET_TYPE_XMODEL, data.unknown18);
					break;
				}
				case 0x25:
				{
					auto& data = event.data.type25;
					for (auto& material : data.unknown10)
					{
						walk.asset(ASSET_TYPE_MATERIAL, material);
					}
					for (auto& material : data.unknown60)
					{
						walk.asset(ASSET_TYPE_MATERIAL, material);
					}
					for (auto& material : data.unknown78)
					{
						walk.asset(ASSET_TYPE_MATERIAL, material);
					}
					walk.asset(ASSET_TYPE_MATERIAL, data.unknown90);
					break;
				}
				case 0x27:
				{
					walk.asset(ASSET_TYPE_CURVE, event.data.type27.unknown10);
					break;
				}
				case 0x28:
				{
					walk.asset(ASSET_TYPE_XANIMCURVE, event.data.type28.unknown10);
					break;
				}
				case 0x2A:
				{
					auto& data = event.data.type2A;
					walk.string(data.unknown8);
					walk.script_string(data.unknown10);
					walk.string(data.unknown18);
					walk.asset(ASSET_TYPE_FOOTSTEP_VFX, data.unknown28);
					walk.asset(ASSET_TYPE_FOOTSTEP_VFX, data.unknown30);
					break;
				}
				case 0x2C:
				{
					auto& data = event.data.type2C;
					walk_events(walk, data.unknown28, data.numUnknown28);
					break;
				}
				case 0x2E:
				{
					auto& data = event.data.type2E;
					walk.asset(ASSET_TYPE_IMAGE, data.unknown68);
					walk.string(data.unknown70);
					walk.string(data.unknown78);
					walk.string(data.unknown80);
					walk.string(data.unknown88);
					break;
				}
				case 0x32:
				{
					auto& data = event.data.type32;
					walk.string(data.unknown8);
					walk.script_string(data.unknown10);
					break;
				}
				case 0x36:
				{
					walk.asset(ASSET_TYPE_CALLOUTMARKERPING, event.data.type36.unknown10);
					break;
				}
				case 0x38:
				{
					auto& data = event.data.type38;
					walk_entries_38(walk, data.unknown8, data.numUnknown8);
					walk.script_string(data.unknown14);
					break;
				}
				case 0x39:
				{
					auto& data = event.data.type39;
					walk.asset(ASSET_TYPE_MATERIAL, data.unknown8);
					walk.script_string(data.unknown14);
					break;
				}
				case 0x3C:
				{
					walk.script_string(event.data.type3C.unknown8);
					break;
				}
				case 0x3D:
				{
					auto& data = event.data.type3D;
					walk.asset(ASSET_TYPE_WEAPON, data.unknown8);
					walk.asset(ASSET_TYPE_MATERIAL, data.unknown18);
					break;
				}
				case 0x42:
				{
					walk.asset(ASSET_TYPE_HUDOUTLINE, event.data.type42.unknown8);
					break;
				}
			}
		}

		template <typename Walk>
		void walk_events(Walk& walk, ScriptableEventDef*& field, unsigned int count)
		{
			if (const auto events = walk.array(field, count, 7))
			{
				for (auto i = 0u; i < count; i++)
				{
					walk_event_data(walk, events[i]);
				}
			}
		}

		template <typename Walk>
		void walk_state_data(Walk& walk, ScriptableStateDef& state)
		{
			if (const auto base = walk.array(state.data.base, 1, 7))
			{
				walk_events(walk, base->events, base->numEvents);
			}

			switch (state.type)
			{
				case SCRIPTABLE_STATE_HEALTH:
				{
					auto& data = state.data.health;
					walk.script_string(data.scrScriptId);
					walk.array(data.weaponClasses, data.numWeaponClasses, 3);
					walk_asset_array(walk, ASSET_TYPE_WEAPON, data.weapons, data.numWeapons);
					break;
				}
				case SCRIPTABLE_STATE_SCRIPTED:
				{
					auto& data = state.data.scripted;
					walk.script_string(data.scrScriptId);
					break;
				}
				case SCRIPTABLE_STATE_USABLE:
				{
					auto& data = state.data.usable;
					walk.script_string(data.scrScriptId);
					walk.string(data.hintString);
					walk.string(data.hintStringDisabled);
					walk.string(data.hintIcon);
					walk.asset(ASSET_TYPE_IMAGE, data.hintIconImage);
					walk.script_string(data.unknownA0);
					break;
				}
			}
		}

		template <typename Walk>
		void walk_states(Walk& walk, ScriptableStateDef*& field, unsigned int count)
		{
			if (const auto states = walk.array(field, count, 7))
			{
				for (auto i = 0u; i < count; i++)
				{
					walk_events(walk, states[i].base.events, states[i].base.numEvents);
					walk_state_data(walk, states[i]);
				}
			}
		}

		template <typename Walk>
		void walk_parts(Walk& walk, ScriptablePartDef*& field, unsigned int count)
		{
			if (const auto parts = walk.array(field, count, 7))
			{
				for (auto i = 0u; i < count; i++)
				{
					auto& part = parts[i];
					walk.script_string(part.scrName);
					walk.string(part.tagName);
					walk_states(walk, part.states, part.numStates);
					walk.array(part.childParts, part.numChildParts, 0);

					if (const auto overrides = walk.array(part.damageTagOverrides, part.numDamageTagOverrides, 7))
					{
						for (auto j = 0u; j < part.numDamageTagOverrides; j++)
						{
							walk.string(overrides[j].tag);
						}
					}
				}
			}
		}

		template <typename Walk>
		void walk_scriptable_def(Walk walk, ScriptableDef& asset)
		{
			walk.script_string(asset.unknown8);
			walk.asset(ASSET_TYPE_SCRIPTABLE, asset.nextScriptableDef);
			walk.array(asset.rootParts, asset.numRootParts, 0);
			walk_parts(walk, asset.parts, asset.numParts);
			walk.array(asset.unknown38, asset.numUnknown38, 0);
			walk.array(asset.serverParts, asset.serverInstancedPartCount == asset.numParts ? 0 : asset.serverInstancedPartCount, 0);
			walk.script_string(asset.animationTreeName);
			walk_asset_array(walk, ASSET_TYPE_XMODEL, asset.models, asset.numXModels);
			walk.asset(ASSET_TYPE_SOUND_BANK_TRANSIENT, asset.soundBankTransient);
		}

		template <typename Walk>
		void walk_composite_model(Walk walk, XCompositeModelDef& asset)
		{
			walk.string(asset.unknown8);
			if (const auto submodels = walk.array(asset.submodels, 16, 7))
			{
				for (auto i = 0; i < 16; i++)
				{
					walk.asset(ASSET_TYPE_XMODEL, submodels[i].model);
				}
			}
			if (const auto parts = walk.array(asset.parts, asset.numParts, 7))
			{
				for (auto i = 0; i < asset.numParts; i++)
				{
					walk.asset(ASSET_TYPE_XMODEL, parts[i].model);
				}
			}
			if (const auto composites = walk.array(asset.subCompositeModels, 10, 7))
			{
				for (auto i = 0; i < 10; i++)
				{
					walk.asset(ASSET_TYPE_XCOMPOSITEMODEL, composites[i].compositeModel);
				}
			}
		}
	}

	void scriptable_def::read(zone_reader& reader, ScriptableDef* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		walk_scriptable_def(read_walk{reader}, *asset);
		reader.pop_stream();
	}

	void scriptable_def::write(zone_base* zone, zone_buffer* buf)
	{
		auto* data = this->asset_;
		auto* dest = buf->write(data);

		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		walk_scriptable_def(write_walk{zone, buf}, *dest);
		buf->pop_stream();
	}

	void scriptable_def::dump(ScriptableDef* asset)
	{
		assetmanager::dumper dump;
		if (!dump.open("scriptabledef\\"s + asset_file_name(xhash_name(asset->name)) + ".scriptabledefb"))
		{
			return;
		}

		dump.dump_single(asset);
		walk_scriptable_def(dump_walk{dump}, *asset);
		dump.close();
	}

	ScriptableDef* scriptable_def::parse(const std::string& name, zone_memory* mem)
	{
		assetmanager::reader read(mem);
		if (!read.open("scriptabledef\\"s + asset_file_name(name) + ".scriptabledefb"))
		{
			return nullptr;
		}

		ZONETOOL_INFO("Parsing scriptabledef \"%s\"...", name.data());

		auto* asset = read.read_single<ScriptableDef>();
		asset->name = parsed_asset_hash(asset->name, name);
		walk_scriptable_def(parse_script_walk{{read, mem}, this->script_strings_}, *asset);
		read.close();
		return asset;
	}

	void scriptable_def::init(const std::string& name, zone_memory* mem)
	{
		this->name_ = name;

		if (this->referenced())
		{
			this->asset_ = mem->allocate<ScriptableDef>();
			this->asset_->name = xhash_reference(name.substr(1));
			return;
		}

		this->asset_ = this->parse(name, mem);
	}

	void scriptable_def::prepare(zone_buffer* buf, zone_memory*)
	{
		if (!this->referenced())
		{
			walk_scriptable_def(prepare_walk{buf, this->script_strings_}, *this->asset_);
		}
	}

	void scriptable_def::load_depending(zone_base* zone)
	{
		if (!this->referenced())
		{
			walk_scriptable_def(depend_walk{zone}, *this->asset_);
		}
	}

	std::string scriptable_def::name()
	{
		return this->name_;
	}

	std::int32_t scriptable_def::type()
	{
		return ASSET_TYPE_SCRIPTABLE;
	}

	void composite_model::read(zone_reader& reader, XCompositeModelDef* asset)
	{
		reader.push_stream(XFILE_BLOCK_VIRTUAL);
		walk_composite_model(read_walk{reader}, *asset);
		reader.pop_stream();
	}

	void composite_model::write(zone_base* zone, zone_buffer* buf)
	{
		auto* data = this->asset_;
		auto* dest = buf->write(data);

		buf->push_stream(XFILE_BLOCK_VIRTUAL);
		walk_composite_model(write_walk{zone, buf}, *dest);
		buf->pop_stream();
	}

	void composite_model::dump(XCompositeModelDef* asset)
	{
		assetmanager::dumper dump;
		if (!dump.open("compositemodel\\"s + asset_file_name(xhash_name(asset->name)) + ".compositemodelb"))
		{
			return;
		}

		dump.dump_single(asset);
		walk_composite_model(dump_walk{dump}, *asset);
		dump.close();
	}

	XCompositeModelDef* composite_model::parse(const std::string& name, zone_memory* mem)
	{
		assetmanager::reader read(mem);
		if (!read.open("compositemodel\\"s + asset_file_name(name) + ".compositemodelb"))
		{
			return nullptr;
		}

		ZONETOOL_INFO("Parsing compositemodel \"%s\"...", name.data());

		auto* asset = read.read_single<XCompositeModelDef>();
		asset->name = parsed_asset_hash(asset->name, name);
		walk_composite_model(parse_walk{read, mem}, *asset);
		read.close();
		return asset;
	}

	void composite_model::init(const std::string& name, zone_memory* mem)
	{
		this->name_ = name;

		if (this->referenced())
		{
			this->asset_ = mem->allocate<XCompositeModelDef>();
			this->asset_->name = xhash_reference(name.substr(1));
			return;
		}

		this->asset_ = this->parse(name, mem);
	}

	void composite_model::load_depending(zone_base* zone)
	{
		if (!this->referenced())
		{
			walk_composite_model(depend_walk{zone}, *this->asset_);
		}
	}

	std::string composite_model::name()
	{
		return this->name_;
	}

	std::int32_t composite_model::type()
	{
		return ASSET_TYPE_XCOMPOSITEMODEL;
	}
}
