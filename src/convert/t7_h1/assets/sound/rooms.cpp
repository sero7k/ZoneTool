#include <std_include.hpp>
#include "rooms.hpp"
#include "../sound.hpp"

#include <h1/assets/reverbpreset.hpp>
#include <iw7_h1/include.hpp>

#include <utils/string.hpp>

namespace zonetool::t7::converter::h1::sound::rooms
{
	namespace
	{
		constexpr auto stock_wet_level = 0.15f; // add_reverb "default" in maps/mp/_audio

		std::vector<sound_zone> used_zones;

		void visit_banks(const std::function<void(const SndBank&)>& callback)
		{
			db_enum_assets(ASSET_TYPE_SOUND, [&](void* header)
			{
				callback(*static_cast<const SndBank*>(header));
			});
		}

		std::span<const SndAmbientRoom> bank_rooms(const SndBank& bank)
		{
			return {bank.ambientRooms, bank.ambientRooms ? static_cast<std::size_t>(bank.ambientRoomCount) : 0};
		}

		sound_zone find_room(const std::function<bool(const SndBank&, const SndAmbientRoom&)>& matches)
		{
			sound_zone result{};
			visit_banks([&](const SndBank& bank)
			{
				for (const auto& room : bank_rooms(bank))
				{
					if (!result.room && matches(bank, room))
					{
						result.bank = &bank;
						result.room = &room;
					}
				}
			});

			return result;
		}

		sound_zone find_map_zone(const map_source& source)
		{
			return find_room([&](const SndBank& bank, const SndAmbientRoom& room)
			{
				return room.isDefault && bank.zone && source.zone == bank.zone;
			});
		}

		std::string find_loop(const std::uint32_t id)
		{
			std::string result;
			visit_banks([&](const SndBank& bank)
			{
				for (auto i = 0; result.empty() && bank.alias && i < bank.aliasCount; i++)
				{
					const auto& list = bank.alias[i];
					if (list.name && list.head && list.count > 0 && list.head->id == id)
					{
						result = list.name;
					}
				}
			});

			return result;
		}

		const SndReverb* find_reverb(const sound_zone& zone)
		{
			const auto search = [&](const SndBank& bank) -> const SndReverb*
			{
				const std::span reverbs(bank.reverbs, bank.reverbs ? static_cast<std::size_t>(bank.reverbCount) : 0);
				const auto entry = std::ranges::find(reverbs, zone.room->reverbId, &SndReverb::id);
				return entry == reverbs.end() ? nullptr : &*entry;
			};

			const auto* result = search(*zone.bank);
			visit_banks([&](const SndBank& bank)
			{
				result = result ? result : search(bank);
			});

			return result;
		}

		float from_decibels(const float gain)
		{
			return std::pow(10.0f, 0.05f * gain); // sub_142596AA0
		}

		std::string dump_reverb(const sound_zone& zone)
		{
			const auto* source = zone.room->reverbId ? find_reverb(zone) : nullptr;
			if (!source)
			{
				ZONETOOL_WARNING("sound zone \"%s\": reverb \"%s\" is in no loaded BO3 sound bank", zone.name.data(), zone.room->reverbName);
				return "generic";
			}

			constexpr auto meters_per_ms = 0.343f;
			constexpr auto longest_decay = 15.0f;
			const auto saturate = [](const float value) { return std::clamp(value, 0.0f, 1.0f); };
			const auto near_gain = from_decibels(source->gain + source->nearField.gain);
			const auto far_gain = from_decibels(source->gain + source->farField.gain);
			const auto name = utils::string::to_lower(std::string(source->name).substr(0, 28)) + "_t7"; // H1 reads 31 characters

			target::ReverbPreset preset{};
			preset.name = name.data();
			preset.earlyTime = saturate(source->early.feedback);
			preset.lateTime = saturate(std::max(source->nearField.decay, source->farField.decay) / longest_decay);
			preset.earlyGain = saturate(from_decibels(source->gain + source->early.gain));
			preset.lateGain = saturate(std::hypot(near_gain, far_gain));
			preset.lateGainProx = 1.0f;
			preset.returnGain = 1.0f;
			preset.earlyLpf = saturate(source->early.lowPass);
			preset.lateLpf = saturate(source->nearField.lowPass);
			preset.inputLpf = saturate(source->early.lowPass);
			preset.dampLpf = saturate(source->farField.lowPass);
			preset.wallReflect = 0.5f;
			preset.earlySize = std::max(source->early.delay * meters_per_ms, 0.1f);
			preset.lateSize = std::max(source->farField.delay * meters_per_ms, 0.1f);
			preset.diffusion = saturate(source->farField.diffusion);
			preset.rearLevel = 1.0f;
			target::reverb_preset::dump(&preset);
			add_csv_row("reverbpreset", name);
			return name;
		}

