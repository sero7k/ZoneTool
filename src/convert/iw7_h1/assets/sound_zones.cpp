#include <std_include.hpp>

#include "../include.hpp"
#include "sound.hpp"
#include "sound_zones.hpp"

#include <h1/assets/reverbpreset.hpp>

#include <utils/string.hpp>

namespace zonetool::iw7::converter::h1::sound_zones
{
	namespace
	{
		namespace target = zonetool::h1;

		constexpr std::string_view filter_types[]{"lowpass", "highpass", "lowshelf", "highshelf", "bell"};

		std::map<std::string, const ZoneDef*> used_zones;

		const SndBank* find_map_bank()
		{
			const auto map_id = snd_hash_name(filesystem::get_fastfile().data());
			const SndBank* result{};
			db_enum_assets(ASSET_TYPE_SOUND_BANK, [&](void* header)
			{
				const auto* bank = static_cast<SndBank*>(header);
				if (bank->soundTable.id == map_id && bank->soundTable.zoneCount)
				{
					result = bank;
				}
			});

			return result;
		}

		const ZoneDef* find_zone(const SoundTable& table, const std::string& name)
		{
			const auto id = snd_hash_name(name.data());
			const std::span zones{table.zones, table.zoneCount};
			const auto zone = std::ranges::find(zones, id, &ZoneDef::id);
			return id && zone != zones.end() ? &*zone : nullptr;
		}

		const ZoneDef* find_map_zone(const SoundTable& table)
		{
			const auto* zone = find_zone(table, filesystem::get_fastfile());
			return zone ? zone : find_zone(table, "default");
		}

		std::string target_name(const std::string_view name)
		{
			return std::format("{}_iw7", utils::string::to_lower(std::string(name)));
		}

		const SndSendEffectParams* find_send_effect(const SndBank& map_bank, const SndStringHash id)
		{
			const SndSendEffectParams* result{};
			const auto search = [&](const SndBank& bank)
			{
				const std::span effects{bank.sendEffects, bank.sendEffectCount};
				const auto effect = std::ranges::find(effects, id, &SndSendEffectParams::id);
				if (!result && effect != effects.end())
				{
					result = &*effect;
				}
			};

			search(map_bank);
			db_enum_assets(ASSET_TYPE_SOUND_BANK, [&](void* header)
			{
				search(*static_cast<SndBank*>(header));
			});

			return result;
		}

		std::string dump_reverb_preset(const SndBank& bank, const ReverbDef& reverb)
		{
			const auto* source = find_send_effect(bank, reverb.roomTypeId);
			if (!source)
			{
				ZONETOOL_WARNING("reverb room type \"%s\" is in no loaded IW7 sound bank", reverb.roomType);
				return "generic";
			}

			const auto name = target_name(std::string_view(reverb.roomType).substr(0, 27)); // H1 reads 31 characters
			target::ReverbPreset preset{};
			preset.name = name.data();
			preset.earlyTime = source->earlyTime;
			preset.lateTime = source->lateTime;
			preset.earlyGain = source->earlyGain;
			preset.lateGain = source->lateGain;
			preset.lateGainProx = source->lateGainProx;
			preset.returnGain = source->returnGain;
			preset.earlyLpf = source->earlyLpf;
			preset.lateLpf = source->lateLpf;
			preset.inputLpf = source->inputLpf;
			preset.dampLpf = source->dampLpf;
			preset.wallReflect = source->wallReflect;
			preset.dryGain = source->dryGain;
			preset.earlySize = source->earlySize;
			preset.lateSize = source->lateSize;
			preset.diffusion = source->diffusion;
			preset.rearLevel = source->rearLevel;
			target::reverb_preset::dump(&preset);
			add_csv_row("reverbpreset", name);
			return name;
		}

		std::string number(const float value)
		{
			return std::format("{:g}", value);
		}
	}

