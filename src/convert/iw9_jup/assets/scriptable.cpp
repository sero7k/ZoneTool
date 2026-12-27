#include <std_include.hpp>

#include "../include.hpp"
#include "scriptable.hpp"

namespace zonetool::iw9::converter::jup::scriptable
{
	namespace
	{
		namespace target = zonetool::jup;

		std::uint64_t fnv64(const char* name)
		{
			if (!name || !*name)
			{
				return 0;
			}

			std::uint64_t hash = 0xCBF29CE484222325ull;
			for (auto p = reinterpret_cast<const unsigned char*>(name); *p; ++p)
			{
				const auto c = (*p >= 'A' && *p <= 'Z') ? static_cast<unsigned char>(*p + 32) : *p;
				hash = (hash ^ c) * 0x100000001B3ull;
			}
			return hash;
		}

		std::uint64_t iw9_xhash(const char* name)
		{
			std::uint64_t hash = 0x47F5817A5EF961BAull;
			if (name)
			{
				for (auto p = reinterpret_cast<const unsigned char*>(name); *p; ++p)
				{
					const auto c = (*p >= 'A' && *p <= 'Z') ? static_cast<unsigned char>(*p + 32) : *p;
					hash = (hash ^ c) * 0x100000001B3ull;
				}
			}
			return hash & 0x7FFFFFFFFFFFFFFFull;
		}

		const std::unordered_map<std::uint64_t, std::uint64_t>& iw9_to_jup_hash_map()
		{
			static const auto map = []()
			{
				std::unordered_map<std::uint64_t, std::uint64_t> m;
				m[0ull] = 0ull;
				m[0x47F5817A5EF961BAull] = 0ull;
				m[0x50A38E3191205638ull] = 0x95CCA9B7FCC35B1Full;

				static constexpr const char* known_names[] = {
					"door", "closed", "open", "opened", "ajar", "ajar_owned", "closed_owned",
					"left_30", "left_50", "left_70", "left_90",
					"right_30", "right_50", "right_70", "right_90",
					"bash_left_90", "bash_right_90", "explode_left_90", "explode_right_90",
					"frozen", "health", "default", "idle", "active", "inactive", "on", "off",
					"broken", "damaged", "destroyed", "pristine", "dead", "alive", "usable", "unusable",
					"hidden", "visible", "show", "hide", "init", "start", "end", "stop", "loop",
					"model", "collision", "script", "sound", "pfx", "vfx", "light", "anim", "animation",
					"body", "base", "root", "main", "glass", "window", "screen", "bulb", "lamp", "fixture",
					"gate", "panel", "button", "switch", "lever", "handle", "lock", "locked", "unlocked",
					"vehicle", "car", "wheel", "wheels", "wheel_fl", "wheel_fr", "wheel_bl", "wheel_br",
					"explode", "explosion", "fire", "smoke", "spark", "sparks", "burn", "burned", "burnt",
					"phase1", "phase2", "phase3", "stage1", "stage2", "stage3", "state0", "state1", "state2",
					"hit", "damage", "death", "trigger", "triggered", "use", "used", "interact",
				};

				for (const auto* s : known_names)
				{
					m[iw9_xhash(s)] = fnv64(s);
				}
				return m;
			}();
			return map;
		}

		std::uint64_t translate_hash(const std::uint64_t iw9_val, const scr_string_t scr_str = static_cast<scr_string_t>(0))
		{
			if (scr_str)
			{
				const auto str = SL_ConvertToString(scr_str);
				if (str && *str)
				{
					return fnv64(str);
				}
			}

			const auto& map = iw9_to_jup_hash_map();
			const auto it = map.find(iw9_val);
			return it != map.end() ? it->second : iw9_val;
		}

