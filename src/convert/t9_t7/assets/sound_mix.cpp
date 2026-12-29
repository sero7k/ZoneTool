#include <std_include.hpp>

#include "../include.hpp"
#include "material.hpp"
#include "sound_mix.hpp"

#include <t9/zone/loader.hpp>

namespace zonetool::t9::converter::t7::sound_mix
{
	namespace
	{
		namespace target = zonetool::t7;

		const SndDriverGlobals* find_source_globals()
		{
			for (const auto* header : find_source_assets(ASSET_TYPE_SNDDRIVERGLOBALS))
			{
				const auto* candidate = static_cast<const SndDriverGlobals*>(header);
				if (candidate->groups && candidate->groupCount)
				{
					return candidate;
				}
			}

			return nullptr;
		}

		const target::SndDriverGlobals* find_target_globals()
		{
			for (const auto* header : material::find_stock_assets(target::ASSET_TYPE_SNDDRIVER_GLOBALS))
			{
				const auto* candidate = static_cast<const target::SndDriverGlobals*>(header);
				if (candidate->groups && candidate->groupCount)
				{
					return candidate;
				}
			}

			return nullptr;
		}

		bool is_same_name(const XHash left, const XHash right)
		{
			return !((left.value ^ right.value) & 0x7FFFFFFFFFFFFFFFull);
		}

		template <typename Row>
		std::uint8_t find_row(const Row* rows, const std::uint32_t count, const XHash name, const std::string_view fallback)
		{
			std::uint8_t result{};
			for (auto i = 0u; i < count; i++)
			{
				if (is_same_name(xhash(rows[i].name), name))
				{
					return static_cast<std::uint8_t>(i);
				}

				if (rows[i].name == fallback)
				{
					result = static_cast<std::uint8_t>(i);
				}
			}

			return result;
		}

		std::string_view get_duck_group(const XHash name) // T9 renamed these, pairs from the aliases that both games have
		{
			static const std::map<std::uint64_t, std::string_view> names
			{
				{0x57F0918951160F3Cull, "snp_ambience"},
				{0x527A25AEB23AD582ull, "snp_foley"},
				{0x527D03AEB23CD193ull, "snp_foley"},
				{0x387482A2FA1AA3BAull, "snp_hdrfx"},
				{0x63857C2F0924DAF8ull, "snp_impacts"},
				{0x6E2C171051F2E465ull, "snp_destructible"},
				{0x660A8EAE7E9A9143ull, "snp_explosion"},
				{0x44C5EB2E780212D8ull, "snp_alerts_gameplay"},
				{0x25F7CE173A3FA326ull, "snp_alerts_gameplay"},
				{0x78BCA7B12C727697ull, "snp_music"},
				{0x660C8B3474568B42ull, "snp_wpn_1p_shot"},
				{0x59C51CB48BBF8676ull, "snp_wpn_1p_act"},
				{0x59CF2FB48BC7FB44ull, "snp_wpn_1p_act"},
				{0x5244D7AD8560F313ull, "snp_wpn_3p"},
				{0x523DEBAD855AF661ull, "snp_wpn_3p"},
			};

			const auto found = names.find(name.value & 0x7FFFFFFFFFFFFFFFull);
			return found == names.end() ? "snp_ambience" : found->second;
		}

		std::uint8_t convert_bus(const std::uint8_t bus)
		{
			switch (bus)
			{
			case SND_BUS_MUSIC:
				return target::SND_BUS_MUSIC;
			case SND_BUS_UI:
				return target::SND_BUS_UI;
			case SND_BUS_HDRFX:
				return target::SND_BUS_HDRFX;
			case SND_BUS_VOICE:
				return target::SND_BUS_VOICE;
			default:
				return target::SND_BUS_FX;
			}
		}

		float get_group_scale(const std::string_view group) // median BO3 / T9 volume of the samples that both games have
		{
			if (group == "grp_weapon" || group == "grp_wpn_lfe") // mixed shot layers of automatic weapons, the others keep their distance to them
			{
				return 0.05f;
			}

			if (group == "grp_weapon_3p")
			{
				return 0.1f;
			}

			if (group == "grp_weapon_decay_3p")
			{
				return 0.5f;
			}

			if (group == "grp_foley" || group == "grp_impacts")
			{
				return 0.45f;
			}

			return group == "grp_player_foley" ? 0.4f : 1.0f;
		}