	table_builder::table_builder(const SndBank& bank)
		: bank_(bank)
	{
		const auto* map_zone = find_map_zone(bank.soundTable);
		if (map_zone && map_zone->reverbIndex >= 0)
		{
			this->default_reverb_ = &bank.soundTable.reverbs[map_zone->reverbIndex];
		}
	}

	std::string table_builder::add_filter(const ZoneDef& zone)
	{
		if (zone.numFilter <= 0 || !zone.filterName)
		{
			return "";
		}

		const auto name = target_name(zone.filterName);
		if (std::ranges::contains(this->filters_, name, [](const auto& row) { return row.front(); }))
		{
			return name;
		}

		const auto buses = sound::channel_buses();
		std::vector<std::vector<std::string>> channel_filters(buses.size());
		for (const auto& filter : std::span{this->bank_.soundTable.filters + zone.startFilterIndex, static_cast<std::size_t>(zone.numFilter)})
		{
			if (filter.entChannelIdx < buses.size() && filter.type < SND_EQTYPE_COUNT && (!filter.band || channel_filters[filter.entChannelIdx].empty()))
			{
				channel_filters[filter.entChannelIdx] = {std::string(filter_types[filter.type]), number(filter.freq), number(filter.gain), number(filter.q)};
			}
		}

		std::map<std::string, std::map<std::vector<std::string>, int>> bus_filters;
		for (std::size_t i = 0; i < buses.size(); i++)
		{
			bus_filters[buses[i]][channel_filters[i]]++;
		}

		for (const auto& [bus, filters] : bus_filters)
		{
			const auto& columns = std::ranges::max_element(filters, {}, [](const auto& entry) { return entry.second; })->first; // one filter for each H1 bus
			if (!columns.empty())
			{
				this->filters_.push_back({name, bus, columns[0], columns[1], columns[2], columns[3]});
			}
		}

		return !this->filters_.empty() && this->filters_.back().front() == name ? name : "";
	}

	std::string table_builder::add_reverb(const ZoneDef& zone)
	{
		const auto* reverb = zone.reverbIndex >= 0 ? &this->bank_.soundTable.reverbs[zone.reverbIndex] : this->default_reverb_;
		const auto name = reverb ? std::format("reverb_{}_iw7", reverb - this->bank_.soundTable.reverbs) : "no_reverb_iw7";
		if (!this->names_.insert(name).second)
		{
			return name;
		}

		if (reverb)
		{
			this->reverbs_.push_back({name, dump_reverb_preset(this->bank_, *reverb), number(reverb->dryLevel), number(reverb->wetLevel), number(reverb->fadeTime)});
		}
		else
		{
			this->reverbs_.push_back({name, "generic", "1", "0", "1"});
		}

		return name;
	}

	std::string table_builder::add_ambience(const ZoneDef& zone)
	{
		const auto& table = this->bank_.soundTable;
		if (zone.ambientDefIndex < 0 || static_cast<unsigned int>(zone.ambientDefIndex) >= table.ambientDefCount)
		{
			return "";
		}

		const auto& def = table.ambientDefs[zone.ambientDefIndex];
		const auto name = std::format("ambience_{}_iw7", zone.ambientDefIndex);
		if (!this->names_.insert(name).second)
		{
			return name;
		}

		std::vector<AmbientEvent> events;
		for (const auto& event : std::span{table.ambientEvents + def.ambientEventIndex, def.numEvents})
		{
			const auto* alias = table.ambientElements[event.ambientElementIndex].aliasName;
			if (event.weight > 0.0f && alias && sound::dump_used(alias))
			{
				events.emplace_back(event);
			}
		}

		std::ranges::sort(events, std::ranges::greater{}, &AmbientEvent::weight);
		const auto free_components = std::min<std::size_t>(8, 64 - this->components_.size());
		if (events.size() > free_components)
		{
			ZONETOOL_WARNING("sound ambience \"%s\": %zu of %zu events dropped", def.name, events.size() - free_components, events.size());
			events.resize(free_components);
		}

		auto weights = 0.0f;
		auto length = 0.0f;
		for (const auto& event : events)
		{
			weights += event.weight;
			length += event.weight * sound::average_length(table.ambientElements[event.ambientElementIndex].aliasName);
		}

		std::string components;
		for (const auto& event : events)
		{
			const auto& element = table.ambientElements[event.ambientElementIndex];
			const auto component = std::format("{}_{}", name, this->components_.size());
			const auto interval = [&](const float time)
			{
				return number(std::max((time + length / weights) * weights / event.weight, 0.1f)); // the IW7 timer starts at the sound end
			};

			this->components_.push_back({component, "", element.aliasName, "1", interval(def.timeMax), interval(def.timeMin), interval(def.timeMax),
				number(element.rangeMin), number(element.rangeMax), number(element.coneMin), number(element.coneMax)});
			components += (components.empty() ? "" : "+") + component;
		}

		if (components.empty())
		{
			return "";
		}

		this->ambiences_.push_back({name, components});
		return name;
	}