		std::uint64_t translate_part_reference(const std::uint64_t part_ref, const std::vector<std::uint64_t>& part_hashes)
		{
			const auto flat_id = static_cast<std::size_t>(part_ref & 0xFFull);
			if (flat_id < part_hashes.size() && part_hashes[flat_id] != 0)
			{
				return (part_hashes[flat_id] & ~0xFFull) | flat_id;
			}
			return part_ref;
		}

		unsigned int map_event_type(const unsigned int type)
		{
			if (type <= 0x0B) return type;
			if (type <= 0x1C) return type + 1;
			if (type <= 0x23) return type + 3;
			if (type <= 0x35) return type + 4;
			return type + 5;
		}

		target::ScriptableEventDef* convert_events(const ScriptableEventDef* events, unsigned int count,
			const std::vector<std::uint64_t>& part_hashes, utils::memory::allocator& allocator);

		target::ScriptableEventEntry0E* convert_entries_0d(const ScriptableEventEntry0D* entries, const unsigned int count,
			const std::vector<std::uint64_t>& part_hashes, utils::memory::allocator& allocator)
		{
			if (!entries || !count)
			{
				return nullptr;
			}

			static_assert(sizeof(target::ScriptableEventEntry0E) == sizeof(ScriptableEventEntry0D));
			const auto result = allocator.allocate_array<target::ScriptableEventEntry0E>(count);
			for (auto i = 0u; i < count; i++)
			{
				std::memcpy(&result[i], &entries[i], sizeof(target::ScriptableEventEntry0E));
				result[i].unknown18 = convert_events(entries[i].unknown18, entries[i].numUnknown18, part_hashes, allocator);
			}
			return result;
		}

		void convert_pfx_event(const ScriptableEventPFXDef& source, target::ScriptableEventPFXDef& dst, target::ScriptableEventBaseDef* base)
		{
			dst.base = base;

			std::uint32_t flags = 0;
			if (source.stateful) flags |= 0x001u;
			if (source.useTagAngles) flags |= 0x008u;
			if (source.allowMissingTag) flags |= 0x040u;
			if (source.useRootOnMissingTag) flags |= 0x080u;
			if (source.allowNearestVehicleVelocity) flags |= 0x100u;
			if (source.isViewmodel) flags |= 0x200u;
			if (source.killOnExit) flags |= 0x400u;
			if (source.useDynamicScriptedBeamLength) flags |= 0x800u;
			std::memcpy(&dst.stateful, &flags, sizeof(flags));

			dst.numUnknown20 = static_cast<unsigned char>(source.scrTagCount);
			dst.numUnknown30 = static_cast<unsigned char>(source.scrEndTagCount);
			*reinterpret_cast<float*>(dst.unknownE + 0xA) = source.beamLength;
			dst.unknown20 = reinterpret_cast<unsigned int*>(source.scrTagNames);
			dst.unknown30 = reinterpret_cast<unsigned int*>(source.scrEndTagNames);
			dst.unknown40 = source.unknown40;
			dst.effectAlias = source.effectAlias;
			dst.effectDef.particleSystemDef = reinterpret_cast<target::ParticleSystemDef*>(const_cast<ParticleSystemDef*>(source.effectDef.particleSystemDef));
		}

		void convert_sound_event(const ScriptableEventSoundDef& source, target::ScriptableEventSoundDef& dst, target::ScriptableEventBaseDef* base)
		{
			dst.base = base;
			std::memcpy(dst.unknown8, &source.stateful, offsetof(target::ScriptableEventSoundDef, materialSfxTable) - offsetof(target::ScriptableEventSoundDef, unknown8));
			dst.materialSfxTable = nullptr;
		}

		target::ScriptableEventBaseDef* convert_event_base(const ScriptableEventBaseDef* source, utils::memory::allocator& allocator)
		{
			if (!source)
			{
				return nullptr;
			}

			const auto result = allocator.allocate<target::ScriptableEventBaseDef>();
			std::memcpy(result, source, sizeof(target::ScriptableEventBaseDef));
			result->name.value = translate_hash(source->name.value);
			return result;
		}