		std::uint32_t convert_flags(const std::uint32_t flags, const bool looping)
		{
			auto result = static_cast<std::uint32_t>(target::SND_ALIAS_STORAGE_LOADED);
			result |= looping ? target::SND_ALIAS_LOOPING : 0;
			result |= flags & SND_ALIAS_IN_WORLD ? target::SND_ALIAS_IN_WORLD : 0;
			result |= flags & SND_ALIAS_DISTANCE_LOW_PASS ? target::SND_ALIAS_DISTANCE_LOW_PASS : 0;
			result |= flags & SND_ALIAS_DOPPLER ? target::SND_ALIAS_DOPPLER : 0;
			result |= flags & SND_ALIAS_PAUSEABLE ? target::SND_ALIAS_PAUSEABLE : 0;
			result |= flags & SND_ALIAS_TIMESCALE ? target::SND_ALIAS_TIMESCALE : 0;
			result |= (flags >> SND_ALIAS_LIMIT_TYPE_SHIFT & 3) << target::SND_ALIAS_LIMIT_TYPE_SHIFT;
			result |= (flags >> SND_ALIAS_ENTITY_LIMIT_TYPE_SHIFT & 3) << target::SND_ALIAS_ENTITY_LIMIT_TYPE_SHIFT;
			result |= (flags >> SND_ALIAS_RANDOMIZE_SHIFT & 7) << target::SND_ALIAS_RANDOMIZE_SHIFT;
			return result;
		}

		std::uint32_t convert_curves(const std::uint32_t flags, const SndDriverGlobals& source, const target::SndDriverGlobals& globals)
		{
			std::uint32_t result = target::SND_ALIAS_CONTINUOUS_PAN;
			for (const auto shift : {2u, 8u, 14u, 20u}) // dry and wet far, dry and wet near
			{
				const auto index = flags >> shift & 0x3F;
				const auto name = index < source.curveCount ? source.curves[index].name : XHash{};
				result |= static_cast<std::uint32_t>(find_row(globals.curves, globals.curveCount, name, shift < 14 ? "default" : "allon")) << shift;
			}

			return result;
		}

		std::string_view get_reverb_name(const std::string_view room, const bool outdoor)
		{
			for (const auto& [part, reverb] : std::initializer_list<std::pair<std::string_view, std::string_view>>{{"outdoor", "global_urban_outdoor"},
				{"partial", "global_partialroom"}, {"small", "global_smallroom"}, {"med", "global_mediumroom"}, {"large", "global_largeroom"},
				{"hall", "global_hallway"}, {"corridor", "global_hallway"}, {"tunnel", "global_tunnel"}, {"sewer", "global_sewerpipe"}, {"water", "global_underwater"}})
			{
				if (room.find(part) != std::string_view::npos)
				{
					return reverb;
				}
			}

			return outdoor ? "global_urban_outdoor" : "global_smallroom";
		}

		std::optional<target::SndAliasContext> convert_context(const SndAliasContext& source)
		{
			static constexpr XHash water_global{0x0C1A08E51BE2EA76ull};
			const auto* source_globals = find_source_globals();
			const auto* globals = find_target_globals();
			if (!source_globals || !globals || source.type > source_globals->contextCount)
			{
				return {};
			}

			const auto& context = source_globals->contexts[source.type - 1];
			for (auto i = 0u; i < globals->contextCount; i++)
			{
				const auto& candidate = globals->contexts[i];
				if (!is_same_name(xhash(candidate.name), context.name) && !(is_same_name(context.name, water_global) && candidate.name == "water"sv))
				{
					continue;
				}

				if (!source.value) // none of the values
				{
					return target::SndAliasContext{candidate.id, 0};
				}

				for (auto k = 0u; source.value <= context.valueCount && k < candidate.valueCount; k++)
				{
					if (is_same_name(xhash(candidate.values[k]), context.values[source.value - 1]))
					{
						return target::SndAliasContext{candidate.id, candidate.valueIds[k]};
					}
				}
			}

			return {};
		}