	void table_builder::add_zone(const ZoneDef& zone, const std::string& name)
	{
		const auto stream = zone.ambientStream && *zone.ambientStream && sound::dump_used(zone.ambientStream) ? zone.ambientStream : "";
		const auto reverb = this->add_reverb(zone);
		const auto filter = this->add_filter(zone);
		const auto ambience = this->add_ambience(zone);
		this->zones_.push_back({name, "", stream, ambience, "", reverb, filter, "mp_tuned_default"});
		ZONETOOL_INFO("sound zone \"%s\": stream \"%s\", ambience \"%s\", reverb \"%s\", filter \"%s\", %d mixes, %d occlusion filters", name.data(), stream,
			ambience.data(), reverb.data(), filter.data(), zone.numMix, zone.numOcclusion);
	}

	std::string table_builder::csv() const
	{
		std::string text;
		const auto add_row = [&](std::vector<std::string> columns)
		{
			columns.resize(11);
			for (std::size_t i = 0; i < columns.size(); i++)
			{
				text += (i ? "," : "") + columns[i];
			}

			text += "\n";
		};

		const auto add_section = [&](const std::vector<std::string>& header, const rows& section)
		{
			add_row(header);
			std::ranges::for_each(section, add_row);
		};

		add_section({"zone_names", "comments", "streamed_ambience", "ambient_name", "mix", "reverb", "filter", "occlusion", "player_adsr"}, this->zones_);
		add_section({"filter_names", "dsp_bus_name", "type", "freq", "gain", "q"}, this->filters_);
		add_section({"reverb_names", "roomtype", "drylevel", "wetlevel", "fade"}, this->reverbs_);
		add_section({"dynamic_component", "comment", "alias", "first_event_time_min", "first_event_time_max", "event_time_min", "event_time_max", "range_min",
			"range_max", "cone_min", "cone_max"}, this->components_);
		add_section({"dynamic_ambience_names", "components"}, this->ambiences_);
		return text;
	}

	std::optional<std::string> find(const std::string& name)
	{
		const auto* bank = find_map_bank();
		const auto* zone = bank ? find_zone(bank->soundTable, name) : nullptr;
		if (!zone)
		{
			return {};
		}

		return used_zones.try_emplace(target_name(name), zone).first->first;
	}

	bool has_map_zone()
	{
		const auto* bank = find_map_bank();
		return bank && find_map_zone(bank->soundTable);
	}

	void dump()
	{
		const auto* bank = find_map_bank();
		if (!bank)
		{
			return;
		}

		const auto map = get_map_name();
		table_builder builder(*bank);
		if (const auto* zone = find_map_zone(bank->soundTable))
		{
			builder.add_zone(*zone, map);
		}

		for (const auto& [name, zone] : used_zones)
		{
			builder.add_zone(*zone, name);
		}

		used_zones.clear();
		const auto path = std::format("soundtables/{}.csv", map);
		write_file(path, builder.csv());
		add_csv_row("stringtable", path);
	}
}
