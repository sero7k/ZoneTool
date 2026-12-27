#include <std_include.hpp>
#include "scriptable.hpp"

namespace zonetool::sat
{
	namespace
	{
		enum class event_field_kind
		{
			none,
			asset,
			keyed_string,
			script_string,
			events,
			params,
			keyed_ids,
			notetracks,
			model,
			assets,
			material_pairs,
			ints,
		};

		struct event_field
		{
			event_field_kind kind;
			std::uint16_t offset;
			std::uint16_t count_offset;
			XAssetType asset_type;
			std::uint8_t count;
		};

		struct event_layout
		{
			std::uint16_t size;
			std::uint8_t alignment;
			std::array<event_field, 7> fields;
		};

		using enum event_field_kind;

		constexpr event_field asset_at(const std::uint16_t offset, const XAssetType type)
		{
			return {asset, offset, 0, type};
		}

		constexpr event_field assets_at(const std::uint16_t offset, const XAssetType type, const std::uint8_t count)
		{
			return {assets, offset, 0, type, count};
		}

		constexpr event_field string_at(const std::uint16_t offset)
		{
			return {keyed_string, offset};
		}

		constexpr event_field script_string_at(const std::uint16_t offset)
		{
			return {script_string, offset};
		}

		constexpr event_field events_at(const std::uint16_t offset, const std::uint16_t count_offset)
		{
			return {events, offset, count_offset};
		}