		std::string make_row(std::vector<std::string> columns)
		{
			columns.resize(11);
			std::string row;
			for (std::size_t i = 0; i < columns.size(); i++)
			{
				row += (i ? "," : "") + columns[i];
			}

			return row + "\n";
		}
	}

	std::optional<std::string> use(const map_source& source, const std::string& name)
	{
		const auto lower = utils::string::to_lower(name);
		auto zone = find_room([&](const SndBank&, const SndAmbientRoom& room)
		{
			return utils::string::to_lower(room.name) == lower;
		});

		if (!zone.room)
		{
			ZONETOOL_INFO("ambient room \"%s\" is in no bank of the map, BO3 uses the default room too", name.data()); // 0x142270090
			return {};
		}

		zone.name = zone.room == find_default(source) ? source.map : lower + "_t7";
		if (!std::ranges::contains(used_zones, zone.name, &sound_zone::name))
		{
			used_zones.push_back(zone);
		}

		return zone.name;
	}

	const SndAmbientRoom* find_default(const map_source& source)
	{
		return find_map_zone(source).room;
	}

	void dump(const map_source& source)
	{
		auto map_zone = find_map_zone(source);
		if (map_zone.room && !std::ranges::contains(used_zones, source.map, &sound_zone::name))
		{
			map_zone.name = source.map;
			used_zones.insert(used_zones.begin(), map_zone);
		}

		if (used_zones.empty())
		{
			ZONETOOL_WARNING("sound: \"%s\" has no ambient rooms", source.map.data());
			return;
		}

		auto zones = make_row({"zone_names", "comments", "streamed_ambience", "ambient_name", "mix", "reverb", "filter", "occlusion", "player_adsr"});
		auto reverbs = make_row({"reverb_names", "roomtype", "drylevel", "wetlevel", "fade"});
		for (const auto& zone : used_zones)
		{
			const auto loop = zone.room->loopId ? find_loop(zone.room->loopId) : "";
			const auto stream = loop.empty() ? std::nullopt : sound::use(loop, true);
			const auto reverb = "reverb_" + zone.name;
			const auto preset = dump_reverb(zone);
			zones += make_row({zone.name, "", stream ? stream->name : "", "", "", reverb, "", "mp_tuned_default"});
			reverbs += make_row({reverb, preset, std::format("{:g}", zone.room->dryLevel), std::format("{:g}", zone.room->wetLevel * stock_wet_level), "1"});
			ZONETOOL_INFO("sound zone \"%s\": stream \"%s\", reverb \"%s\" dry %g wet %g", zone.name.data(), stream ? stream->name.data() : "", preset.data(),
				zone.room->dryLevel, zone.room->wetLevel);
		}

		const auto path = std::format("soundtables/{}.csv", source.map);
		zonetool::iw7::converter::h1::write_file(path, zones + make_row({"filter_names", "dsp_bus_name", "type", "freq", "gain", "q"}) + reverbs
			+ make_row({"dynamic_component", "comment", "alias", "first_event_time_min", "first_event_time_max", "event_time_min", "event_time_max", "range_min",
				"range_max", "cone_min", "cone_max"}) + make_row({"dynamic_ambience_names", "components"}));
		add_csv_row("stringtable", path);
		used_zones.clear();
	}

	void clear()
	{
		used_zones.clear();
	}
}