		void convert_event(const ScriptableEventDef& source, target::ScriptableEventDef& dst,
			const std::vector<std::uint64_t>& part_hashes, utils::memory::allocator& allocator)
		{
			static_assert(sizeof(target::ScriptableEventDef) == sizeof(ScriptableEventDef));

			std::memcpy(&dst, &source, sizeof(target::ScriptableEventDef));
			dst.base.name.value = translate_hash(source.base.name.value);
			dst.type = map_event_type(source.type);
			const auto translated_base = convert_event_base(source.data.base, allocator);
			dst.data.base = translated_base;

			switch (source.type)
			{
			case SCRIPTABLE_EVENT_STATE_CHANGE:
				dst.data.stateChange.partReference = translate_part_reference(source.data.stateChange.partReference, part_hashes);
				break;
			case 0x03:
				dst.data.type03.unknown20 = convert_events(source.data.type03.unknown20, source.data.type03.numUnknown20, part_hashes, allocator);
				dst.data.type03.unknown30 = convert_events(source.data.type03.unknown30, source.data.type03.numUnknown30, part_hashes, allocator);
				break;
			case SCRIPTABLE_EVENT_RANDOM:
				dst.data.random.eventsA = convert_events(source.data.random.eventsA, source.data.random.eventACount, part_hashes, allocator);
				dst.data.random.eventsB = convert_events(source.data.random.eventsB, source.data.random.eventBCount, part_hashes, allocator);
				break;
			case SCRIPTABLE_EVENT_ANIMATION:
				dst.data.animation.eventsAtEnd = convert_events(source.data.animation.eventsAtEnd, source.data.animation.eventAtEndCount, part_hashes, allocator);
				break;
			case 0x0D:
				dst.data.type0E.unknown10 = convert_entries_0d(source.data.type0D.unknown10, source.data.type0D.numUnknown10, part_hashes, allocator);
				break;
			case SCRIPTABLE_EVENT_PFX:
				std::memset(&dst.data, 0, sizeof(dst.data));
				convert_pfx_event(source.data.particleFX, dst.data.particleFX, translated_base);
				break;
			case SCRIPTABLE_EVENT_SOUND:
				std::memset(&dst.data, 0, sizeof(dst.data));
				convert_sound_event(source.data.sound, dst.data.sound, translated_base);
				break;
			case SCRIPTABLE_EVENT_PART_DAMAGE:
				dst.data.partDamage.partReference = translate_part_reference(source.data.partDamage.partReference, part_hashes);
				break;
			case 0x1B:
				dst.data.type1C.unknown10 = convert_events(source.data.type1B.unknown10, source.data.type1B.numUnknown10, part_hashes, allocator);
				dst.data.type1C.unknown20 = convert_events(source.data.type1B.unknown20, source.data.type1B.numUnknown20, part_hashes, allocator);
				break;
			case 0x1C:
				dst.data.type1D.unknown18 = convert_events(source.data.type1C.unknown18, source.data.type1C.numUnknown18, part_hashes, allocator);
				dst.data.type1D.unknown28 = convert_events(source.data.type1C.unknown28, source.data.type1C.numUnknown28, part_hashes, allocator);
				break;
			case 0x28:
				dst.data.type2C.unknown28 = convert_events(source.data.type28.unknown28, source.data.type28.numUnknown28, part_hashes, allocator);
				break;
			case 0x2A:
				std::memset(&dst.data, 0, sizeof(dst.data));
				dst.data.type2E.base = translated_base;
				dst.data.type2E.unknown68 = reinterpret_cast<target::GfxImage*>(source.data.type2A.unknown50);
				dst.data.type2E.unknown70 = source.data.type2A.unknown60;
				dst.data.type2E.unknown78 = source.data.type2A.unknown68;
				dst.data.type2E.unknown80 = source.data.type2A.unknown70;
				dst.data.type2E.unknown88 = source.data.type2A.unknown78;
				break;
			default:
				break;
			}
		}