		event_layout get_event_layout(const std::uint32_t type)
		{
			switch (type)
			{
			case 0x00: return {0x18, 7};
			case 0x01: case 0x2E: return {0xC, 3};
			case 0x02: return {0x18, 7, {{{params, 0x8, 0x4}}}};
			case 0x03: case 0x34: case 0x3F: case 0x45: case 0x4B: case 0x4C: case 0x4F: case 0x50: case 0x56: case 0x5C: case 0x5D: return {0x10, 7};
			case 0x04: return {0x38, 7, {{{params, 0x8, 0x4}, events_at(0x18, 0x10), events_at(0x28, 0x20)}}};
			case 0x05: return {0x28, 7, {{events_at(0x8, 0x4), events_at(0x18, 0x10)}}};
			case 0x06: return {0x18, 7, {{string_at(0x0), script_string_at(0x8)}}};
			case 0x07: return {0x20, 7, {{{model, 0x8, 0x0}, asset_at(0x10, ASSET_TYPE_HUDOUTLINE)}}};
			case 0x08: return {0x30, 7, {{asset_at(0x10, ASSET_TYPE_PHYSICSASSET), asset_at(0x18, ASSET_TYPE_AIOBSTACLE), {model, 0x28, 0x20}}}};
			case 0x09: return {0x20, 7, {{asset_at(0x10, ASSET_TYPE_PHYSICSASSET), asset_at(0x18, ASSET_TYPE_AIOBSTACLE)}}};
			case 0x0A: return {0x18, 7, {{{model, 0x10, 0x9}}}};
			case 0x0B: return {0x48, 7, {{asset_at(0x0, ASSET_TYPE_XANIMPARTS), script_string_at(0x8), events_at(0x30, 0x28)}}};
			case 0x0C: return {0x30, 7, {{string_at(0x0), string_at(0x10)}}};
			case 0x0D: return {0x8, 3, {{script_string_at(0x0)}}};
			case 0x0E: return {0x20, 7, {{string_at(0x8)}}};
			case 0x0F: return {0x10, 7, {{{notetracks, 0x8, 0x0}}}};
			case 0x10: return {0xA0, 7, {{asset_at(0x8, ASSET_TYPE_XMODEL), string_at(0x18), string_at(0x28), string_at(0x90), asset_at(0x98, ASSET_TYPE_VFX)}}};
			case 0x11: return {0xE8, 7, {{{keyed_ids, 0x18, 0x5}, {keyed_ids, 0x28, 0x4}, string_at(0x38), string_at(0x68), asset_at(0x70, ASSET_TYPE_VFX), asset_at(0x90, ASSET_TYPE_WEAPON), asset_at(0xA0, ASSET_TYPE_IMPACTFXTABLE)}}};
			case 0x12: return {0xB0, 7, {{asset_at(0x60, ASSET_TYPE_MATERIALSFXTABLE), asset_at(0x78, ASSET_TYPE_WEAPON)}}};
			case 0x13: return {0xA8, 7, {{string_at(0x0), asset_at(0x20, ASSET_TYPE_WEAPON)}}};
			case 0x14: case 0x28: case 0x31: return {0x14, 3};
			case 0x15: return {0x68, 7, {{asset_at(0x8, ASSET_TYPE_CURVE), asset_at(0x20, ASSET_TYPE_CURVE), asset_at(0x40, ASSET_TYPE_CURVE), asset_at(0x58, ASSET_TYPE_CURVE)}}};
			case 0x16: return {0x68, 7, {{asset_at(0x10, ASSET_TYPE_CURVE), asset_at(0x30, ASSET_TYPE_CURVE), asset_at(0x48, ASSET_TYPE_CURVE)}}};
			case 0x17: return {0x30, 7, {{string_at(0x8), string_at(0x18), asset_at(0x20, ASSET_TYPE_RUMBLE)}}};
			case 0x18: return {0x48, 7, {{string_at(0x8)}}};
			case 0x19: return {0x28, 7};
			case 0x1A: return {0x20, 7, {{asset_at(0x0, ASSET_TYPE_MAYHEM)}}};
			case 0x1B: case 0x1D: case 0x42: case 0x44: case 0x55: return {0x8, 3};
			case 0x1C: case 0x51: return {0x2, 1};
			case 0x1E: return {0x28, 7, {{events_at(0x8, 0x0), events_at(0x18, 0x10)}}};
			case 0x1F: return {0x30, 7, {{events_at(0x10, 0xC), events_at(0x20, 0x18)}}};
			case 0x20: return {0x40, 7, {{string_at(0x10), events_at(0x20, 0x18), events_at(0x30, 0x28)}}};
			case 0x21: return {0x10, 7, {{string_at(0x8)}}};
			case 0x22: return {0x18, 7, {{string_at(0x0), asset_at(0x10, ASSET_TYPE_XMODEL)}}};
			case 0x23: return {0x38, 3};
			case 0x24: return {0x20, 3};
			case 0x25: case 0x48: return {0x3C, 3};
			case 0x26: case 0x59: return {0x24, 3};
			case 0x27: return {0x90, 7, {{assets_at(0x8, ASSET_TYPE_MATERIAL, 10), assets_at(0x58, ASSET_TYPE_MATERIAL, 3), assets_at(0x70, ASSET_TYPE_MATERIAL, 3), asset_at(0x88, ASSET_TYPE_MATERIAL)}}};
			case 0x29: return {0x20, 7, {{asset_at(0x8, ASSET_TYPE_XANIMCURVE)}}};
			case 0x2A: return {0x2C, 3};
			case 0x2B: return {0x30, 7, {{string_at(0x0), script_string_at(0x8), string_at(0x10), asset_at(0x20, ASSET_TYPE_FOOTSTEP_VFX), asset_at(0x28, ASSET_TYPE_FOOTSTEP_VFX)}}};
			case 0x2C: case 0x30: case 0x3D: case 0x4A: return {0x1, 0};
			case 0x2D: return {0x30, 7, {{events_at(0x20, 0x1C)}}};
			case 0x2F: return {0xB8, 7, {{asset_at(0x0, ASSET_TYPE_OBJECTIVE), asset_at(0x88, ASSET_TYPE_IMAGE), string_at(0x90), string_at(0x98), string_at(0xA0), string_at(0xA8)}}};
			case 0x32: case 0x38: return {0x4, 3};
			case 0x33: return {0x10, 7, {{string_at(0x0), script_string_at(0x8)}}};
			case 0x35: return {0x2, 0};
			case 0x36: return {0x10, 7, {{asset_at(0x8, ASSET_TYPE_CALLOUTMARKERPING)}}};
			case 0x39: case 0x3B: return {0x18, 7, {{{material_pairs, 0x0, 0x8}}}};
			case 0x3A: return {0x18, 7, {{asset_at(0x0, ASSET_TYPE_MATERIAL)}}};
			case 0x3C: return {0x18, 7, {{{ints, 0x10, 0xC}}}};
			case 0x3E: case 0x49: case 0x57: case 0x5B: case 0x5E: return {0x18, 7};
			case 0x40: return {0x4, 3, {{script_string_at(0x0)}}};
			case 0x41: return {0x58, 7, {{asset_at(0x0, ASSET_TYPE_WEAPON), asset_at(0x10, ASSET_TYPE_MATERIAL)}}};
			case 0x43: return {0x10, 3};
			case 0x46: return {0x10, 7, {{asset_at(0x0, ASSET_TYPE_HUDOUTLINE)}}};
			case 0x47: return {0x20, 7, {{asset_at(0x0, ASSET_TYPE_XANIMNODE), script_string_at(0x8)}}};
			case 0x4D: case 0x4E: return {0x8, 7};
			case 0x52: return {0x8, 7, {{asset_at(0x0, ASSET_TYPE_RADAR)}}};
			case 0x54: return {0x30, 7, {{string_at(0x0), asset_at(0x8, ASSET_TYPE_VFX)}}};
			case 0x58: return {0x8, 7, {{asset_at(0x0, ASSET_TYPE_VEHICLEREVSFX)}}};
			case 0x5A: return {0x8, 7, {{asset_at(0x0, ASSET_TYPE_MOVINGPLATFORM)}}};
			default: return {};
			}
		}

