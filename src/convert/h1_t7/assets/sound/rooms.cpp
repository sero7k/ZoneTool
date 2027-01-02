#include <std_include.hpp>
#include "bank_file.hpp"
#include "rooms.hpp"
#include "../map_script.hpp"

#include <utils/string.hpp>

namespace zonetool::h1::converter::t7::sound::rooms
{
	namespace
	{
		namespace target = zonetool::t7;

		using row = std::map<std::string, std::string>;

		const StringTable* find_table(const std::string& map_name)
		{
			return static_cast<const StringTable*>(db_find_asset(ASSET_TYPE_STRINGTABLE, std::format("soundtables/{}.csv", map_name)));
		}

		std::map<std::string, row> read_rows(const StringTable* table, const std::string& key) // the table holds several lists, each with its own head
		{
			std::map<std::string, row> rows;
			std::vector<std::string> head;
			for (auto i = 0; table && i < table->rowCount; i++)
			{
				std::vector<std::string> cells;
				for (auto k = 0; k < table->columnCount; k++)
				{
					const auto* text = table->values[i * table->columnCount + k].string;
					cells.emplace_back(text ? text : "");
				}

				if (cells[0].ends_with("_names") || cells[0] == "dynamic_component")
				{
					head = cells[0] == key ? cells : std::vector<std::string>{};
				}
				else if (!head.empty() && !cells[0].empty())
				{
					for (std::size_t k = 0; k < cells.size(); k++)
					{
						rows[cells[0]].emplace(head[k], cells[k]);
					}
				}
			}

			return rows;
		}