		std::uint32_t convert_room_context(const XHash name)
		{
			for (const std::string_view candidate : {"ringoff_plr", "outdoor", "indoor", "water", "over", "under"})
			{
				if (is_same_name(xhash(candidate), name))
				{
					return hash_name(candidate);
				}
			}

			return 0;
		}

		const target::SndRoom* find_stock_room(const std::string_view name) // without a name: the outdoor room of a stock map
		{
			for (const auto* header : material::find_stock_assets(target::ASSET_TYPE_SOUND))
			{
				const auto* bank = static_cast<const target::SndBank*>(header);
				for (auto i = 0; bank->rooms && i < bank->roomCount; i++)
				{
					if (name.empty() ? bank->rooms[i].defaultRoom != 0 : bank->rooms[i].name == name)
					{
						return &bank->rooms[i];
					}
				}
			}

			return nullptr;
		}

		const target::SndReverb* find_stock_reverb(const std::string_view name)
		{
			for (const auto* header : material::find_stock_assets(target::ASSET_TYPE_SOUND))
			{
				const auto* bank = static_cast<const target::SndBank*>(header);
				for (auto i = 0; bank->reverbs && i < bank->reverbCount; i++)
				{
					if (bank->reverbs[i].name == name)
					{
						return &bank->reverbs[i];
					}
				}
			}

			return nullptr;
		}
	}

	std::uint32_t hash_name(const std::string_view name) // sub_142595ED0
	{
		std::uint32_t hash = 0x1505;
		for (const auto c : name)
		{
			hash = hash * 0x1003F + static_cast<std::uint32_t>(std::tolower(static_cast<unsigned char>(c)));
		}

		return hash;
	}

	std::vector<const void*> find_source_assets(const XAssetType type)
	{
		std::vector<const void*> assets;
		db_enum_assets(type, [&](void* header)
		{
			if (db_find_asset(type, get_asset_name(type, header)) == header) // the donor zones share the database
			{
				assets.emplace_back(header);
			}
		});

		return assets;
	}

	std::optional<alias_contexts> convert_contexts(const SndAliasContext* source)
	{
		alias_contexts contexts{};
		auto count = 0u;
		for (auto i = 0u; source && i < contexts.size(); i++)
		{
			if (!source[i].type)
			{
				continue;
			}

			if (const auto context = convert_context(source[i]))
			{
				contexts[count++] = *context;
			}
			else if (source[i].value)
			{
				return {};
			}
		}

		return contexts;
	}

	void set_parameters(target::SndAlias& alias, const SndAliasInfo* info, const bool looping)
	{
		const auto* source = find_source_globals();
		static const auto* globals = find_target_globals();
		if (!info || !globals)
		{
			ZONETOOL_WARNING("sound alias \"%s\": the stock parameters stay (%s)", alias.name, !info ? "no T9 parameters" : "no stock globals");
			return;
		}

		auto scale = 1.0f;
		alias.flags = convert_flags(info->flags, looping);
		if (source)
		{
			const auto group = info->volumeGroup < source->groupCount ? source->groups[info->volumeGroup].name : XHash{};
			const auto pan = info->pan < source->panCount ? source->pans[info->pan].name : XHash{};
			const auto duck = info->duckGroup < source->duckGroupCount ? source->duckGroups[info->duckGroup] : XHash{};
			alias.volumeGroup = find_row(globals->groups, globals->groupCount, group, "grp_ambience");
			alias.pan = find_row(globals->pans, globals->panCount, pan, "default");
			alias.duckGroup = find_row(globals->duckGroups, globals->duckGroupCount, duck, get_duck_group(duck));
			alias.bus = convert_bus(info->bus);
			alias.curveFlags = convert_curves(info->curveFlags, *source, *globals);
			scale = get_group_scale(globals->groups[alias.volumeGroup].name);
		}

		alias.reverbSend = info->reverbSend;
		alias.centerSend = info->centerSend;
		alias.volumeMin = info->volumeMin * scale;
		alias.volumeMax = info->volumeMax * scale;
		alias.envelopeShare = info->envelopeShare;
		alias.fluxTime = info->fluxTime;
		alias.startDelay = info->startDelay;
		alias.pitchMin = info->pitchMin;
		alias.pitchMax = info->pitchMax;
		alias.distMin = info->distMin;
		alias.distMax = info->distMax;
		alias.distReverbMax = info->distReverbMax;
		alias.envelopeMin = info->envelopeMin;
		alias.envelopeMax = info->envelopeMax;
		alias.lowPassMin = info->lowPassMin;
		alias.lowPassMax = info->lowPassMax;
		if (!source)
		{
			return; // TODO: T8 groups, pans, curves and priorities, the stock template stays
		}

		alias.fadeIn = info->fadeIn;
		alias.fadeOut = info->fadeOut;
		alias.dopplerScale = info->dopplerScale;
		alias.priorityThresholdMin = info->priorityThresholdMin;
		alias.priorityThresholdMax = info->priorityThresholdMax;
		alias.probability = info->probability;
		alias.occlusion = info->occlusion;
		alias.priorityMin = info->priorityMin;
		alias.priorityMax = info->priorityMax;
		alias.limitCount = info->limitCount;
		alias.entityLimitCount = info->entityLimitCount;
	}