		template <typename Walk>
		void walk_events(Walk& walk, ScriptableEventDef*& field, unsigned int count);

		template <typename Walk>
		void walk_params(Walk& walk, ScriptableEventParam*& field, unsigned int count)
		{
			if (const auto params = walk.array(field, count, 7))
			{
				for (auto i = 0u; i < count; i++)
				{
					if (params[i].type == SCRIPTABLE_EVENT_PARAM_LIST)
					{
						walk_params(walk, params[i].list.params, params[i].list.numParams);
					}
					else if (params[i].type == SCRIPTABLE_EVENT_PARAM_STRING)
					{
						walk.string(params[i].string);
					}
				}
			}
		}

		template <typename Walk>
		void walk_notetracks(Walk& walk, ScriptableEventNoteTrack*& field, unsigned int count)
		{
			if (const auto notetracks = walk.shared_array(field, count, 7))
			{
				for (auto i = 0u; i < count; i++)
				{
					walk.script_string(notetracks[i].notetrack);
					walk_events(walk, notetracks[i].events, notetracks[i].numEvents);
				}
			}
		}

		template <typename Walk>
		void walk_event_field(Walk& walk, std::uint8_t* data, const event_field& field)
		{
			auto* const address = data + field.offset;
			const auto count = *reinterpret_cast<unsigned int*>(data + field.count_offset);

			switch (field.kind)
			{
			case asset:
				walk.asset(field.asset_type, *reinterpret_cast<void**>(address));
				break;
			case assets:
				for (auto i = 0u; i < field.count; i++)
				{
					walk.asset(field.asset_type, reinterpret_cast<void**>(address)[i]);
				}
				break;
			case keyed_string:
				walk.string(*reinterpret_cast<const char**>(address));
				break;
			case script_string:
				walk.script_string(*reinterpret_cast<scr_string_t*>(address));
				break;
			case events:
				walk_events(walk, *reinterpret_cast<ScriptableEventDef**>(address), count);
				break;
			case params:
				walk_params(walk, *reinterpret_cast<ScriptableEventParam**>(address), count);
				break;
			case keyed_ids:
				walk.shared_array(*reinterpret_cast<std::uint64_t**>(address), data[field.count_offset], 7);
				break;
			case notetracks:
				walk_notetracks(walk, *reinterpret_cast<ScriptableEventNoteTrack**>(address), count);
				break;
			case ints:
				walk.array(*reinterpret_cast<unsigned int**>(address), count, 3);
				break;
			case material_pairs:
				if (const auto pairs = walk.shared_array(*reinterpret_cast<ScriptableMaterialPair**>(address), count, 7))
				{
					for (auto i = 0u; i < count; i++)
					{
						walk.asset(ASSET_TYPE_MATERIAL, pairs[i].from);
						walk.asset(ASSET_TYPE_MATERIAL, pairs[i].to);
					}
				}
				break;
			case model:
				if (data[field.count_offset] == SCRIPTABLE_MODEL_DATA_COMPOSITE_MODEL)
				{
					walk.asset(ASSET_TYPE_XCOMPOSITEMODEL, *reinterpret_cast<XCompositeModelDef**>(address));
				}
				else if (data[field.count_offset] == SCRIPTABLE_MODEL_DATA_MODEL)
				{
					walk.asset(ASSET_TYPE_XMODEL, *reinterpret_cast<XModel**>(address));
				}
				break;
			default:
				break;
			}
		}