		target::ScriptableEventDef* convert_events(const ScriptableEventDef* events, const unsigned int count,
			const std::vector<std::uint64_t>& part_hashes, utils::memory::allocator& allocator)
		{
			if (!events || !count)
			{
				return nullptr;
			}

			const auto result = allocator.allocate_array<target::ScriptableEventDef>(count);
			for (auto i = 0u; i < count; i++)
			{
				convert_event(events[i], result[i], part_hashes, allocator);
			}
			return result;
		}

		target::ScriptableStateDef* convert_states(const ScriptableStateDef* states, const unsigned int count,
			const std::vector<std::uint64_t>& part_hashes, utils::memory::allocator& allocator)
		{
			if (!states || !count)
			{
				return nullptr;
			}

			static_assert(sizeof(target::ScriptableStateDef) == sizeof(ScriptableStateDef));
			const auto result = allocator.allocate_array<target::ScriptableStateDef>(count);
			for (auto i = 0u; i < count; i++)
			{
				std::memcpy(&result[i], &states[i], sizeof(target::ScriptableStateDef));
				result[i].base.name.value = translate_hash(states[i].base.name.value);
				result[i].base.unknown10 = (states[i].base.numEvents & 0xFFFFu) << 16;
				result[i].base.events = convert_events(states[i].base.events, states[i].base.numEvents, part_hashes, allocator);
				if (states[i].data.base)
				{
					const auto base = allocator.allocate<target::ScriptableStateBaseDef>();
					std::memcpy(base, states[i].data.base, sizeof(target::ScriptableStateBaseDef));
					base->name.value = translate_hash(states[i].data.base->name.value);
					base->unknown10 = (states[i].data.base->numEvents & 0xFFFFu) << 16;
					base->events = convert_events(states[i].data.base->events, states[i].data.base->numEvents, part_hashes, allocator);
					result[i].data.base = base;
				}

				switch (states[i].type)
				{
				case SCRIPTABLE_STATE_HEALTH:
					result[i].data.health.scriptId.value = translate_hash(states[i].data.health.scriptId.value, states[i].data.health.scrScriptId);
					break;
				case SCRIPTABLE_STATE_SCRIPTED:
					result[i].data.scripted.scriptId.value = translate_hash(states[i].data.scripted.scriptId.value, states[i].data.scripted.scrScriptId);
					break;
				case SCRIPTABLE_STATE_USABLE:
				{
					const auto& src_u = states[i].data.usable;
					auto& dst_u = result[i].data.usable;
					dst_u.scriptId.value = translate_hash(src_u.scriptId.value, src_u.scrScriptId);
					dst_u.unknown3C = 0.0f;
					dst_u.useRadiusMinimized = src_u.useRadiusMinimized;
					dst_u.gotoNextStateOnUse = src_u.gotoNextStateOnUse;
					dst_u.allowMissingTag = src_u.allowMissingTag;
					dst_u.usableWhenObstructed = src_u.usableWhenObstructed;
					std::memcpy(dst_u.useOffset, src_u.useOffset, sizeof(dst_u.useOffset));
					std::memcpy(dst_u.angleOffset, src_u.angleOffset, sizeof(dst_u.angleOffset));
					dst_u.hintHoldMs = src_u.hintHoldMs;
					dst_u.hintTag = src_u.hintTag;
					std::memset(dst_u.unknown64, 0, sizeof(dst_u.unknown64));
					break;
				}
				default:
					break;
				}
			}
			return result;
		}