	void add_rooms(target::SndBank& bank, const std::vector<const SndRoom*>& rooms, const std::set<std::string>& room_names,
		const std::set<std::string>& alias_names, utils::memory::allocator& allocator)
	{
		const auto* stock_room = find_stock_room("");
		if (rooms.empty() || !stock_room)
		{
			ZONETOOL_WARNING("sound \"%s\": no rooms", bank.name);
			return;
		}

		std::vector<target::SndReverb> reverbs;
		bank.roomCount = static_cast<std::int32_t>(rooms.size());
		bank.rooms = allocator.allocate_array<target::SndRoom>(rooms.size());
		for (auto i = 0u; i < rooms.size(); i++)
		{
			const auto& source = *rooms[i];
			const auto known_name = std::ranges::find_if(room_names, [&](const std::string& candidate) { return is_same_name(xhash(candidate), source.name); });
			const auto name = known_name == room_names.end() ? xhash_name(source.name) : *known_name;
			const auto* same_room = find_stock_room(name);
			auto& room = bank.rooms[i];
			room = same_room ? *same_room : *stock_room;
			if (!same_room)
			{
				std::memset(room.name, 0, sizeof(room.name));
				std::strncpy(room.name, name.data(), sizeof(room.name) - 1);
				room.id = hash_name(name);
				room.defaultRoom = source.defaultRoom;
				room.dryLevel = source.dryLevel;
				room.wetLevel = source.wetLevel;

				const auto tone = xhash_name(source.tone);
				room.toneId = alias_names.contains(tone) ? hash_name(tone) : 0;
				for (auto k = 0u; k < 4; k++)
				{
					auto& context = k < 3 ? room.entityContexts[k] : room.globalContext;
					context.type = convert_room_context(source.contexts[2 * k]);
					context.value = convert_room_context(source.contexts[2 * k + 1]);
				}

				if (!room.globalContext.type)
				{
					room.globalContext = room.entityContexts[0]; // the same in every stock room
				}

				const auto outdoor = room.entityContexts[0].value == hash_name("outdoor");
				const auto reverb = get_reverb_name(name, outdoor); // TODO: T9 reverb presets have other parameters
				std::memset(room.reverb, 0, sizeof(room.reverb));
				std::ranges::copy(reverb, room.reverb);
				room.reverbId = hash_name(reverb);
			}

			const auto known = std::ranges::any_of(reverbs, [&](const target::SndReverb& reverb) { return reverb.id == room.reverbId; });
			if (const auto* reverb = known ? nullptr : find_stock_reverb(room.reverb))
			{
				reverbs.emplace_back(*reverb);
			}

			ZONETOOL_INFO("sound room \"%s\": reverb \"%s\", tone %08X%s", room.name, room.reverb, room.toneId, room.defaultRoom ? ", default" : "");
		}

		bank.reverbCount = static_cast<std::int32_t>(reverbs.size());
		bank.reverbs = allocator.allocate_array<target::SndReverb>(reverbs.size());
		std::ranges::copy(reverbs, bank.reverbs);
	}
}