		template <typename Walk>
		void walk_event_data(Walk& walk, ScriptableEventDef& event)
		{
			const auto layout = get_event_layout(event.type);
			if (!layout.size)
			{
				return;
			}

			const auto data = walk.array(event.data, layout.size, layout.alignment);
			if (!data)
			{
				return;
			}

			for (const auto& field : layout.fields)
			{
				walk_event_field(walk, data, field);
			}
		}

		template <typename Walk>
		void walk_events(Walk& walk, ScriptableEventDef*& field, unsigned int count)
		{
			if (const auto events = walk.shared_array(field, count, 7))
			{
				for (auto i = 0u; i < count; i++)
				{
					walk_event_data(walk, events[i]);
				}
			}
		}

		template <typename Walk>
		void walk_health(Walk& walk, ScriptableStateHealthDef*& field)
		{
			const auto health = walk.array(field, 1, 7);
			if (!health)
			{
				return;
			}

			walk.script_string(health->unknown8);
			walk.shared_array(health->unknown60, health->unknown60Size, 0);
			if (const auto weapons = walk.array(health->weapons, health->numWeapons, 7))
			{
				for (auto i = 0u; i < health->numWeapons; i++)
				{
					walk.asset(ASSET_TYPE_WEAPON, weapons[i]);
				}
			}
			walk.shared_array(health->unknown80, health->numUnknown80, 7);
		}

		template <typename Walk>
		void walk_usable(Walk& walk, ScriptableStateUsableDef*& field)
		{
			const auto usable = walk.array(field, 1, 7);
			if (!usable)
			{
				return;
			}

			walk.script_string(usable->unknown8);
			walk.string(usable->unknown68);
			walk.string(usable->unknown70);
			walk.string(usable->unknown78);
			walk.asset(ASSET_TYPE_IMAGE, usable->image);
			walk.script_string(usable->unknownB8);
		}

		template <typename Walk>
		void walk_state_data(Walk& walk, ScriptableStateDef& state)
		{
			switch (state.type)
			{
			case SCRIPTABLE_STATE_HEALTH:
				walk_health(walk, state.health);
				break;
			case SCRIPTABLE_STATE_SCRIPTED:
				if (const auto scripted = walk.array(state.scripted, 1, 7))
				{
					walk.script_string(scripted->unknown8);
				}
				break;
			case SCRIPTABLE_STATE_USABLE:
				walk_usable(walk, state.usable);
				break;
			case SCRIPTABLE_STATE_UNKNOWN_4:
				walk.array(state.unknown4, 1, 3);
				break;
			default:
				break;
			}
		}