		std::string find_script_bed(const std::string& map_name)
		{
			static const std::regex call(R"re(ambientplay\( "([^"]+)")re", std::regex::icase);
			const auto script = map_script::read(std::format("maps/mp/{}", map_name));
			std::smatch match;
			return std::regex_search(script, match, call) ? match[1].str() : "";
		}

		float get_number(const row& values, const std::string& key, const float other)
		{
			const auto value = values.find(key);
			return value != values.end() && !value->second.empty() ? std::strtof(value->second.data(), nullptr) : other;
		}

		float to_decibels(const float gain)
		{
			return std::max(-96.0f, 20.0f * std::log10(std::max(gain, 1e-6f))); // sub_142596AA0 does the way back
		}

		target::SndReverb convert_reverb(const ReverbPreset& source, const std::string& name)
		{
			constexpr auto milliseconds_per_meter = 1.0f / 0.343f;
			constexpr auto longest_decay = 15.0f;
			target::SndReverb reverb{};
			name.copy(reverb.name, sizeof(reverb.name) - 1);
			reverb.id = bank_file::hash_name(name);
			reverb.gain = to_decibels(source.returnGain);
			reverb.early.preDelay = 8.0f; // MWR has no such field, the rooms of the stock maps
			reverb.early.lowPass = source.earlyLpf;
			reverb.early.diffusion = source.diffusion;
			reverb.early.feedback = source.earlyTime;
			reverb.early.delay = source.earlySize * milliseconds_per_meter;
			reverb.early.gain = to_decibels(source.earlyGain);
			for (auto* late : {&reverb.nearField, &reverb.farField})
			{
				late->lowPass = late == &reverb.nearField ? source.lateLpf : source.dampLpf;
				late->diffusion = source.diffusion;
				late->gain = to_decibels(source.lateGain * std::numbers::sqrt2_v<float> / 2.0f); // two halves
				late->highPass = 0.29f; // MWR has neither of the three, the rooms of the stock maps
				late->width = 0.02f;
				late->modulation = 0.5f;
				late->decay = source.lateTime * longest_decay;
				late->delay = source.lateSize * milliseconds_per_meter;
			}

			return reverb;
		}

		std::string get_reverb_name(const ReverbPreset* source)
		{
			return std::format("mwr_{}", source->name);
		}

		target::SndRoomContext make_context(const std::string_view type, const std::string_view value)
		{
			return {bank_file::hash_name(type), bank_file::hash_name(value)};
		}
	}

	std::vector<zone> read_zones(const map_source& map)
	{
		const auto* table = find_table(map.name);
		const auto table_zones = read_rows(table, "zone_names");
		const auto table_reverbs = read_rows(table, "reverb_names");
		if (const auto moving = read_rows(table, "dynamic_component"); !moving.empty())
		{
			ZONETOOL_WARNING("sound \"%s\": %zu random sounds around the player are not converted", map.name.data(), moving.size());
		}

		const auto make_zone = [&](const std::string& name, const bool indoor, const bool is_default)
		{
			zone result{.name = name, .dry_level = 1.0f, .indoor = indoor, .is_default = is_default};
			const auto values = table_zones.find(name);
			if (values == table_zones.end())
			{
				ZONETOOL_WARNING("sound zone \"%s\" is not in soundtables/%s.csv", name.data(), map.name.data());
				return result;
			}

			const auto find_text = [&](const std::string& key)
			{
				const auto value = values->second.find(key);
				return value != values->second.end() ? value->second : "";
			};

			result.bed = find_text("ambience");
			result.bed = result.bed.empty() ? find_text("streamed_ambience") : result.bed; // head of other maps
			if (!find_text("filter").empty())
			{
				ZONETOOL_INFO("sound zone \"%s\": the filter \"%s\" is left out, a BO3 room has none", name.data(), find_text("filter").data());
			}

			if (const auto reverb = table_reverbs.find(find_text("reverb")); reverb != table_reverbs.end())
			{
				result.reverb = static_cast<const ReverbPreset*>(db_find_asset(ASSET_TYPE_REVERB_PRESET, reverb->second.at("roomtype")));
				result.dry_level = get_number(reverb->second, "drylevel", 1.0f);
				result.wet_level = get_number(reverb->second, "wetlevel", 0.0f);
			}

			return result;
		};

		std::vector<zone> zones{make_zone(map.name, false, true)};
		if (const auto bed = find_script_bed(map.name); !bed.empty())
		{
			zones.front().bed = bed;
		}

		for (const auto& room : sound::read_rooms(map.map_ents))
		{
			if (room && !std::ranges::contains(zones, room->name, &zone::name))
			{
				zones.push_back(make_zone(room->name, room->indoor, false));
			}
		}

		return zones;
	}

	void add(const std::vector<zone>& zones, target::SndBank& bank, utils::memory::allocator& allocator)
	{
		std::vector<target::SndReverb> reverbs;
		bank.roomCount = static_cast<std::int32_t>(zones.size());
		bank.rooms = allocator.allocate_array<target::SndRoom>(zones.size());
		for (std::size_t i = 0; i < zones.size(); i++)
		{
			constexpr auto full_wet_level = 0.5f; // the container of Shipment gets the tail of global_smallroom (-6 dB) with it
			const auto& source = zones[i];
			auto& room = bank.rooms[i];
			source.name.copy(room.name, sizeof(room.name) - 1);
			room.id = bank_file::hash_name(source.name);
			room.defaultRoom = source.is_default;
			room.dryLevel = std::min(1.0f, source.dry_level);
			room.wetLevel = std::min(1.0f, source.wet_level / full_wet_level);
			const auto has_bed = std::ranges::any_of(std::span(bank.alias, bank.aliasCount), [&](const target::SndAliasList& list) { return source.bed == list.name; });
			room.loopId = has_bed ? bank_file::hash_name(source.bed) : 0;
			std::ranges::copy(std::string_view("default"), room.duck);
			room.duckId = bank_file::hash_name("default");
			room.entityContexts[0] = make_context("ringoff_plr", source.indoor ? "indoor" : "outdoor");
			room.entityContexts[1] = make_context("water", "over");
			room.globalContext = room.entityContexts[0]; // the same in every stock room
			if (source.reverb)
			{
				const auto name = get_reverb_name(source.reverb);
				name.copy(room.reverb, sizeof(room.reverb) - 1);
				room.reverbId = bank_file::hash_name(name);
				if (!std::ranges::contains(reverbs, room.reverbId, &target::SndReverb::id))
				{
					reverbs.push_back(convert_reverb(*source.reverb, name));
				}
			}

			ZONETOOL_INFO("sound room \"%s\": bed \"%s\"%s, reverb \"%s\", dry %g, wet %g, %s%s", room.name, source.bed.data(), has_bed || source.bed.empty() ? "" : " (missing)",
				room.reverb, room.dryLevel, room.wetLevel, source.indoor ? "indoor" : "outdoor", source.is_default ? ", default" : "");
		}

		bank.reverbCount = static_cast<std::int32_t>(reverbs.size());
		bank.reverbs = allocator.allocate_array<target::SndReverb>(reverbs.size());
		std::ranges::copy(reverbs, bank.reverbs);
	}
}