		target::ScriptablePartDef* convert_parts(const ScriptablePartDef* parts, const unsigned int count,
			const std::vector<std::uint64_t>& part_hashes, utils::memory::allocator& allocator)
		{
			if (!parts || !count)
			{
				return nullptr;
			}

			static_assert(sizeof(target::ScriptablePartDef) == sizeof(ScriptablePartDef));
			const auto result = allocator.allocate_array<target::ScriptablePartDef>(count);
			for (auto i = 0u; i < count; i++)
			{
				std::memcpy(&result[i], &parts[i], sizeof(target::ScriptablePartDef));
				result[i].name.value = translate_hash(parts[i].name.value, parts[i].scrName);
				result[i].states = convert_states(parts[i].states, parts[i].numStates, part_hashes, allocator);
			}
			return result;
		}

		target::ScriptableDef* convert(ScriptableDef* asset, utils::memory::allocator& allocator)
		{
			std::vector<std::uint64_t> part_hashes;
			for (auto i = 0u; i < asset->numParts; i++)
			{
				const auto& part = asset->parts[i];
				if (part.flatId >= part_hashes.size())
				{
					part_hashes.resize(part.flatId + 1, 0);
				}
				part_hashes[part.flatId] = translate_hash(part.name.value, part.scrName);
			}

			const auto result = allocator.allocate<target::ScriptableDef>();
			result->name.value = asset->name.value;
			result->unknown8 = asset->unknown8;
			result->nextScriptableDef = reinterpret_cast<target::ScriptableDef*>(asset->nextScriptableDef);
			auto flags = asset->flags;
			if (flags & 0x100000u)
			{
				flags |= 0x080000u;
			}
			std::memcpy(result->unknown18, &flags, sizeof(flags));
			result->numRootParts = asset->numRootParts;
			result->rootParts = asset->rootParts;
			result->parts = convert_parts(asset->parts, asset->numParts, part_hashes, allocator);
			result->unknown38 = asset->unknown30;
			std::memcpy(result->unknown40, asset->unknown38, sizeof(result->unknown40));
			result->numParts = asset->numParts;
			result->partCount = asset->partCount;
			result->serverInstancedPartCount = asset->serverInstancedPartCount;
			result->serverControlledPartCount = asset->serverControlledPartCount;
			result->serverParts = asset->serverParts;
			std::memcpy(result->unknown50, &asset->unknown48, sizeof(result->unknown50));
			result->maxNumDynEntPartsBase = asset->maxNumDynEntPartsBase;
			std::memcpy(&result->unknown58, asset->unknown50, sizeof(result->unknown58));
			result->eventStreamSizeRequiredServer = asset->eventStreamSizeRequiredServer;
			result->eventStreamSizeRequiredClient = asset->eventStreamSizeRequiredClient;
			result->usablePartCount = asset->usablePartCount;
			result->numUnknown38 = asset->numUnknown30;
			std::memcpy(result->unknown62, asset->unknown5A, sizeof(result->unknown62));
			result->ffMemCost = asset->ffMemCost;
			result->animationTreeName = asset->animationTreeName;
			std::memcpy(result->unknown6C, asset->unknown64, sizeof(result->unknown6C));
			result->numXModels = asset->numXModels;
			result->models = reinterpret_cast<target::XModel**>(asset->models);
			std::memcpy(result->unknown98, asset->unknown90, sizeof(result->unknown98));
			result->soundBankTransient = nullptr;
			std::memcpy(result->unknownA8, asset->unknownA0, 4);
			*reinterpret_cast<float*>(result->unknownA8 + 4) = 100000000.0f;
			*reinterpret_cast<std::uint32_t*>(result->unknownA8 + 8) = 5000u;
			*reinterpret_cast<std::uint32_t*>(result->unknownA8 + 12) = 100u;
			return result;
		}
	}

	void dump(ScriptableDef* asset)
	{
		utils::memory::allocator allocator;
		const auto converted = convert(asset, allocator);
		target::scriptable_def::dump(converted);
		add_csv_row(target::type_to_string(target::ASSET_TYPE_SCRIPTABLE), target::get_asset_name(target::ASSET_TYPE_SCRIPTABLE, converted));
	}
}