		template <typename Walk>
		void walk_states(Walk& walk, ScriptableStateDef*& field, unsigned int count)
		{
			if (const auto states = walk.shared_array(field, count, 7))
			{
				for (auto i = 0u; i < count; i++)
				{
					walk_events(walk, states[i].events, states[i].numEvents);
					walk_state_data(walk, states[i]);
				}
			}
		}

		template <typename Walk>
		void walk_parts(Walk& walk, ScriptablePartDef*& field, unsigned int count)
		{
			if (const auto parts = walk.shared_array(field, count, 7))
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
		void walk_event_table(Walk& walk, ScriptableEventTable*& field)
		{
			const auto table = walk.array(field, 1, 7);
			if (!table)
			{
				return;
			}

			if (const auto entries = walk.array(table->entries, table->numEntries, 7))
			{
				for (auto i = 0u; i < table->numEntries; i++)
				{
					if (entries[i].type == 0x56)
					{
						if (const auto ids = walk.array(entries[i].ids, 1, 7))
						{
							walk.array(ids->values, ids->count, 7);
						}
					}
				}
			}

			walk.push_stream(XFILE_BLOCK_RUNTIME);
			walk.array(table->events, table->numEvents, 7);
			walk.pop_stream();
		}

		template <typename Walk>
		void walk_byte_list(Walk& walk, ScriptableByteList& list)
		{
			walk.shared_array(list.data, list.count, 0);
		}

		template <typename Walk>
		void walk_scriptable_def(Walk walk, ScriptableDef& asset)
		{
			walk.script_string(asset.unknown8);
			walk.shared_array(asset.unknown10, asset.unknown10Size, 0);
			walk.asset(ASSET_TYPE_SCRIPTABLE, asset.nextScriptableDef);
			walk_parts(walk, asset.parts, asset.numParts);
			walk_event_table(walk, asset.eventTable);
			walk_byte_list(walk, asset.unknown40);
			walk_byte_list(walk, asset.unknown50);
			walk.shared_array(asset.serverParts, asset.numServerParts == asset.numParts ? 0 : asset.numServerParts, 0);
			walk.shared_array(asset.unknown88, asset.numUnknown88, 7);
			walk.script_string(asset.animationTreeName);
			if (const auto models = walk.shared_array(asset.models, asset.numXModels, 7))
			{
				for (auto i = 0u; i < asset.numXModels; i++)
				{
					walk.asset(ASSET_TYPE_XMODEL, models[i]);
				}
			}
			walk.asset(ASSET_TYPE_SOUND_BANK_TRANSIENT, asset.soundBankTransient);
		}

		template <typename Walk>
		void walk_composite_model(Walk walk, XCompositeModelDef& asset)
		{
			walk.string(asset.unknown8);
			if (const auto submodels = walk.array(asset.submodels, asset.numSubmodels, 7))
			{
				for (auto i = 0u; i < asset.numSubmodels; i++)
				{
					walk.asset(ASSET_TYPE_XMODEL, submodels[i].model);
				}
			}
			if (const auto parts = walk.array(asset.parts, asset.numParts, 7))
			{
				for (auto i = 0u; i < asset.numParts; i++)
				{
					walk.asset(ASSET_TYPE_XMODEL, parts[i].model);
				}
			}
			if (const auto composites = walk.shared_array(asset.subCompositeModels, 10, 7))
			{
				for (auto i = 0; i < 10; i++)
				{
					walk.asset(ASSET_TYPE_XCOMPOSITEMODEL, composites[i].compositeModel);
				}
			}
			if (const auto blobs = walk.shared_array(asset.dataBlobs, asset.numDataBlobs, 7))
			{
				for (auto i = 0u; i < asset.numDataBlobs; i++)
				{
					walk_data_blob(walk, blobs[i].blob);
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
		walk_scriptable_def(content_walk{}, *dest);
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
		walk_composite_model(content_walk{}, *dest);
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
